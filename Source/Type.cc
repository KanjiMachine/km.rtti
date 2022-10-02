//!
//! @file   Type.cc
//! @author KanjiMachine
//! @brief  Lightweight reference to a type info object.
//!

#include "Type.h"

#include "Function.h"
#include "Object.h"
#include "Variable.h"

#include "Info/FunctionInfo.h"
#include "Info/TypeInfo.h"
#include "Info/VariableInfo.h"

// KM.Common
#include <KM/SpanUtils.h>

// C++
#include <cstring>
#include <new>

namespace km::rtti
{
Type::Type(info::TypeInfo* t_pInfo) noexcept :
	m_pInfo(t_pInfo)
{
}

Type::Type(Type&& t_other) noexcept :
	m_pInfo(std::exchange(t_other.m_pInfo, nullptr))
{
}

Type& Type::operator=(Type&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_pInfo = std::exchange(t_other.m_pInfo, nullptr);
	}

	return *this;
}

bool Type::IsVoid() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::Void);
	}

	return false;
}

bool Type::IsArithmetic() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::Arithmetic);
	}

	return false;
}

bool Type::IsPointer() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::Pointer);
	}

	return false;
}

bool Type::IsEnum() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::Enum);
	}

	return false;
}

bool Type::IsClass() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::Class);
	}

	return false;
}

bool Type::IsUnion() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::Union);
	}

	return false;
}

bool Type::IsFunction() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::Function);
	}

	return false;
}

bool Type::IsMemberPointer() const
{
	if (m_pInfo)
	{
		return ((m_pInfo->category == info::TypeInfo::ECategory::MemberObjectPointer) || (m_pInfo->category == info::TypeInfo::ECategory::MemberFunctionPointer));
	}

	return false;
}

bool Type::IsMemberObjectPointer() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::MemberObjectPointer);
	}

	return false;
}

bool Type::IsMemberFunctionPointer() const
{
	if (m_pInfo)
	{
		return (m_pInfo->category == info::TypeInfo::ECategory::MemberFunctionPointer);
	}

	return false;
}

std::string_view Type::GetName() const
{
	if (m_pInfo)
	{
		return m_pInfo->name;
	}

	return {};
}

std::size_t Type::GetSize() const
{
	if (m_pInfo)
	{
		return m_pInfo->size;
	}

	return 0;
}

std::size_t Type::GetAlignment() const
{
	if (m_pInfo)
	{
		return m_pInfo->alignment;
	}

	return 0;
}

bool Type::IsDefaultConstructible() const
{
	if (m_pInfo)
	{
		return m_pInfo->traits & info::TypeInfo::ETrait::DefaultConstructible;
	}

	return false;
}

bool Type::IsCopyConstructible() const
{
	if (m_pInfo)
	{
		return m_pInfo->traits & info::TypeInfo::ETrait::CopyConstructible;
	}

	return false;
}

bool Type::IsMoveConstructible() const
{
	if (m_pInfo)
	{
		return m_pInfo->traits & info::TypeInfo::ETrait::MoveConstructible;
	}

	return false;
}

bool Type::IsDestructible() const
{
	if (m_pInfo)
	{
		return m_pInfo->traits & info::TypeInfo::ETrait::Destructible;
	}

	return false;
}

bool Type::IsCopyAssignable() const
{
	if (m_pInfo)
	{
		return m_pInfo->traits & info::TypeInfo::ETrait::CopyAssignable;
	}

	return false;
}

bool Type::IsMoveAssignable() const
{
	if (m_pInfo)
	{
		return m_pInfo->traits & info::TypeInfo::ETrait::MoveAssignable;
	}

	return false;
}

namespace detail_Type
{
// @todo Unify with detail_Object::Allocate().
static void* Allocate(info::TypeInfo const& t_info)
{
	if (t_info.fnAllocator)
	{
		// Use the custom allocator.
		return t_info.fnAllocator(t_info, t_info.size, t_info.alignment);
	}
	else if (t_info.alignment <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global new operator with default alignment.
		return ::operator new(t_info.size);
	}
	else
	{
		// Use the global new operator with custom alignment.
		return ::operator new(t_info.size, std::align_val_t{ t_info.alignment });
	}
}

// @todo Unify with detail_Object::Deallocate().
static void Deallocate(info::TypeInfo const& t_info, void* t_pData)
{
	if (t_info.fnDeallocator)
	{
		// Use the custom deallocator.
		t_info.fnDeallocator(t_info, t_pData, t_info.alignment);
	}
	else if (t_info.alignment <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global delete operator with default alignment.
		return ::operator delete(t_pData);
	}
	else
	{
		// Use the global delete operator with custom alignment.
		return ::operator delete(t_pData, std::align_val_t{ t_info.alignment });
	}
}
}

