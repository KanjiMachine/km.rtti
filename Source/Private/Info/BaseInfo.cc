//!
//! @file   Info/BaseInfo.cc
//! @author KanjiMachine
//! @brief  Common base class for info objects.
//!

#include "Info/BaseInfo.h"

#include "AssertHelper.h"
#include "FormalArgument.h"
#include "Function.h"
#include "Object.h"
#include "SystemPrivate.h"
#include "Type.h"
#include "Variable.h"
#include "Info/Data.h"
#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"
#include "Info/TypeInfo.h"
#include "Info/VariableInfo.h"

namespace km::rtti::info
{
BaseInfo::BaseInfo() :
	m_data(),
	m_cleanupHandlers()
{
	// Every info object requires the RTTI system in order to function.
	KM_RTTI_ASSERT(detail_rtti::s_pSystem != nullptr, "Info objects require the RTTI system to function.");
}

BaseInfo::~BaseInfo()
{
	KM_RTTI_ASSERT(m_data.empty() && m_cleanupHandlers.empty(), "An info object still contains data and cleanup handlers. Clear() hasn't been called in the derived info object's destructor.");
}

Object BaseInfo::GetData(Uuid t_dataUuid) const
{
	auto const it = m_data.find(t_dataUuid);
	if (it != m_data.cend())
	{
		// Do not allow data to be modified.
		return it->second.value.ConstReference();
	}

	return {};
}

bool BaseInfo::AddData(Uuid t_dataUuid, Data&& t_data)
{
	Type const dataType = t_data.value.GetType();
	if (!dataType.IsValid())
	{
		// Cannot add empty data.
		return false;
	}

	// Try to reserve a spot for the new data.
	auto const [it, wasAdded] = m_data.try_emplace(t_dataUuid);
	if (!wasAdded)
	{
		return false;
	}

	// Check with the data handler if we can attach the data.
	if (!InvokeDataHandler(t_data, true))
	{
		// The data handler refused the attachment.
		m_data.erase(it);
		return false;
	}

	// Move the data onto the map and add a cleanup handler that will remove the data automatically
	// if the data value's type is deleted before this data.
	it->second = std::move(t_data);
	dataType.m_pInfo->AddCleanupHandler(*this);
	return true;
}

bool BaseInfo::RemoveData(Uuid t_dataUuid)
{
	auto const it = m_data.find(t_dataUuid);
	if (it == m_data.end())
	{
		return false;
	}

	RemoveData(it);
	return true;
}

bool BaseInfo::AddCleanupHandler(ICleanupHandler& t_handler)
{
	m_cleanupHandlers.emplace(&t_handler);
	return true;
}

bool BaseInfo::RemoveCleanupHandler(ICleanupHandler& t_handler)
{
	auto const it = m_cleanupHandlers.find(&t_handler);
	if (it == m_cleanupHandlers.end())
	{
		// Handler not registered.
		return false;
	}

	m_cleanupHandlers.erase(it);
	return true;
}

void BaseInfo::RemoveExtensions(extenders::InfoExtender const& t_owner)
{
	// Remove the data owned by the extender.
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		if (&t_owner == it->second.pOwner)
		{
			it = RemoveData(it);
		}
		else
		{
			++it;
		}
	}
}

void BaseInfo::Cleanup()
{
	// Invoke all the cleanup handlers and remove them.
	// Convert the multiset to a set, which removes duplicates as we don't want to call the same handler more than once.
	std::set<ICleanupHandler*> const cleanupHandlers(m_cleanupHandlers.cbegin(), m_cleanupHandlers.cend());
	m_cleanupHandlers.clear();
	{
		// This helper class provides an RAII pattern to set the flag s_isInsideInfoCleanupHandler that disables
		// query functions in the global_registry namespace while the handlers are being invoked. This approach
		// works also in case Cleanup() ends up being called inside another Cleanup().
		// @todo Make this class a generic utility in KM.Common.
		class ScopedSetter
		{
		public:
			ScopedSetter() :
				m_previousValue(detail_rtti::s_isInsideInfoCleanupHandler)
			{
				detail_rtti::s_isInsideInfoCleanupHandler = true;
			}

			~ScopedSetter()
			{
				detail_rtti::s_isInsideInfoCleanupHandler = m_previousValue;
			}

		private:
			bool m_previousValue;
		} scopedSetter;

		for (ICleanupHandler* pHandler : cleanupHandlers)
		{
			KM_RTTI_ASSERT(pHandler, "Invalid info cleanup handler pointer found!");
			pHandler->InfoCleanupCallback(*this);
		}
	}

	// Remove all the data.
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		it = RemoveData(it);
	}
}

BaseInfo::DataMap::iterator BaseInfo::RemoveData(DataMap::const_iterator t_where)
{
	// Invoke the data handler for removal; the return value doesn't matter.
	InvokeDataHandler(t_where->second, false);

	// Remove the cleanup handler from the data value's type.
	Type const dataType = t_where->second.value.GetType();
	dataType.m_pInfo->RemoveCleanupHandler(*this);

	// Finally, erase the data from the map.
	return m_data.erase(t_where);
}

void BaseInfo::RemoveDataByType(Type t_type)
{
	for (auto it = m_data.begin(); it != m_data.end();)
	{
		if (t_type == it->second.value.GetType())
		{
			it = RemoveData(it);
		}
		else
		{
			++it;
		}
	}
}

bool BaseInfo::InvokeDataHandler(Data const& t_data, bool t_isAdded)
{
	if (t_data.pHandler)
	{
		switch (GetInfoCategory())
		{
		case EInfoCategory::Type:
			if (t_data.pHandler->fnHandlerType)
			{
				return t_data.pHandler->fnHandlerType({ static_cast<TypeInfo*>(this) }, t_data.value, t_isAdded);
			}
			break;

		case EInfoCategory::Variable:
			if (t_data.pHandler->fnHandlerVariable)
			{
				return t_data.pHandler->fnHandlerVariable({ static_cast<VariableInfo*>(this) }, t_data.value, t_isAdded);
			}
			break;

		case EInfoCategory::Function:
			if (t_data.pHandler->fnHandlerFunction)
			{
				return t_data.pHandler->fnHandlerFunction({ static_cast<FunctionInfo*>(this) }, t_data.value, t_isAdded);
			}
			break;

		case EInfoCategory::FormalArgument:
			if (t_data.pHandler->fnHandlerFormalArgument)
			{
				return t_data.pHandler->fnHandlerFormalArgument({ static_cast<FormalArgumentInfo*>(this) }, t_data.value, t_isAdded);
			}
			break;

		default:
			KM_RTTI_ASSERT(false, "Info object has unknown info category '%zu'!", std::size_t(GetInfoCategory()));
			return false;
		}
	}

	// Data is accepted by default if no handler is provided.
	return true;
}

void BaseInfo::InfoCleanupCallback(BaseInfo& t_info)
{
	RemoveDataByType({ static_cast<TypeInfo*>(&t_info) });
}
}
