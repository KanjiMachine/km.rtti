//!
//! @file   km/rtti/type.h
//! @author KanjiMachine
//! @brief  Lightweight reference to a type info object and with a safer API.
//!

#pragma once

#include "tags.h"

// KM.Common
#include <KM/BitMask.h>
#include <KM/Span.h>
#include <KM/Traits.h>
#include <KM/Uuid.h>

// C++
#include <functional>
#include <string_view>
#include <vector>

namespace km::rtti
{
class CvrType;
class Function;
class Object;
class Registry;
class Variable;
}

namespace km::rtti::info
{
class BaseInfo;
class FormalArgumentInfo;
class TypeInfo;
}

namespace km::rtti
{
//! @brief Flags that affect the lookup process for member functions within the Find...() functions.
enum class ELookupOption
{
	//! @brief No special behavior.
	None = 0,
	//! @brief Also search into base classes, recursively (only for class types).
	BaseClasses = bit(0),
	//! @brief Treat the arguments types list as actual argument types.
	//! Certain conversions will be attempted when matching the function signature.
	//! If it's not set, then the types are considered as formal argument types, thus requiring an exact signature match.
	ActualArguments = bit(1),
	//! @brief Allow use of default argument values when matching the signature.
	DefaultArguments = bit(2),
	//! @brief Ignore non-static functions that can't be invoked on a const this.
	ConstThis = bit(3),
	//! @brief Ignore non-static functions that can't be invoked on a volatile this.
	VolatileThis = bit(4)
};
KM_DEFINE_BITMASK_TYPE(LookupOptions, ELookupOption)

class KM_RTTI_API Type
{
	friend class CvrType;
	friend class Object;
	friend class Registry;
	friend class info::FormalArgumentInfo;
	friend class info::BaseInfo;

public:
	Type(info::TypeInfo* t_pInfo = nullptr) noexcept;
	Type(Type const&) noexcept = default;
	Type(Type&&) noexcept;
	~Type() noexcept = default;

	Type& operator=(Type const&) noexcept = default;
	Type& operator=(Type&&) noexcept;

	static Type Invalid() noexcept { return Type(); }

	bool IsValid() const noexcept { return m_pInfo != nullptr; }

	bool IsVoid() const;
	bool IsArithmetic() const;
	bool IsPointer() const;
	bool IsEnum() const;
	bool IsClass() const;
	bool IsUnion() const;
	bool IsFunction() const;
	bool IsMemberPointer() const;
	bool IsMemberObjectPointer() const;
	bool IsMemberFunctionPointer() const;

	std::string_view GetName() const;
	std::size_t GetSize() const;
	std::size_t GetAlignment() const;

	bool IsDefaultConstructible() const;
	bool IsCopyConstructible() const;
	bool IsMoveConstructible() const;
	bool IsDestructible() const;
	bool IsCopyAssignable() const;
	bool IsMoveAssignable() const;

	//! @brief Allocate an object of this type and perform default initialization.
	//! The created object MUST be destroyed later with Destroy().
	//! @return A pointer to the created object, or nullptr if this type is invalid or not default constructible or not destructible.
	void* Create(DefaultConstructTag) const;

	//! @brief Allocate an object of this type and perform value initialization.
	//! The created object MUST be destroyed later with Destroy().
	//! @return A pointer to the created object, or nullptr if this type is invalid or not default constructible or not destructible.
	void* Create(ValueConstructTag) const;

	//! @brief Allocate an object of this type and perform copy initialization from another object of the same type.
	//! The created object MUST be destroyed later with Destroy().
	//! @return A pointer to the created object, or nullptr if this type is invalid or not copy constructible or not destructible.
	void* Create(CopyConstructTag, void const* t_pOther) const;

	//! @brief Allocate an object of this type and perform move initialization from another object of the same type.
	//! The created object MUST be destroyed later with Destroy().
	//! @return A pointer to the created object, or nullptr if this type is invalid or not move constructible or not destructible.
	void* Create(MoveConstructTag, void* t_pOther) const;

	//! @brief Allocate an object of this type and initialize it using a custom constructor.
	//! Only class types support custom constructors.
	//! The created object MUST be destroyed later with Destroy().
	//! @return A pointer to the created object, or nullptr if this type is invalid or not constructible with the given arguments or not destructible.
	void* Create(CustomConstructTag, Span<Object const> t_args) const;