void* Type::Create(DefaultConstructTag) const
{
	if (IsDefaultConstructible())
	{
		void* const pObject = detail_Type::Allocate(*m_pInfo);
		if (pObject)
		{
			// Invoke the custom default constructor if available.
			// Nothing to do for trivially default constructible types.
			if (m_pInfo->fnDefaultConstructor)
			{
				m_pInfo->fnDefaultConstructor(*m_pInfo, pObject, false);
			}

			return pObject;
		}
	}

	return nullptr;
}

void* Type::Create(ValueConstructTag) const
{
	if (IsDefaultConstructible())
	{
		void* const pObject = detail_Type::Allocate(*m_pInfo);
		if (pObject)
		{
			// Invoke the custom default constructor if available.
			if (m_pInfo->fnDefaultConstructor)
			{
				m_pInfo->fnDefaultConstructor(*m_pInfo, pObject, true);
			}
			else
			{
				// Use std::memset() for trivially default constructible types.
				std::memset(pObject, 0, m_pInfo->size);
			}

			return pObject;
		}
	}

	return nullptr;
}

void* Type::Create(CopyConstructTag, void const* t_pOther) const
{
	if (t_pOther && IsCopyConstructible())
	{
		void* const pObject = detail_Type::Allocate(*m_pInfo);
		if (pObject)
		{
			// Invoke the custom copy constructor if available.
			if (m_pInfo->fnCopyConstructor)
			{
				m_pInfo->fnCopyConstructor(*m_pInfo, pObject, t_pOther);
			}
			else
			{
				// Use std::memcpy() for trivially copy constructible types.
				std::memcpy(pObject, t_pOther, m_pInfo->size);
			}

			return pObject;
		}
	}

	return nullptr;
}

void* Type::Create(MoveConstructTag, void* t_pOther) const
{
	if (t_pOther && IsMoveConstructible())
	{
		void* const pObject = detail_Type::Allocate(*m_pInfo);
		if (pObject)
		{
			// Invoke the custom move constructor if available.
			if (m_pInfo->fnMoveConstructor)
			{
				m_pInfo->fnMoveConstructor(*m_pInfo, pObject, t_pOther);
			}
			else
			{
				// Use std::memcpy() for trivially move constructible types.
				std::memcpy(pObject, t_pOther, m_pInfo->size);
			}

			return pObject;
		}
	}

	return nullptr;
}

void Type::Destroy(void* t_pObject) const
{
	if (t_pObject && IsDestructible())
	{
		// Invoke the custom destructor if available.
		// Nothing to do for trivially destructible types.
		if (m_pInfo->fnDestructor)
		{
			m_pInfo->fnDestructor(*m_pInfo, t_pObject);
		}

		detail_Type::Deallocate(*m_pInfo, t_pObject);
	}
}

CvrType Type::GetPointeeType() const
{
	if (IsPointer())
	{
		return m_pInfo->pointerSpecific.pointeeType;
	}

	return {};
}

Type Type::GetUnderlyingType() const
{
	if (IsEnum())
	{
		return m_pInfo->enumSpecific.underlyingType;
	}

	return {};
}

std::size_t Type::GetEnumeratorsCount() const
{
	if (IsEnum() && m_pInfo->enumSpecific.fnGetEnumeratorsProperties)
	{
		std::size_t size;
		if (m_pInfo->enumSpecific.fnGetEnumeratorsProperties(*m_pInfo, &size, operations::EEnumProperty::Count, 0))
		{
			return size;
		}
	}

	return 0;
}

Object Type::GetEnumeratorValue(std::size_t t_index) const
{
	if (IsEnum() && m_pInfo->enumSpecific.fnGetEnumeratorsProperties)
	{
		Object value;
		if (value.Create(kDefaultConstruct, *this))
		{
			void* const pValue = value.Cast(*this);
			if (pValue && m_pInfo->enumSpecific.fnGetEnumeratorsProperties(*m_pInfo, pValue, operations::EEnumProperty::Value, t_index))
			{
				return std::move(value);
			}
		}
	}

	return {};
}

