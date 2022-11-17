//!
//! @file   Type.cc
//! @author KanjiMachine
//! @brief  Lightweight reference to a type info object.
//!

#include "Type.h"

#include "Details/Allocation.h"
#include "Details/FunctionInvocation.h"
#include "Details/FunctionTraits.h"
#include "Function.h"
#include "Object.h"
#include "Variable.h"

#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"
#include "Info/TypeInfo.h"
#include "Info/VariableInfo.h"

// KM.Common
#include <KM/SpanUtils.h>

// C++
#include <cstring>
#include <vector>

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

void* Type::Create(DefaultConstructTag) const
{
	if (m_pInfo && m_pInfo->traits.HasAll(info::TypeInfo::ETrait::Destructible | info::TypeInfo::ETrait::DefaultConstructible))
	{
		void* const pObject = detail_rtti::Allocate(*m_pInfo);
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
	if (m_pInfo && m_pInfo->traits.HasAll(info::TypeInfo::ETrait::Destructible | info::TypeInfo::ETrait::DefaultConstructible))
	{
		void* const pObject = detail_rtti::Allocate(*m_pInfo);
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
	if (m_pInfo && m_pInfo->traits.HasAll(info::TypeInfo::ETrait::Destructible | info::TypeInfo::ETrait::CopyConstructible))
	{
		void* const pObject = detail_rtti::Allocate(*m_pInfo);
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
	if (m_pInfo && m_pInfo->traits.HasAll(info::TypeInfo::ETrait::Destructible | info::TypeInfo::ETrait::MoveConstructible))
	{
		void* const pObject = detail_rtti::Allocate(*m_pInfo);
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

void* Type::Create(CustomConstructTag, Span<Object const> t_args) const
{
	if (IsClass() && IsDestructible())
	{
		// Search for a constructor function compatible with the arguments types.
		std::vector<CvrType> argumentsTypes;
		argumentsTypes.reserve(t_args.size());
		std::transform(
			t_args.cbegin(),
			t_args.cend(),
			std::back_inserter(argumentsTypes),
			[](Object const& t_object) { return t_object.GetCvrType(); });

		Function const constructor = FindConstructor(ToSpan(argumentsTypes), ELookupOption::ActualArguments | ELookupOption::DefaultArguments);
		argumentsTypes.clear();
		if (constructor)
		{
			// Invoke the constructor.
			detail_rtti::AllocatingReturnValue returnValue(*m_pInfo);
			if (detail_rtti::Invoke(*constructor.m_pInfo, returnValue, nullptr, t_args))
			{
				return returnValue.GetPointer();
			}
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

		detail_rtti::Deallocate(*m_pInfo, t_pObject);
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

bool Type::CanBeDereferenced() const
{
	return IsPointer() && m_pInfo->pointerSpecific.pointeeType.IsValid() && (m_pInfo->pointerSpecific.fnDereferenceOperator != nullptr);
}

void* Type::Dereference(void const* t_pPointer) const
{
	return Dereference(t_pPointer, nullptr);
}

void* Type::Dereference(void const volatile* t_pPointer) const
{
	return Dereference(nullptr, t_pPointer);
}

void* Type::Dereference(void const* t_pPointer, void const volatile* t_pVolatilePointer) const
{
	if (CanBeDereferenced() && !m_pInfo->pointerSpecific.pointeeType.IsConst() && !m_pInfo->pointerSpecific.pointeeType.IsVolatile())
	{
		return const_cast<void*>(m_pInfo->pointerSpecific.fnDereferenceOperator(*m_pInfo, t_pPointer, t_pVolatilePointer));
	}

	return nullptr;
}

void const* Type::ConstDereference(void const* t_pPointer) const
{
	return ConstDereference(t_pPointer, nullptr);
}

void const* Type::ConstDereference(void const volatile* t_pPointer) const
{
	return ConstDereference(nullptr, t_pPointer);
}

void const* Type::ConstDereference(void const* t_pPointer, void const volatile* t_pVolatilePointer) const
{
	if (CanBeDereferenced() && !m_pInfo->pointerSpecific.pointeeType.IsVolatile())
	{
		return const_cast<void const*>(m_pInfo->pointerSpecific.fnDereferenceOperator(*m_pInfo, t_pPointer, t_pVolatilePointer));
	}

	return nullptr;
}

void volatile* Type::VolatileDereference(void const* t_pPointer) const
{
	return VolatileDereference(t_pPointer, nullptr);
}

void volatile* Type::VolatileDereference(void const volatile* t_pPointer) const
{
	return VolatileDereference(nullptr, t_pPointer);
}

void volatile* Type::VolatileDereference(void const* t_pPointer, void const volatile* t_pVolatilePointer) const
{
	if (CanBeDereferenced() && !m_pInfo->pointerSpecific.pointeeType.IsConst())
	{
		return const_cast<void volatile*>(m_pInfo->pointerSpecific.fnDereferenceOperator(*m_pInfo, t_pPointer, t_pVolatilePointer));
	}

	return nullptr;
}

void const volatile* Type::ConstVolatileDereference(void const* t_pPointer) const
{
	return ConstVolatileDereference(t_pPointer, nullptr);
}

void const volatile* Type::ConstVolatileDereference(void const volatile* t_pPointer) const
{
	return ConstVolatileDereference(nullptr, t_pPointer);
}

void const volatile* Type::ConstVolatileDereference(void const* t_pPointer, void const volatile* t_pVolatilePointer) const
{
	if (CanBeDereferenced())
	{
		return m_pInfo->pointerSpecific.fnDereferenceOperator(*m_pInfo, t_pPointer, t_pVolatilePointer);
	}

	return nullptr;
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

bool Type::IsDerivedOf(Type t_type) const
{
	if (IsClass() && t_type.IsClass())
	{
		if (*this == t_type)
		{
			// Same class.
			return true;
		}

		// Try with each base class.
		for (auto const& [baseClass, fnTypeCast] : m_pInfo->classSpecific.baseClasses)
		{
			if (baseClass.IsDerivedOf(t_type))
			{
				return true;
			}
		}
	}

	// Not a base class.
	return false;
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
	return const_cast<void*>(CastToBase(t_type, const_cast<const void volatile*>(t_pObject), t_onlyDirectCast));
}

void const* Type::CastToBase(Type t_type, void const* t_pObject, bool t_onlyDirectCast) const
{
	return const_cast<void const*>(CastToBase(t_type, const_cast<const void volatile*>(t_pObject), t_onlyDirectCast));
}

void volatile* Type::CastToBase(Type t_type, void volatile* t_pObject, bool t_onlyDirectCast) const
{
	return const_cast<void volatile*>(CastToBase(t_type, const_cast<const void volatile*>(t_pObject), t_onlyDirectCast));
}

void const volatile* Type::CastToBase(Type t_type, void const volatile* t_pObject, bool t_onlyDirectCast) const
{
	void const volatile* pResult = nullptr;
	if (CastToBase(pResult, t_type, t_pObject, t_onlyDirectCast))
	{
		return pResult;
	}

	return nullptr;
}

bool Type::CastToBase(void const volatile*& t_pResult, Type t_type, void const volatile* t_pObject, bool t_onlyDirectCast) const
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
	return const_cast<void*>(CastToDerived(t_type, const_cast<void const volatile*>(t_pObject), t_onlyDirectCast));
}

void const* Type::CastToDerived(Type t_type, void const* t_pObject, bool t_onlyDirectCast) const
{
	return const_cast<void const*>(CastToDerived(t_type, const_cast<void const volatile*>(t_pObject), t_onlyDirectCast));
}

void volatile* Type::CastToDerived(Type t_type, void volatile* t_pObject, bool t_onlyDirectCast) const
{
	return const_cast<void volatile*>(CastToDerived(t_type, const_cast<void const volatile*>(t_pObject), t_onlyDirectCast));
}

void const volatile* Type::CastToDerived(Type t_type, void const volatile* t_pObject, bool t_onlyDirectCast) const
{
	void const volatile* pResult = nullptr;
	if (CastToDerived(pResult, t_type, t_pObject, t_onlyDirectCast))
	{
		return pResult;
	}

	return nullptr;
}

bool Type::CastToDerived(void const volatile*& t_pResult, Type t_type, void const volatile* t_pObject, bool t_onlyDirectCast) const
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

namespace detail_Type
{
// Types declared inside anonymous namespaces have internal linkage, hiding them from outside the translation unit.
namespace
{
// The functions SearchVariables() and SearchFunctions() accept a "Search Result" argument (template parameter TSearchResult).
// This type determines how the search results are stored and whether the search can continue or not.
// Any class that implements the Search Result "concept" must provide the following member functions:
// - void Process(Element const&);
//     Process a new result.
//     Element is the type being searched (either Variable or Function).
// - bool ShouldStop() const;
//     This method should return true if the search should stop immediately.

//! @brief Implementation of the "Search Result" concept that accepts the first value assigned to it and makes the search end immediately.
template<typename T>
class FirstResult
{
public:
	FirstResult() :
		m_value(),
		m_hasValue(false)
	{
	}

	T Release() { return std::move(m_value); }

	void Process(T const& t_value)
	{
		m_value = t_value;
		m_hasValue = true;
	}

	bool ShouldStop() const { return m_hasValue; }

private:
	T    m_value;
	bool m_hasValue;
};

//! @brief Implementation of the "Search Result" concept that can accept multiple values and stores them all.
//! The search is never interrupted.
template<typename T>
class MultipleResult
{
public:
	MultipleResult() :
		m_values()
	{
	}

	std::vector<T> Release() { return std::move(m_values); }

	void Process(T const& t_value)
	{
		m_values.emplace_back(t_value);
	}

	// Never stop the seach.
	constexpr bool ShouldStop() const { return false; }

private:
	std::vector<T> m_values;
};

// The function SearchFunctions() accepts a "Function Lookup Policy" argument (template parameter TFunctionLookupPolicy).
// This type determines which values are "acceptable" for the search.
// Any class that implements the Function Lookup Policy "concept" must provide the following member function:
// - bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions t_lookupOptions) const;
//     This method should return true if the function identified by t_functionInfo is "acceptable".
//     t_lookupOptions can be used to customize the search even further.

//! @brief A function lookup policy type that accepts functions with a specific name.
class LookupByName
{
public:
	explicit LookupByName(std::string_view t_name) :
		m_name(t_name)
	{
	}

	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions /*t_lookupOptions*/) const
	{
		return t_functionInfo.GetName() == m_name;
	}

private:
	std::string_view m_name;
};

//! @brief A function lookup policy type that accepts function with a compatible signature.
class LookupByArguments
{
public:
	explicit LookupByArguments(Span<CvrType const> t_argumentsTypes) :
		m_argumentsTypes(t_argumentsTypes)
	{
	}

	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions t_lookupOptions) const
	{
		// Check compatibility on number of arguments.
		std::size_t const argumentsSize = m_argumentsTypes.size();
		std::size_t const formalArgumentsSize = t_functionInfo.GetFormalArgumentsCount();
		if (t_lookupOptions & ELookupOption::DefaultArguments)
		{
			if (argumentsSize > formalArgumentsSize)
			{
				// Too many arguments.
				return false;
			}
			else if (argumentsSize < formalArgumentsSize)
			{
				// Verify that the last formal arguments have a default value.
				std::size_t i = 0;
				if (!t_functionInfo.ForEachFormalArgument(
					[&i, argumentsSize](info::FormalArgumentInfo const& t_formalArgumentInfo)
					{
						// If the actual argument is not provided then the formal argument must have a default value.
						return ((i++ < argumentsSize) || !t_formalArgumentInfo.GetDefaultValue().IsEmpty());
					}))
				{
					// Not enough default values.
					return false;
				}
			}
		}
		else
		{
			// Default value for arguments are not allowed, so the number of arguments must match exactly.
			if (argumentsSize != formalArgumentsSize)
			{
				return false;
			}
		}

		// Check compatibility on the given arguments types.
		bool const signatureMustMatch = !(t_lookupOptions & ELookupOption::ActualArguments);
		std::size_t i = 0;
		return t_functionInfo.ForEachFormalArgument(
			[this, &i, signatureMustMatch, argumentsSize](info::FormalArgumentInfo const& t_formalArgumentInfo)
			{
				if (i >= argumentsSize)
				{
					// No need to check default value arguments.
					return true;
				}

				CvrType const argumentType = m_argumentsTypes[i++];
				CvrType const formalArgumentType = t_formalArgumentInfo.GetType();
				if (signatureMustMatch)
				{
					// The type must be identical; we're checking for a function with this exact signature.
					if (argumentType != formalArgumentType)
					{
						return false;
					}
				}
				else if (formalArgumentType.IsReference())
				{
					// The argument's type must be cv-convertible to the formal argument's type.
					if (argumentType.IsConst() && !formalArgumentType.IsConst())
					{
						return false;
					}
					if (argumentType.IsVolatile() && !formalArgumentType.IsVolatile())
					{
						return false;
					}

					// Upcasting is allowed for reference arguments.
					Type const unqualifiedArgumentType = argumentType.GetUnqualifiedType();
					Type const unqualifiedFormalArgumentType = formalArgumentType.GetUnqualifiedType();
					if ((unqualifiedArgumentType != unqualifiedFormalArgumentType) && !unqualifiedArgumentType.IsDerivedOf(unqualifiedFormalArgumentType))
					{
						return false;
					}
				}
				else
				{
					// The type must match exactly (no upcasting allowed), ignoring cv-qualifiers because the arguments will be passed by value (copied).
					if (argumentType.GetUnqualifiedType() != formalArgumentType.GetUnqualifiedType())
					{
						return false;
					}
				}

				// Next argument.
				return true;
			});
	}

private:
	Span<CvrType const> m_argumentsTypes;
};

//! @brief A function lookup policy type that accepts all the functions except non-static ones that aren't cv-compatible with 'this'.
class LookupThis
{
public:
	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions t_lookupOptions) const
	{
		return
			// Static member functions ignore ConstThis and VolatileThis.
			(t_functionInfo.GetTraits() & info::FunctionInfo::ETrait::Static) ||
			// If ConstThis is set, then the method must be const.
			((!(t_lookupOptions & ELookupOption::ConstThis) || (t_functionInfo.GetTraits() & info::FunctionInfo::ETrait::Const)) &&
			// If VolatileThis is set, then the method must be volatile.
			(!(t_lookupOptions & ELookupOption::VolatileThis) || (t_functionInfo.GetTraits() & info::FunctionInfo::ETrait::Volatile)));
	}
};

//! @brief A function lookup policy type that accepts only constructor functions.
class LookupConstructor
{
public:
	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions /*t_lookupOptions*/) const
	{
		return detail_rtti::isConstructor(t_functionInfo);
	}
};

//! @brief A function lookup policy type that accepts only converting constructor functions.
class LookupConvertingConstructor
{
public:
	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions /*t_lookupOptions*/) const
	{
		return detail_rtti::isConvertingConstructor(t_functionInfo);
	}
};

//! @brief A function lookup policy type that accepts only conversion operator functions.
class LookupConversionOperator
{
public:
	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions /*t_lookupOptions*/) const
	{
		return detail_rtti::isConversionOperator(t_functionInfo);
	}
};

//! @brief A function lookup policy type that combines LookupThis and LookupByName.
class LookupThisByName : private LookupThis, private LookupByName
{
public:
	explicit LookupThisByName(std::string_view t_name) :
		LookupThis(),
		LookupByName(t_name)
	{
	}

	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions t_lookupOptions) const
	{
		return
			LookupThis::IsOk(t_functionInfo, t_lookupOptions) &&
			LookupByName::IsOk(t_functionInfo, t_lookupOptions);
	}
};

//! @brief A function lookup policy type that combines LookupThisByName and LookupByArguments.
class LookupThisByNameAndArguments : private LookupThisByName, private LookupByArguments
{
public:
	explicit LookupThisByNameAndArguments(std::string_view t_name, Span<CvrType const> t_argumentsTypes) :
		LookupThisByName(t_name),
		LookupByArguments(t_argumentsTypes)
	{
	}

	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions t_lookupOptions) const
	{
		return LookupThisByName::IsOk(t_functionInfo, t_lookupOptions)
			&& LookupByArguments::IsOk(t_functionInfo, t_lookupOptions);
	}
};


//! @brief A function lookup policy type that combines LookupConstructor and LookupByArguments.
class LookupConstructorByArguments : private LookupConstructor, private LookupByArguments
{
public:
	explicit LookupConstructorByArguments(Span<CvrType const> t_argumentsTypes) :
		LookupConstructor(),
		LookupByArguments(t_argumentsTypes)
	{
	}

	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions t_lookupOptions) const
	{
		return LookupConstructor::IsOk(t_functionInfo, t_lookupOptions)
			&& LookupByArguments::IsOk(t_functionInfo, t_lookupOptions);
	}
};

//! @brief A function lookup policy type that accepts only converting constructor functions that convert from a specific type.
class LookupConvertingConstructorByType : private LookupConvertingConstructor
{
public:
	explicit LookupConvertingConstructorByType(Type t_sourceType) :
		LookupConvertingConstructor(),
		m_sourceType(t_sourceType)
	{
	}

	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions t_lookupOptions) const
	{
		if (!LookupConvertingConstructor::IsOk(t_functionInfo, t_lookupOptions))
		{
			return false;
		}

		info::FormalArgumentInfo const* const pArgumentInfo = t_functionInfo.GetFormalArgument(0);
		if (pArgumentInfo == nullptr)
		{
			return false;
		}

		CvrType const sourceType = pArgumentInfo->GetType();
		return
			(sourceType.GetUnqualifiedType() == m_sourceType) &&
			// If ConstThis is set, then the argument must be passed either by value or const reference.
			(!(t_lookupOptions & ELookupOption::ConstThis) || (!sourceType.IsReference() || sourceType.IsConst())) &&
			// If VolatileThis is set, then the argument must be passed as volatile reference (passing by value implies a copy which we don't support with volatile).
			(!(t_lookupOptions & ELookupOption::VolatileThis) || (sourceType.IsReference() && sourceType.IsVolatile()));
	}

private:
	Type m_sourceType;
};