	//! @brief Destroy an object of this type that was created with Create().
	//! @param t_pObject A pointer to the created object.
	void Destroy(void* t_pObject) const;

	//! @brief Get the pointee type for this pointer type.
	//! @return The pointee type.
	CvrType GetPointeeType() const;

	//! @brief Check whether this pointer type supports dereferencing.
	//! Some pointer types (e.g. pointer to function) don't support dereferencing.
	//! @return true if dereferencing is supported; false otherwise.
	bool CanBeDereferenced() const;

	//! @brief Dereference an object of this pointer type.
	//! Any attempt to dereference a pointer to cv-qualified type using this method will fail.
	//! @param t_pPointer Pointer to the object of this pointer type to dereference.
	//! @return A pointer to the dereferenced object on success; nullptr otherwise.
	void* Dereference(void const* t_pPointer) const;
	void* Dereference(void const volatile* t_pPointer) const;

	//! @brief Dereference an object of this pointer type.
	//! Any attempt to dereference a pointer to volatile using this method will fail.
	//! @param t_pPointer Pointer to the object of this pointer type to dereference.
	//! @return A const pointer to the dereferenced object on success; nullptr otherwise.
	void const* ConstDereference(void const* t_pPointer) const;
	void const* ConstDereference(void const volatile* t_pPointer) const;

	//! @brief Dereference an object of this pointer type.
	//! Any attempt to dereference a pointer to const using this method will fail.
	//! @param t_pPointer Pointer to the object of this pointer type to dereference.
	//! @return A volatile pointer to the dereferenced object on success; nullptr otherwise.
	void volatile* VolatileDereference(void const* t_pPointer) const;
	void volatile* VolatileDereference(void const volatile* t_pPointer) const;

	//! @brief Dereference an object of this pointer type.
	//! @param t_pPointer Pointer to the object of this pointer type to dereference.
	//! @return A const volatile pointer to the dereferenced object on success; nullptr otherwise.
	void const volatile* ConstVolatileDereference(void const* t_pPointer) const;
	void const volatile* ConstVolatileDereference(void const volatile* t_pPointer) const;

	//! @brief Get the underlying type for this enum type.
	//! @return The underlying type.
	Type GetUnderlyingType() const;

	//! @brief Get the amount of enumerators for this enum type.
	//! @return The amount of enumerators.
	std::size_t GetEnumeratorsCount() const;

	//! @brief Get the value of the enumerator at t_index for this enum type.
	//! @return An Object holding the enumerator's value on success, an empty object otherwise.
	Object GetEnumeratorValue(std::size_t t_index) const;

	//! @brief Get the name of the enumerator at t_index for this enum type.
	//! @return A string view holding the enumerator's name on success, an empty string view otherwise.
	std::string_view GetEnumeratorName(std::size_t t_index) const;

	//! @brief Check whether this type is a class that derives from a given type.
	//! @param t_type The class to check.
	//! @return true if this type is a class that derives from t_type, false otherwise.
	bool IsDerivedOf(Type t_type) const;

	//! @brief Get the amount of base classes of this class type.
	//! @return The amount of base classes on success; 0 otherwise.
	std::size_t GetBaseClassesCount() const;

	//! @brief Get the base class at index.
	//! @param t_index The index of the base class to get.
	//! @return The base class' type on success; an invalid type otherwise.
	Type GetBaseClass(std::size_t t_index) const;

	//! @brief Cast a (cv-qualified) pointer to an object of this class type to one of its base class types (upcasting).
	//! @param t_type The base type to cast to.
	//! @param t_pObject Pointer to the object of this type to cast.
	//! @param t_onlyDirectCast If true, then only cast to direct base classes is performed.
	//! @return A (cv-qualified) pointer to the base class type, or nullptr if the cast was not possible.
	void*                CastToBase(Type t_type, void* t_pObject, bool t_onlyDirectCast = false) const;
	void const*          CastToBase(Type t_type, void const* t_pObject, bool t_onlyDirectCast = false) const;
	void volatile*       CastToBase(Type t_type, void volatile* t_pObject, bool t_onlyDirectCast = false) const;
	void const volatile* CastToBase(Type t_type, void const volatile* t_pObject, bool t_onlyDirectCast = false) const;

