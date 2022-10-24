//!
//! @file   Type.cc
//! @author KanjiMachine
//! @brief  Lightweight reference to a type info object.
//!

#include "Type.h"

#include "Allocation.h"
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
#include <new>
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
	if (IsDefaultConstructible())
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
	if (IsDefaultConstructible())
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
	if (t_pOther && IsCopyConstructible())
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
	if (t_pOther && IsMoveConstructible())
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

namespace detail_Type
{
// Types declared inside anonymous namespaces have internal linkage, hiding them from outside the translation unit.
namespace
{
//! @brief A result type that accepts the first value assigned to it and makes the search end immediately.
template<typename T>
class FirstResult
{
public:
	FirstResult() :
		m_value(),
		m_hasValue(false)
	{
	}

	T& Get() { return m_value; }

	void Set(T const& t_value)
	{
		m_value = t_value;
		m_hasValue = true;
	}

	explicit operator bool() const { return m_hasValue; }

private:
	T    m_value;
	bool m_hasValue;
};

//! @brief A result type that can accept multiple values, and stores them all.
//! The search is never interrupted.
template<typename T>
class MultipleResult
{
public:
	MultipleResult() :
		m_values()
	{
	}

	std::vector<T>& Get() { return m_values; }

	void Set(T const& t_value)
	{
		m_values.emplace_back(t_value);
	}