//! @brief A function lookup policy type that accepts only conversion operator functions that are cv-compatible with 'this' and convert to a specific type.
class LookupConversionOperatorByType : private LookupThis, private LookupConversionOperator
{
public:
	explicit LookupConversionOperatorByType(Type t_destinationType) :
		LookupThis(),
		LookupConversionOperator(),
		m_destinationType(t_destinationType)
	{
	}

	bool IsOk(info::FunctionInfo const& t_functionInfo, LookupOptions t_lookupOptions) const
	{
		return
			LookupThis::IsOk(t_functionInfo, t_lookupOptions) &&
			LookupConversionOperator::IsOk(t_functionInfo, t_lookupOptions) &&
			(t_functionInfo.GetReturnType().GetUnqualifiedType() == m_destinationType);
	}

private:
	Type m_destinationType;
};

//! @brief Signature of a function that extracts the TypeInfo object from a Type.
//! A pointer to the TypeInfo object is stored inside Type and it's not accessible to non-member functions.
//! This mechanism allows selected non-friend functions to access the private info.
using FnGetTypeInfo = info::TypeInfo const& (*)(Type);
}

//! @brief Search variables with the given name.
//! @param t_result The result object that will store the search results; different result types implement different continuation behaviours.
//! @param t_typeInfo The class type where the variables will be searched.
//! @param t_fnGetTypeInfo A function that allows to access the TypeInfo object pointed by a Type.
//! @param t_memberVariableName The name of the function to search.
//! @param t_lookupOptions Options that affect the search process.
template<typename TSearchResult>
static void SearchVariables(TSearchResult& t_result, info::TypeInfo const& t_typeInfo, FnGetTypeInfo t_fnGetTypeInfo, std::string_view t_memberVariableName, LookupOptions t_lookupOptions)
{
	for (auto const& pVariable : t_typeInfo.classSpecific.variables)
	{
		if (t_result.ShouldStop())
		{
			// Stop here.
			return;
		}

		if (pVariable && (pVariable->GetName() == t_memberVariableName))
		{
			// The variable is a valid candidate.
			t_result.Process(Variable{ pVariable.Get() });
		}
	}

	if (t_lookupOptions & ELookupOption::BaseClasses)
	{
		// Recurse into base classes.
		for (auto const& [baseClass, fnTypeCast] : t_typeInfo.classSpecific.baseClasses)
		{
			if (t_result.ShouldStop())
			{
				// Stop here.
				return;
			}

			if (baseClass.IsClass())
			{
				SearchVariables(t_result, t_fnGetTypeInfo(baseClass), t_fnGetTypeInfo, t_memberVariableName, t_lookupOptions);
			}
		}
	}
}