	//! @brief Cast a (cv-qualified) pointer to an object of this class type to one of its derived class types (downcasting).
	//! @param t_type The derived type to cast to.
	//! @param t_pObject Pointer to the object of this type to cast.
	//! @param t_onlyDirectCast If true, then only cast to direct derived classes is performed.
	//! @return A (cv-qualified) pointer to the derived class type, or nullptr if the cast was not possible.
	void*                CastToDerived(Type t_type, void* t_pObject, bool t_onlyDirectCast = false) const;
	void const*          CastToDerived(Type t_type, void const* t_pObject, bool t_onlyDirectCast = false) const;
	void volatile*       CastToDerived(Type t_type, void volatile* t_pObject, bool t_onlyDirectCast = false) const;
	void const volatile* CastToDerived(Type t_type, void const volatile* t_pObject, bool t_onlyDirectCast = false) const;

	//! @brief Get the amount of member variables in this class type (base classes excluded).
	//! @return The amount of member variables in this class type on success; 0 otherwise.
	std::size_t GetVariablesCount() const;

	//! @brief Get the member variable at t_index.
	//! Base classes are excluded.
	//! @param t_index The index of the variable.
	//! @return The member variable on success; an invalid variable otherwise.
	Variable GetVariable(std::size_t t_index) const;