std::string_view Type::GetEnumeratorName(std::size_t t_index) const
{
	if (IsEnum() && m_pInfo->enumSpecific.fnGetEnumeratorsProperties)
	{
		std::string_view name;
		if (m_pInfo->enumSpecific.fnGetEnumeratorsProperties(*m_pInfo, &name, operations::EEnumProperty::Name, t_index))
		{
			return name;
		}
	}

	return {};
}

std::size_t Type::GetBaseClassesCount() const
{
	if (IsClass())
	{
		return m_pInfo->classSpecific.baseClasses.size();
	}

	return 0;
}

Type Type::GetBaseClass(std::size_t t_index) const
{
	if (IsClass() && (t_index < m_pInfo->classSpecific.baseClasses.size()))
	{
		return m_pInfo->classSpecific.baseClasses[t_index].type;
	}

	return {};
}

void* Type::CastToBase(Type t_type, void* t_pObject, bool t_onlyDirectCast) const
{
	return const_cast<void*>(CastToBase(t_type, const_cast<const void*>(t_pObject), t_onlyDirectCast));
}

void const* Type::CastToBase(Type t_type, void const* t_pObject, bool t_onlyDirectCast) const
{
	void const* pResult = nullptr;
	if (CastToBase(pResult, t_type, t_pObject, t_onlyDirectCast))
	{
		return pResult;
	}

	return nullptr;
}

bool Type::CastToBase(void const*& t_pResult, Type t_type, void const* t_pObject, bool t_onlyDirectCast) const
{
	if (IsClass() && t_type.IsClass())
	{
		// Try with direct base classes.
		for (auto const& [baseClass, fnTypeCast] : m_pInfo->classSpecific.baseClasses)
		{
			if (t_type == baseClass)
			{
				if (fnTypeCast)
				{
					t_pResult = fnTypeCast(*m_pInfo, t_type, true, t_pObject);
				}
				return true;
			}
		}

		if (!t_onlyDirectCast)
		{
			// Try also with non-direct base classes.
			for (auto const& [baseClass, fnTypeCast] : m_pInfo->classSpecific.baseClasses)
			{
				if (fnTypeCast)
				{
					if (baseClass.CastToBase(t_pResult, t_type, fnTypeCast(*m_pInfo, baseClass, true, t_pObject), true))
					{
						return true;
					}
				}
			}
		}

		// Not a base class.
	}

	return false;
}

void* Type::CastToDerived(Type t_type, void* t_pObject, bool t_onlyDirectCast) const
{
	return const_cast<void*>(CastToDerived(t_type, const_cast<void const*>(t_pObject), t_onlyDirectCast));
}

void const* Type::CastToDerived(Type t_type, void const* t_pObject, bool t_onlyDirectCast) const
{
	void const* pResult = nullptr;
	if (CastToDerived(pResult, t_type, t_pObject, t_onlyDirectCast))
	{
		return pResult;
	}

	return nullptr;
}

bool Type::CastToDerived(void const*& t_pResult, Type t_type, void const* t_pObject, bool t_onlyDirectCast) const
{
	if (IsClass() && t_type.IsClass())
	{
		// Try with direct base classes of the derived type.
		for (auto const& [baseClass, fnTypeCast] : t_type.m_pInfo->classSpecific.baseClasses)
		{
			if (*this == baseClass)
			{
				if (fnTypeCast)
				{
					t_pResult = fnTypeCast(*t_type.m_pInfo, *this, false, t_pObject);
				}
				return true;
			}
		}

		if (!t_onlyDirectCast)
		{
			// Try also with non-direct base classes of the derived type.
			for (auto const& [baseClass, fnTypeCast] : t_type.m_pInfo->classSpecific.baseClasses)
			{
				if (fnTypeCast)
				{
					if (baseClass.CastToBase(t_pResult, *this, t_pObject, true))
					{
						t_pResult = fnTypeCast(*t_type.m_pInfo, baseClass, false, t_pResult);
						return true;
					}
				}
			}
		}

		// Not a derived class.
	}

	return false;
}

std::size_t Type::GetVariablesCount() const
{
	if (IsClass())
	{
		return m_pInfo->classSpecific.variables.size();
	}

	return 0;
}