//! @brief Search functions according to a lookup policy.
//! @param t_result The result object that will store the search results; different result types implement different continuation behaviours.
//! @param t_typeInfo The class type where the functions will be searched.
//! @param t_fnGetTypeInfo A function that allows to access the TypeInfo object pointed by a Type.
//! @param t_lookupPolicy A policy object that determines which functions will be accepted; different policy types implement different search behaviours.
//! @param t_lookupOptions Options that affect the search process.
template<typename TSearchResult, typename TFunctionLookupPolicy>
static void SearchFunctions(TSearchResult& t_result, info::TypeInfo const& t_typeInfo, FnGetTypeInfo t_fnGetTypeInfo, TFunctionLookupPolicy const& t_lookupPolicy, LookupOptions t_lookupOptions)
{
	for (auto const& pFunction : t_typeInfo.functions)
	{
		if (t_result.ShouldStop())
		{
			// Stop here.
			return;
		}

		if (pFunction && t_lookupPolicy.IsOk(*pFunction, t_lookupOptions))
		{
			// The function is a valid candidate.
			t_result.Process(Function{ pFunction.Get() });
		}
	}

	if ((t_lookupOptions & ELookupOption::BaseClasses) && (t_typeInfo.category == info::TypeInfo::ECategory::Class))
	{
		// Recurse into base classes (class types only).
		for (auto const& [baseClass, fnTypeCast] : t_typeInfo.classSpecific.baseClasses)
		{
			if (t_result.ShouldStop())
			{
				// Stop here.
				return;
			}

			if (baseClass.IsClass())
			{
				SearchFunctions(t_result, t_fnGetTypeInfo(baseClass), t_fnGetTypeInfo, t_lookupPolicy, t_lookupOptions);
			}
		}
	}
}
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