	//! @brief Find a member variable by name.
	//! @param t_memberVariableName The name of the member variable to look for.
	//! @param t_lookupOptions Options that affect the lookup process; options except BaseClasses are ignored.
	//! @return The first member variable with the given name on success; an invalid variable otherwise.
	Variable FindVariable(std::string_view t_memberVariableName, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find member variables by name.
	//! @param t_memberVariableName The name of the member variables to look for.
	//! @param t_lookupOptions Options that affect the lookup process; options except BaseClasses are ignored.
	//! @return A vector containing all the member variables with the given name on success; an empty vector otherwise.
	std::vector<Variable> FindVariables(std::string_view t_memberVariableName, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Get the amount of member functions in this type (base classes excluded for class types).
	//! @return The amount of member functions in this type on success; 0 otherwise.
	std::size_t GetFunctionsCount() const;

	//! @brief Get the member function at t_index.
	//! Base classes are excluded for class types.
	//! @param t_index The index of the function.
	//! @return The member function on success; an invalid function otherwise.
	Function GetFunction(std::size_t t_index) const;

	//! @brief Get all the constructor functions for this type.
	//! Any static member function whose return type (including cvr-qualifiers) matches the object type is considered a constructor function.
	//! @return A vector containing all the constructor functions for this type.
	std::vector<Function> GetConstructors() const;

	//! @brief Get all the converting constructor functions for this type.
	//! @return A vector containing all the converting constructor functions for this type.
	std::vector<Function> GetConvertingConstructors() const;

	//! @brief Get all the conversion operator functions for this type.
	//! @return A vector containing all the conversion operator functions for this type.
	std::vector<Function> GetConversionOperators() const;

	//! @brief Find a member function by name.
	//! @param t_memberFunctionName The name of the member function to look for.
	//! @param t_lookupOptions Options that affect the lookup process; the options ActualArguments and DefaultArguments are ignored.
	//! @return The first member function with the given name on success; an invalid function otherwise.
	Function FindFunction(std::string_view t_memberFunctionName, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find a member function by name and argument types.
	//! @param t_memberFunctionName The name of the member function to look for.
	//! @param t_argumentsTypes The argument types that the function must accept.
	//! @param t_lookupOptions Options that affect the lookup process.
	//! @return The first member function with the given name and whose signature is compatible with the arguments type list on success; an invalid function otherwise.
	Function FindFunction(std::string_view t_memberFunctionName, Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find member functions by name.
	//! This method returns a set of overloaded functions.
	//! @param t_memberFunctionName The name of the member functions to look for.
	//! @param t_lookupOptions Options that affect the lookup process; the options ActualArguments and DefaultArguments are ignored.
	//! @return A vector containing all the member functions with the given name on success; an empty vector otherwise.
	std::vector<Function> FindFunctions(std::string_view t_memberFunctionName, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find member functions by name and argument types.
	//! This method returns a set of overloaded functions.
	//! @param t_memberFunctionName The name of the member functions to look for.
	//! @param t_argumentsTypes The argument types that the function must accept.
	//! @param t_lookupOptions Options that affect the lookup process.
	//! @return A vector containing all the member functions with the given name and whose signature is compatible with the arguments type list on success; an empty vector otherwise.
	std::vector<Function> FindFunctions(std::string_view t_memberFunctionName, Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find a constructor function for this type that is compatible with the given argument types.
	//! @param t_argumentsTypes The argument types that the constructor function must accept.
	//! @param t_lookupOptions Options that affect the lookup process; options except ActualArguments and DefaultArguments are ignored.
	//! @return The first constructor function whose signature is compatible with the arguments type list on success; an invalid function otherwise.
	Function FindConstructor(Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find constructor functions for this type that are compatible with the given argument types.
	//! This method returns a set of overloaded functions.
	//! @param t_argumentsTypes The argument types that the constructor function must accept.
	//! @param t_lookupOptions Options that affect the lookup process; options except ActualArguments and DefaultArguments are ignored.
	//! @return A vector containing all the constructor functions whose signature is compatible with the arguments type list on success; an empty vector otherwise.
	std::vector<Function> FindConstructors(Span<CvrType const> t_argumentsTypes, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find a converting constructor function from a specific type to this type.
	//! The option ConstThis and VolatileThis apply to the source type instead of this type.
	//! @param t_sourceType The type to convert from.
	//! @param t_lookupOptions Options that affect the lookup process; options except ConstThis and VolatileThis are ignored.
	//! @return The first converting constructor function that converts from t_sourceType on success; an invalid function otherwise.
	Function FindConvertingConstructor(Type t_sourceType, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find converting constructor functions from a specific type to this type.
	//! The option ConstThis and VolatileThis apply to the source type instead of this type.
	//! This method returns a set of overloaded functions.
	//! @param t_sourceType The type to convert from.
	//! @param t_lookupOptions Options that affect the lookup process; options except ConstThis and VolatileThis are ignored.
	//! @return A vector containing all the converting constructor functions that convert from t_sourceType on success; an empty vector otherwise.
	std::vector<Function> FindConvertingConstructors(Type t_sourceType, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find a conversion operator function from this type to a specific type.
	//! @param t_destinationType The type to convert to.
	//! @param t_lookupOptions Options that affect the lookup process; options except ConstThis and VolatileThis are ignored.
	//! @return The first conversion operator function that converts to t_destinationType on success; an invalid function otherwise.
	Function FindConversionOperator(Type t_destinationType, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Find conversion operator functions from this type to a specific type.
	//! This method returns a set of overloaded functions.
	//! @param t_destinationType The type to convert to.
	//! @param t_lookupOptions Options that affect the lookup process; options except ConstThis and VolatileThis are ignored.
	//! @return A vector containing all the conversion operator functions that converts to t_destinationType on success; an empty vector otherwise.
	std::vector<Function> FindConversionOperators(Type t_destinationType, LookupOptions t_lookupOptions = ELookupOption::None) const;

	//! @brief Get the return type for this function type.
	//! @return The return type, or an invalid type if this type is not a function type.
	CvrType GetReturnType() const;

	//! @brief Get the argument types for this function type.
	//! @return A span with the argument types, or an empty span if this type is not a function type.
	Span<CvrType const> GetArgumentTypes() const;

	//! @brief Get custom data attached to this type.
	//! @param t_dataUuid The UUID of the data object to retrieve.
	//! @return A const reference to the data, or an empty object if no data with the given UUID was found.
	Object GetData(km::Uuid t_dataUuid) const;

	std::size_t GetHash() const noexcept { return std::hash<info::TypeInfo*>{}(m_pInfo); }

	bool operator==(Type const& t_other) const { return m_pInfo == t_other.m_pInfo; }
	bool operator!=(Type const& t_other) const { return m_pInfo != t_other.m_pInfo; }
	bool operator<(Type const& t_other) const { return m_pInfo < t_other.m_pInfo; }
	bool operator<=(Type const& t_other) const { return m_pInfo <= t_other.m_pInfo; }
	bool operator>(Type const& t_other) const { return m_pInfo > t_other.m_pInfo; }
	bool operator>=(Type const& t_other) const { return m_pInfo >= t_other.m_pInfo; }

	operator bool() const { return IsValid(); }

private:
	void*                Dereference(void const* t_pPointer, void const volatile* t_pVolatilePointer) const;
	void const*          ConstDereference(void const* t_pPointer, void const volatile* t_pVolatilePointer) const;
	void volatile*       VolatileDereference(void const* t_pPointer, void const volatile* t_pVolatilePointer) const;
	void const volatile* ConstVolatileDereference(void const* t_pPointer, void const volatile* t_pVolatilePointer) const;
	bool                 CastToBase(void const volatile*& t_pResult, Type t_type, void const volatile* t_pObject, bool t_onlyDirectCast) const;
	bool                 CastToDerived(void const volatile*& t_pResult, Type t_type, void const volatile* t_pObject, bool t_onlyDirectCast) const;

protected:
	info::TypeInfo* m_pInfo;
};

class KM_RTTI_API CvrType
{
	enum class ETrait : size_t
	{
		None            = 0,
		Const           = bitsz(0),
		Volatile        = bitsz(1),
		Reference       = bitsz(2),
		RValueReference = bitsz(3)
	};
	KM_DEFINE_CLASS_BITMASK_TYPE(Traits, ETrait)

public:
	CvrType();
	CvrType(info::TypeInfo* t_pInfo, bool t_isConst, bool t_isVolatile, bool t_isReference, bool t_isRValueReference);
	explicit CvrType(Type t_type, bool t_isConst = false, bool t_isVolatile = false, bool t_isReference = false, bool t_isRValueReference = false);

	static CvrType Invalid() { return {}; }

	bool IsValid() const { return (m_pInfo != nullptr); }

	Type GetUnqualifiedType() const { return { m_pInfo }; }
	bool IsConst() const { return m_cvrTraits.HasAny(ETrait::Const); }
	bool IsVolatile() const { return m_cvrTraits.HasAny(ETrait::Volatile); }
	bool IsReference() const { return m_cvrTraits.HasAny(ETrait::Reference); }
	bool IsLValueReference() const { return m_cvrTraits.HasAny(ETrait::Reference) && !m_cvrTraits.HasAny(ETrait::RValueReference); }
	bool IsRValueReference() const { return m_cvrTraits.HasAll(ETrait::Reference | ETrait::RValueReference); }

	[[nodiscard]] CvrType AddConst() const;
	[[nodiscard]] CvrType AddVolatile() const;
	[[nodiscard]] CvrType AddLValueReference() const;
	[[nodiscard]] CvrType AddRValueReference() const;

	[[nodiscard]] CvrType RemoveConst() const;
	[[nodiscard]] CvrType RemoveVolatile() const;
	[[nodiscard]] CvrType RemoveReference() const;

	std::size_t GetHash() const noexcept { return std::hash<info::TypeInfo*>{}(m_pInfo) ^ std::hash<Traits>{}(m_cvrTraits); }

	bool operator==(CvrType const& t_other) const { return (m_pInfo == t_other.m_pInfo) && (m_cvrTraits == t_other.m_cvrTraits); }
	bool operator!=(CvrType const& t_other) const { return (m_pInfo != t_other.m_pInfo) || (m_cvrTraits != t_other.m_cvrTraits); }
	bool operator<(CvrType const& t_other)  const { return (m_pInfo < t_other.m_pInfo) || ((m_pInfo == t_other.m_pInfo) && (m_cvrTraits < t_other.m_cvrTraits)); }
	bool operator<=(CvrType const& t_other) const { return (m_pInfo < t_other.m_pInfo) || ((m_pInfo == t_other.m_pInfo) && (m_cvrTraits <= t_other.m_cvrTraits)); }
	bool operator>(CvrType const& t_other)  const { return (m_pInfo > t_other.m_pInfo) || ((m_pInfo == t_other.m_pInfo) && (m_cvrTraits > t_other.m_cvrTraits)); }
	bool operator>=(CvrType const& t_other) const { return (m_pInfo > t_other.m_pInfo) || ((m_pInfo == t_other.m_pInfo) && (m_cvrTraits >= t_other.m_cvrTraits)); }

	operator bool() const { return IsValid(); }

private:
	info::TypeInfo* m_pInfo;
	Traits          m_cvrTraits;
};
}

//! Specialization of std::hash for km::rtti::Type.
template<>
struct std::hash<km::rtti::Type>
{
	std::size_t operator()(km::rtti::Type const& t_type) const noexcept { return t_type.GetHash(); }
};

//! Specialization of std::hash for km::rtti::CvrType.
template<>
struct std::hash<km::rtti::CvrType>
{
	std::size_t operator()(km::rtti::CvrType const& t_type) const noexcept { return t_type.GetHash(); }
};