Variable Type::GetVariable(std::size_t t_index) const
{
	if (IsClass() && (t_index < m_pInfo->classSpecific.variables.size()))
	{
		return { m_pInfo->classSpecific.variables[t_index].Get() };
	}

	return {};
}

Variable Type::FindVariable(std::string_view t_memberName, bool t_checkBaseClasses) const
{
	if (IsClass())
	{
		for (auto const& pVariable : m_pInfo->classSpecific.variables)
		{
			if (pVariable && (pVariable->name == t_memberName))
			{
				return { pVariable.Get() };
			}
		}

		if (t_checkBaseClasses)
		{
			// Recursively check base classes.
			for (auto const& [baseClass, fnTypeCast] : m_pInfo->classSpecific.baseClasses)
			{
				Variable const baseClassVariable = baseClass.FindVariable(t_memberName);
				if (baseClassVariable.IsValid())
				{
					return baseClassVariable;
				}
			}
		}

		// Not found.
	}

	return {};
}

std::size_t Type::GetFunctionsCount() const
{
	if (IsClass())
	{
		return m_pInfo->classSpecific.functions.size();
	}

	return 0;
}

Function Type::GetFunction(std::size_t t_index) const
{
	if (IsClass() && (t_index < m_pInfo->classSpecific.functions.size()))
	{
		return { m_pInfo->classSpecific.functions[t_index].Get() };
	}

	return {};
}

Function Type::FindFunction(std::string_view t_memberName, bool t_checkBaseClasses) const
{
	if (IsClass())
	{
		for (auto const& pFunction : m_pInfo->classSpecific.functions)
		{
			if (pFunction && (pFunction->name == t_memberName))
			{
				return { pFunction.Get() };
			}
		}

		if (t_checkBaseClasses)
		{
			// Recursively check base classes.
			for (auto const& [baseClass, fnTypeCast] : m_pInfo->classSpecific.baseClasses)
			{
				Function const baseClassFunction = baseClass.FindFunction(t_memberName);
				if (baseClassFunction.IsValid())
				{
					return baseClassFunction;
				}
			}
		}

		// Not found.
	}

	return {};
}

CvrType Type::GetReturnType() const
{
	if (IsFunction())
	{
		return m_pInfo->functionSpecific.returnType;
	}

	return {};
}

Span<CvrType const> Type::GetArgumentTypes() const
{
	if (IsFunction())
	{
		return ToSpan(m_pInfo->functionSpecific.argumentsTypes);
	}

	return {};
}

Object Type::GetData(km::Uuid t_dataUuid) const
{
	if (m_pInfo)
	{
		return m_pInfo->GetData(t_dataUuid);
	}

	return {};
}

CvrType::CvrType() :
	m_pInfo(nullptr),
	m_cvrTraits(ETrait::None)
{
}

CvrType::CvrType(Type t_type, bool t_isConst, bool t_isVolatile, bool t_isReference, bool t_isRValueReference) :
	m_pInfo(t_type.m_pInfo)
{
	if (m_pInfo)
	{
		m_cvrTraits =
			(ETrait::Const * t_isConst) |
			(ETrait::Volatile * t_isVolatile) |
			(ETrait::Reference * t_isReference) |
			(ETrait::RValueReference * (t_isReference && t_isRValueReference));
	}
	else
	{
		m_cvrTraits = ETrait::None;
	}
}

CvrType CvrType::AddConst() const
{
	return CvrType{ m_pInfo, true, IsVolatile(), IsReference(), IsRValueReference() };
}

CvrType CvrType::AddVolatile() const
{
	return CvrType{ m_pInfo, IsConst(), true, IsReference(), IsRValueReference() };
}

CvrType CvrType::AddLValueReference() const
{
	return CvrType{ m_pInfo, IsConst(), IsVolatile(), true, false };
}

CvrType CvrType::AddRValueReference() const
{
	return CvrType{ m_pInfo, IsConst(), IsVolatile(), true, true };
}

CvrType CvrType::RemoveConst() const
{
	return CvrType{ m_pInfo, false, IsVolatile(), IsReference(), IsRValueReference() };
}

CvrType CvrType::RemoveVolatile() const
{
	return CvrType{ m_pInfo, IsConst(), false, IsReference(), IsRValueReference() };
}

CvrType CvrType::RemoveReference() const
{
	return CvrType{ m_pInfo, IsConst(), IsVolatile(), false, false };
}
}