Variable Type::FindVariable(std::string_view t_memberVariableName, LookupOptions t_lookupOptions) const
{
	if (IsClass())
	{
		detail_Type::FirstResult<Variable> result;
		detail_Type::SearchVariables(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			t_memberVariableName,
			t_lookupOptions);
		return result.Release();
	}

	return {};
}

std::vector<Variable> Type::FindVariables(std::string_view t_memberVariableName, LookupOptions t_lookupOptions) const
{
	if (IsClass())
	{
		detail_Type::MultipleResult<Variable> result;
		detail_Type::SearchVariables(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			t_memberVariableName,
			t_lookupOptions);
		return result.Release();
	}

	return {};
}

std::size_t Type::GetFunctionsCount() const
{
	if (IsValid())
	{
		return m_pInfo->functions.size();
	}

	return 0;
}

Function Type::GetFunction(std::size_t t_index) const
{
	if (IsValid() && (t_index < m_pInfo->functions.size()))
	{
		return { m_pInfo->functions[t_index].Get() };
	}

	return {};
}

std::vector<Function> Type::GetConstructors() const
{
	if (IsValid())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConstructor{},
			ELookupOption::None);
		return result.Release();
	}

	return {};
}

std::vector<Function> Type::GetConvertingConstructors() const
{
	if (IsValid())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConvertingConstructor{},
			ELookupOption::None);
		return result.Release();
	}

	return {};
}