	// Never stop the seach.
	explicit constexpr operator bool() const { return false; }

private:
	std::vector<T> m_values;
};

//! @brief Signature of a function that extracts the TypeInfo object from a Type.
//! A pointer to the TypeInfo object is stored inside Type and it's not accessible to non-member functions.
//! This mechanism allows selected non-friend functions to access the private info.
using FnGetTypeInfo = info::TypeInfo const& (*)(Type);
}

//! @brief Search variables with the given name.
//! @param t_result The result object that will store the search results; different result types implement different search behaviors.
//! @param t_typeInfo The class type where the variables will be searched.
//! @param t_fnGetTypeInfo A function that allows to access the TypeInfo object pointed by a Type.
//! @param t_memberFunctionName The name of the function to search.
//! @param t_argumentsTypes Optional list of argument types to match against the function's signature; if it's an empty optional, then the function's signature is not checked.
//! @param t_lookupOptions The lookup strategy to use; it determines how the search is carried on.
template<typename TResult>
static void SearchVariables(TResult& t_result, info::TypeInfo const& t_typeInfo, FnGetTypeInfo t_fnGetTypeInfo, std::string_view t_memberVariableName, LookupOptions t_lookupOptions)
{
	for (auto const& pVariable : t_typeInfo.classSpecific.variables)
	{
		if (t_result)
		{
			// Stop here.
			return;
		}

		if (pVariable && (pVariable->name == t_memberVariableName))
		{
			// The variable is a valid candidate.
			t_result.Set(Variable{ pVariable.Get() });
		}
	}

	if (t_lookupOptions & ELookupOption::BaseClasses)
	{
		// Recurse into base classes.
		for (auto const& [baseClass, fnTypeCast] : t_typeInfo.classSpecific.baseClasses)
		{
			if (t_result)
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

//! @brief Check whether the given function's signature is compatible with the given list of argument types, according to the specified lookup strategy.
//! @param t_functionInfo The function info to check.
//! @param t_argumentsTypes The argument types to verify against the function.
//! @param t_lookupOptions The lookup strategy; it determines how the signature is matched against the arguments types list.
//! @return true if it's compatible, false otherwise.
static bool IsSignatureCompatible(info::FunctionInfo const& t_functionInfo, Span<CvrType const> const& t_argumentsTypes, LookupOptions t_lookupOptions)
{
	// Check compatibility on number of arguments.
	std::size_t const argumentsSize = t_argumentsTypes.size();
	std::size_t const formalArgumentsSize = t_functionInfo.formalArguments.size();
	if (t_lookupOptions & ELookupOption::DefaultArguments)
	{
		if (argumentsSize > formalArgumentsSize)
		{
			// Too many arguments.
			return false;
		}

		// Check that the remaining formal arguments have a default value.
		for (std::size_t i = argumentsSize; i < formalArgumentsSize; ++i)
		{
			info::FormalArgumentInfo const* const pArgumentInfo = t_functionInfo.formalArguments[i].get();
			if ((pArgumentInfo == nullptr) || pArgumentInfo->GetDefaultValue().IsEmpty())
			{
				// No default value for the formal argument.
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
	for (std::size_t i = 0; i < argumentsSize; ++i)
	{
		info::FormalArgumentInfo const* const pArgumentInfo = t_functionInfo.formalArguments[i].get();
		if (pArgumentInfo == nullptr)
		{
			return false;
		}

		CvrType const argumentType = t_argumentsTypes[i];
		CvrType const formalArgumentType = pArgumentInfo->GetType();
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
	}

	// Function signature is compatible.
	return true;
}

//! @brief Search functions with the given name and (optionally) compatible with the given arguments types list.
//! @param t_result The result object that will store the search results; different result types implement different search behaviors.
//! @param t_typeInfo The class type where the functions will be searched.
//! @param t_fnGetTypeInfo A function that allows to access the TypeInfo object pointed by a Type.
//! @param t_memberFunctionName The name of the function to search.
//! @param t_argumentsTypes Optional list of argument types to match against the function's signature; if it's an empty optional, then the function's signature is not checked.
//! @param t_lookupOptions The lookup strategy to use; it determines how the search is carried on.
template<typename TResult>
static void SearchFunctions(TResult& t_result, info::TypeInfo const& t_typeInfo, FnGetTypeInfo t_fnGetTypeInfo, std::string_view t_memberFunctionName, std::optional<Span<CvrType const>> const& t_argumentsTypes, LookupOptions t_lookupOptions)
{
	for (auto const& pFunction : t_typeInfo.classSpecific.functions)
	{
		if (t_result)
		{
			// Stop here.
			return;
		}

		if (!pFunction || (pFunction->name != t_memberFunctionName))
		{
			// Invalid function or name mismatch.
			continue;
		}

		if (t_argumentsTypes && !IsSignatureCompatible(*pFunction, t_argumentsTypes.value(), t_lookupOptions))
		{
			// Function not compatible with the given arguments.
			continue;
		}

		// The function is a valid candidate.
		t_result.Set(Function{ pFunction.Get() });
	}

	if (t_lookupOptions & ELookupOption::BaseClasses)
	{
		// Recurse into base classes.
		for (auto const& [baseClass, fnTypeCast] : t_typeInfo.classSpecific.baseClasses)
		{
			if (t_result)
			{
				// Stop here.
				return;
			}

			if (baseClass.IsClass())
			{
				SearchFunctions(t_result, t_fnGetTypeInfo(baseClass), t_fnGetTypeInfo, t_memberFunctionName, t_argumentsTypes, t_lookupOptions);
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
		return result.Get();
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
		return result.Get();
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

Function Type::FindFunction(std::string_view t_memberFunctionName, LookupOptions t_lookupOptions) const
{
	if (IsClass())
	{
		detail_Type::FirstResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			t_memberFunctionName,
			std::nullopt,
			t_lookupOptions);
		return result.Get();
	}

	return {};
}

Function Type::FindFunction(std::string_view t_memberFunctionName, Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions) const
{
	if (IsClass())
	{
		detail_Type::FirstResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			t_memberFunctionName,
			std::make_optional(t_argumentsTypes),
			t_lookupOptions);
		return result.Get();
	}

	return {};
}

std::vector<Function> Type::FindFunctions(std::string_view t_memberFunctionName, LookupOptions t_lookupOptions) const
{
	if (IsClass())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			t_memberFunctionName,
			std::nullopt,
			t_lookupOptions);
		return result.Get();
	}

	return {};
}

std::vector<Function> Type::FindFunctions(std::string_view t_memberFunctionName, Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions) const
{
	if (IsClass())
	{
		detail_Type::MultipleResult<Function> result;
		detail_Type::SearchFunctions(
			result,
			*m_pInfo,
			[](Type t_type) -> info::TypeInfo const& { return *t_type.m_pInfo; },
			t_memberFunctionName,
			std::make_optional(t_argumentsTypes),
			t_lookupOptions);
		return result.Get();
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
