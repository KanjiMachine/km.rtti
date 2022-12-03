//!
//! @file   Info/TypeInfo.cc
//! @author KanjiMachine
//! @brief  Type info object.
//!

#include "Info/TypeInfo.h"

#include "AssertHelper.h"
#include "Object.h"
#include "Registry.h"
#include "System.h"
#include "SystemPrivate.h"
#include "Type.h"

// C++
#include <algorithm>
#include <new>
#include <utility>

namespace km::rtti::info
{
namespace detail_TypeInfo
{
//! @brief Perform in-place value initialization of t_object.
template<typename T>
static void initialize(T& t_object)
{
	::new (&t_object) T{};
}

//! @brief Perform in-place destruction of t_object.
template<typename T>
static void destroy(T& t_object)
{
	t_object.~T();
}

// @todo Unify with detail_FunctionInfo::sumWithLimit().
static std::size_t sumWithLimit(std::size_t t_a, std::size_t t_b, std::size_t t_limit)
{
	std::size_t const result = t_a + t_b;
	// If an overflow occurs then the limit has been exceeded for sure.
	if ((result > t_limit) || (result < t_a))
	{
		return t_limit;
	}
	return result;
}
}

TypeInfo::TypeInfo(ETypeCategory t_category) :
	BaseInfo(),
	m_traits(ETypeTrait::None),
	m_name(),
	m_size(0),
	m_alignment(0),
	m_fnAllocator(nullptr),
	m_fnDeallocator(nullptr),
	m_fnDefaultConstructor(nullptr),
	m_fnCopyConstructor(nullptr),
	m_fnMoveConstructor(nullptr),
	m_fnDestructor(nullptr),
	m_fnCopyAssignmentOperator(nullptr),
	m_fnMoveAssignmentOperator(nullptr),
	m_functions(),
	m_categorySpecificInfo(t_category)
{
	// Register this type with the global registry.
	KM_RTTI_ASSERT(detail_rtti::s_pGlobalRegistry != nullptr, "Type info object cannot be constructed if the RTTI system is not available.");
	detail_rtti::s_pGlobalRegistry->AddType({ this });
}

TypeInfo::~TypeInfo()
{
	// Remove all the attached data and execute the cleanup handlers while this info is still valid.
	Cleanup();

	// Unregister this type from the global registry.
	KM_RTTI_ASSERT(detail_rtti::s_pGlobalRegistry != nullptr, "Type info object cannot be destroyed if the RTTI system is not available.");
	detail_rtti::s_pGlobalRegistry->RemoveType({ this });
}

bool TypeInfo::SetTraits(TypeTraits t_traits)
{
	// Void types have no custom traits.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_traits = t_traits;
	return true;
}

bool TypeInfo::SetName(std::string_view t_name)
{
	m_name = t_name;
	return true;
}

bool TypeInfo::SetSize(std::size_t t_size)
{
	// Void types have no size.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_size = t_size;
	return true;
}

bool TypeInfo::SetAlignment(std::size_t t_alignment)
{
	// Void types have no alignment.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_alignment = t_alignment;
	return true;
}

bool TypeInfo::SetCustomAllocator(operations::Allocator t_fnAllocator)
{
	// Void types cannot be allocated or deallocated.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_fnAllocator = t_fnAllocator;
	return true;
}

bool TypeInfo::SetCustomDeallocator(operations::Deallocator t_fnDeallocator)
{
	// Void types cannot be allocated or deallocated.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_fnDeallocator = t_fnDeallocator;
	return true;
}

bool TypeInfo::SetCustomDefaultConstructor(operations::DefaultConstructor t_fnDefaultConstructor)
{
	// Void types cannot have a costructor.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_fnDefaultConstructor = t_fnDefaultConstructor;
	return true;
}

bool TypeInfo::SetCustomCopyConstructor(operations::CopyConstructor t_fnCopyConstructor)
{
	// Void types cannot have a costructor.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_fnCopyConstructor = t_fnCopyConstructor;
	return true;
}

bool TypeInfo::SetCustomMoveConstructor(operations::MoveConstructor t_fnMoveConstructor)
{
	// Void types cannot have a costructor.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_fnMoveConstructor = t_fnMoveConstructor;
	return true;
}

bool TypeInfo::SetCustomDestructor(operations::Destructor t_fnDestructor)
{
	// Void types cannot have a destructor.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_fnDestructor = t_fnDestructor;
	return true;
}

bool TypeInfo::SetCustomCopyAssignmentOperator(operations::CopyAssignmentOperator t_fnCopyAssignmentOperator)
{
	// Void types cannot have operators.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_fnCopyAssignmentOperator = t_fnCopyAssignmentOperator;
	return true;
}

bool TypeInfo::SetCustomMoveAssignmentOperator(operations::MoveAssignmentOperator t_fnMoveAssignmentOperator)
{
	// Void types cannot have operators.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	m_fnMoveAssignmentOperator = t_fnMoveAssignmentOperator;
	return true;
}

bool TypeInfo::AddFunctions(Span<std::unique_ptr<FunctionInfo>> t_functions, extenders::InfoExtender const* t_pOwner, std::size_t t_beginIndex)
{
	// Void types cannot have member functions.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	// Check that all the functions to add are valid member functions for this type.
	for (auto const& pFunction : t_functions)
	{
		if (!pFunction || (this != pFunction->GetObjectType()))
		{
			return false;
		}
	}

	auto fnInsert =
		[t_pOwner](std::unique_ptr<FunctionInfo> t_pInfo) -> FunctionData
		{
			return { std::move(t_pInfo), t_pOwner };
		};

	m_functions.reserve(m_functions.size() + t_functions.size());
	if (t_beginIndex >= m_functions.size())
	{
		// Append.
		std::transform(
			std::make_move_iterator(t_functions.begin()),
			std::make_move_iterator(t_functions.end()),
			std::back_inserter(m_functions),
			fnInsert);
	}
	else
	{
		// Insert at t_beginIndex.
		std::transform(
			std::make_move_iterator(t_functions.begin()),
			std::make_move_iterator(t_functions.end()),
			std::inserter(m_functions, m_functions.begin() + t_beginIndex),
			fnInsert);
	}
	return true;
}

bool TypeInfo::RemoveFunctions(std::size_t t_beginIndex, std::size_t t_count)
{
	// Void types cannot have member functions.
	if (m_categorySpecificInfo.category == ETypeCategory::Void)
	{
		return false;
	}

	std::size_t const beginIndex = std::min(t_beginIndex, m_functions.size());
	std::size_t const endIndex = detail_TypeInfo::sumWithLimit(beginIndex, t_count, m_functions.size());
	if (beginIndex == endIndex)
	{
		// Nothing to erase.
		return false;
	}

	m_functions.erase(m_functions.cbegin() + beginIndex, m_functions.cbegin() + endIndex);
	return true;
}

bool TypeInfo::SetPointeeType(CvrType t_pointeeType)
{
	// Pointers only.
	if (m_categorySpecificInfo.category != ETypeCategory::Pointer)
	{
		return false;
	}

	m_categorySpecificInfo.pointerSpecific.pointeeType = t_pointeeType;
	return true;
}

bool TypeInfo::SetDereferenceOperator(operations::DereferenceOperator t_fnDereferenceOperator)
{
	// Pointers only.
	if (m_categorySpecificInfo.category != ETypeCategory::Pointer)
	{
		return false;
	}

	m_categorySpecificInfo.pointerSpecific.fnDereferenceOperator = t_fnDereferenceOperator;
	return true;
}

bool TypeInfo::SetUnderlyingType(Type t_underlyingType)
{
	// Enumerations  only.
	if (m_categorySpecificInfo.category != ETypeCategory::Enumeration)
	{
		return false;
	}

	m_categorySpecificInfo.enumerationSpecific.underlyingType = t_underlyingType;
	return true;
}

bool TypeInfo::SetEnumeratorsPropertiesFunction(operations::EnumeratorsProperties t_fnEnumeratorsProperties)
{
	// Enumerations only.
	if (m_categorySpecificInfo.category != ETypeCategory::Enumeration)
	{
		return false;
	}

	m_categorySpecificInfo.enumerationSpecific.fnEnumeratorsProperties = t_fnEnumeratorsProperties;
	return true;
}

bool TypeInfo::SetBaseClasses(Span<BaseClassInfo const> t_baseClasses)
{
	// Classes only.
	if (m_categorySpecificInfo.category != ETypeCategory::Class)
	{
		return false;
	}

	// Check that all the base class infos are valid before replacing the current ones.
	for (BaseClassInfo const& baseClass : t_baseClasses)
	{
		if (!baseClass.type.IsClass() || (baseClass.fnTypeCast == nullptr))
		{
			return false;
		}
	}

	m_categorySpecificInfo.classSpecific.baseClasses.clear();
	m_categorySpecificInfo.classSpecific.baseClasses.reserve(t_baseClasses.size());
	std::copy(t_baseClasses.cbegin(), t_baseClasses.cend(), std::back_inserter(m_categorySpecificInfo.classSpecific.baseClasses));
	return true;
}

bool TypeInfo::AddVariables(Span<std::unique_ptr<VariableInfo>> t_variables, extenders::InfoExtender const* t_pOwner, std::size_t t_beginIndex)
{
	// Classes only.
	if (m_categorySpecificInfo.category != ETypeCategory::Class)
	{
		return false;
	}

	// Check that all the variables to add are valid member variables for this type.
	for (auto const& pVariable : t_variables)
	{
		if (!pVariable || (this != pVariable->GetObjectType()))
		{
			return false;
		}
	}

	auto fnInsert =
		[t_pOwner](std::unique_ptr<VariableInfo> t_pInfo) -> VariableData
		{
			return { std::move(t_pInfo), t_pOwner };
		};

	m_categorySpecificInfo.classSpecific.variables.reserve(m_categorySpecificInfo.classSpecific.variables.size() + t_variables.size());
	if (t_beginIndex >= m_categorySpecificInfo.classSpecific.variables.size())
	{
		// Append.
		std::transform(
			std::make_move_iterator(t_variables.begin()),
			std::make_move_iterator(t_variables.end()),
			std::back_inserter(m_categorySpecificInfo.classSpecific.variables),
			fnInsert);
	}
	else
	{
		// Insert at t_index.
		std::transform(
			std::make_move_iterator(t_variables.begin()),
			std::make_move_iterator(t_variables.end()),
			std::inserter(m_categorySpecificInfo.classSpecific.variables, m_categorySpecificInfo.classSpecific.variables.begin() + t_beginIndex),
			fnInsert);
	}
	return true;
}

bool TypeInfo::RemoveVariables(std::size_t t_beginIndex, std::size_t t_count)
{
	// Classes only.
	if (m_categorySpecificInfo.category != ETypeCategory::Class)
	{
		return false;
	}

	std::size_t const beginIndex = std::min(t_beginIndex, m_categorySpecificInfo.classSpecific.variables.size());
	std::size_t const endIndex = detail_TypeInfo::sumWithLimit(beginIndex, t_count, m_categorySpecificInfo.classSpecific.variables.size());
	if (beginIndex == endIndex)
	{
		// Nothing to erase.
		return false;
	}

	m_categorySpecificInfo.classSpecific.variables.erase(m_categorySpecificInfo.classSpecific.variables.cbegin() + beginIndex, m_categorySpecificInfo.classSpecific.variables.cbegin() + endIndex);
	return true;
}

bool TypeInfo::SetReturnType(CvrType t_returnType)
{
	// Functions only.
	if (m_categorySpecificInfo.category != ETypeCategory::Function)
	{
		return false;
	}

	m_categorySpecificInfo.functionSpecific.returnType = t_returnType;
	return true;
}

bool TypeInfo::SetArgumentTypes(Span<CvrType const> t_argumentTypes)
{
	// Functions only.
	if (m_categorySpecificInfo.category != ETypeCategory::Function)
	{
		return false;
	}

	// Check that all the argument types are valid before replacing the current ones.
	for (CvrType const& argumentType : t_argumentTypes)
	{
		if (!argumentType.IsValid())
		{
			return false;
		}
	}

	m_categorySpecificInfo.functionSpecific.argumentsTypes.clear();
	m_categorySpecificInfo.functionSpecific.argumentsTypes.reserve(t_argumentTypes.size());
	std::copy(t_argumentTypes.cbegin(), t_argumentTypes.cend(), std::back_inserter(m_categorySpecificInfo.functionSpecific.argumentsTypes));
	return true;
}

void TypeInfo::RemoveExtensions(extenders::InfoExtender const& t_owner)
{
	BaseInfo::RemoveExtensions(t_owner);

	auto const fnFilter =
		[&t_owner](auto const& t_data) -> bool
		{
			if (&t_owner == t_data.pOwner)
			{
				return true;
			}

			// The data is not removed, but it might have extensions owned by t_owner.
			t_data.data->RemoveExtensions(t_owner);
			return false;
		};

	m_functions.erase(
		std::remove_if(
			m_functions.begin(),
			m_functions.end(),
			fnFilter),
		m_functions.end());

	if (m_categorySpecificInfo.category == ETypeCategory::Class)
	{
		m_categorySpecificInfo.classSpecific.variables.erase(
			std::remove_if(
				m_categorySpecificInfo.classSpecific.variables.begin(),
				m_categorySpecificInfo.classSpecific.variables.end(),
				fnFilter),
			m_categorySpecificInfo.classSpecific.variables.end());
	}
}

TypeInfo::CategorySpecificInfo::CategorySpecificInfo(ETypeCategory t_category) :
	category(t_category)
{
	// Initialize the union members according to the category.
	switch (category)
	{
	case ETypeCategory::Pointer:
		detail_TypeInfo::initialize(pointerSpecific.pointeeType);
		detail_TypeInfo::initialize(pointerSpecific.fnDereferenceOperator);
		break;

	case ETypeCategory::Enumeration:
		detail_TypeInfo::initialize(enumerationSpecific.underlyingType);
		detail_TypeInfo::initialize(enumerationSpecific.fnEnumeratorsProperties);
		break;

	case ETypeCategory::Class:
		detail_TypeInfo::initialize(classSpecific.baseClasses);
		detail_TypeInfo::initialize(classSpecific.variables);
		break;

	case ETypeCategory::Function:
		detail_TypeInfo::initialize(functionSpecific.returnType);
		detail_TypeInfo::initialize(functionSpecific.argumentsTypes);
		break;

	default:
		break;
	}
}

TypeInfo::CategorySpecificInfo::~CategorySpecificInfo()
{
	// Destroy the union members according to the category.
	switch (category)
	{
	case ETypeCategory::Pointer:
		detail_TypeInfo::destroy(pointerSpecific.fnDereferenceOperator);
		detail_TypeInfo::destroy(pointerSpecific.pointeeType);
		break;

	case ETypeCategory::Enumeration:
		detail_TypeInfo::destroy(enumerationSpecific.fnEnumeratorsProperties);
		detail_TypeInfo::destroy(enumerationSpecific.underlyingType);
		break;

	case ETypeCategory::Class:
		detail_TypeInfo::destroy(classSpecific.variables);
		detail_TypeInfo::destroy(classSpecific.baseClasses);
		break;

	case ETypeCategory::Function:
		detail_TypeInfo::destroy(functionSpecific.returnType);
		detail_TypeInfo::destroy(functionSpecific.argumentsTypes);
		break;

	default:
		break;
	}
}
}