std::vector<Function> Type::GetConversionOperators() const
{
	if (IsValid())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConversionOperator{},
			ELookupOption::None);
		return result.Release();
	}

	return {};
}

Function Type::FindFunction(std::string_view t_memberFunctionName, LookupOptions t_lookupOptions) const
{
	if (IsValid())
	{
		detail_Type::FirstResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupThisByName{ t_memberFunctionName },
			t_lookupOptions);
		return result.Release();
	}

	return {};
}

Function Type::FindFunction(std::string_view t_memberFunctionName, Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions) const
{
	if (IsValid())
	{
		detail_Type::FirstResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupThisByNameAndArguments{ t_memberFunctionName, t_argumentsTypes },
			t_lookupOptions);
		return result.Release();
	}

	return {};
}

std::vector<Function> Type::FindFunctions(std::string_view t_memberFunctionName, LookupOptions t_lookupOptions) const
{
	if (IsValid())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupThisByName{ t_memberFunctionName },
			t_lookupOptions);
		return result.Release();
	}

	return {};
}

std::vector<Function> Type::FindFunctions(std::string_view t_memberFunctionName, Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions) const
{
	if (IsValid())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupThisByNameAndArguments{ t_memberFunctionName, t_argumentsTypes },
			t_lookupOptions);
		return result.Release();
	}

	return {};
}

Function Type::FindConstructor(Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions) const
{
	if (IsValid())
	{
		detail_Type::FirstResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConstructorByArguments{ t_argumentsTypes },
			t_lookupOptions & ~ELookupOption::BaseClasses);
		return result.Release();
	}

	return {};
}

std::vector<Function> Type::FindConstructors(Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions) const
{
	if (IsValid())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConstructorByArguments{ t_argumentsTypes },
			t_lookupOptions & ~ELookupOption::BaseClasses);
		return result.Release();
	}

	return {};
}

Function Type::FindConvertingConstructor(Type t_sourceType, LookupOptions t_lookupOptions) const
{
	if (t_sourceType.IsValid() && IsValid())
	{
		detail_Type::FirstResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConvertingConstructorByType{ t_sourceType },
			t_lookupOptions & ~ELookupOption::BaseClasses);
		return result.Release();
	}

	return {};
}

std::vector<Function> Type::FindConvertingConstructors(Type t_sourceType, LookupOptions t_lookupOptions) const
{
	if (t_sourceType.IsValid() && IsValid())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConvertingConstructorByType{ t_sourceType },
			t_lookupOptions & ~ELookupOption::BaseClasses);
		return result.Release();
	}

	return {};
}

Function Type::FindConversionOperator(Type t_destinationType, LookupOptions t_lookupOptions) const
{
	if (t_destinationType.IsValid() && IsValid())
	{
		detail_Type::FirstResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConversionOperatorByType{ t_destinationType },
			t_lookupOptions & ~ELookupOption::BaseClasses);
		return result.Release();
	}

	return {};
}

std::vector<Function> Type::FindConversionOperators(Type t_destinationType, LookupOptions t_lookupOptions) const
{
	if (t_destinationType.IsValid() && IsValid())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			detail_Type::LookupConversionOperatorByType{ t_destinationType },
			t_lookupOptions & ~ELookupOption::BaseClasses);
		return result.Release();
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
