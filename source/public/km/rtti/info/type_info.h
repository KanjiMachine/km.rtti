//!
//! @file   km/rtti/info/type_info.h
//! @author KanjiMachine
//! @brief  Description of a type.
//!

#pragma once

#include "basic_info.h"
#include "function_info.h"
#include "operations.h"
#include "variable_info.h"
#include "../type.h"

// KM.Common
#include <KM/Span.h>

// C++
#include <compare>
#include <cstddef>
#include <limits>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace km::rtti::extenders
{
class InfoExtender;
}

namespace km::rtti::info
{
//! @brief The type's category.
enum class ETypeCategory : std::size_t
{
	//! @brief The type is void.
	//! Void types can only have a name; no other properties can be set.
	Void,
	//! @brief The type is an arithmetic type.
	Arithmetic,
	//! @brief The type is a pointer (not a pointer to non-static member).
	Pointer,
	//! @brief The type is an enumeration.
	Enumeration,
	//! @brief The type is a class/struct.
	Class,
	//! @brief The type is an union.
	Union,
	//! @brief The type is a function.
	Function,
	//! @brief The type is a pointer to non-static member object.
	MemberObjectPointer,
	//! @brief The type is a pointer to non-static member function.
	MemberFunctionPointer
};

//! @brief Type traits.
enum class ETypeTrait : std::size_t
{
	//! @brief No traits.
	None = 0,
	//! @brief The storage used for objects of this type must be always allocated, regardless of the type's size and alignment requirements.
	//! It effectively disables use of Object's local storage for this type.
	//! It's typically used in combination with a custom allocator/deallocator.
	AlwaysAllocated = bitsz(0),
	//! @brief The type is default constructible.
	//! If the type has no custom default constructor, then it's trivially default constructible.
	DefaultConstructible = bitsz(1),
	//! @brief The type is copy constructible.
	//! If the type has no custom copy constructor, then it's trivially copy constructible.
	CopyConstructible = bitsz(2),
	//! @brief The type is move constructible.
	//! If the type has no custom move constructor, then it's trivially move constructible.
	MoveConstructible = bitsz(3),
	//! @brief The type is destructible.
	//! the type has no custom destructor, then it's trivially destructible.
	//! Non-destructible types cannot be created via the RTTI API, although it's possible to create references to such types.
	//! Native abstract types must omit this trait because it serves no purpose in RTTI.
	Destructible = bitsz(4),
	//! @brief The type is copy assignable.
	//! If the type has no custom copy assignment operator, then it's trivially copy assignable.
	CopyAssignable = bitsz(5),
	//! @brief The type is move assignable.
	//! If the type has no custom move assignment operator, then it's trivially move assignable.
	MoveAssignable = bitsz(6)
};
KM_DEFINE_BITMASK_TYPE(TypeTraits, ETypeTrait)

//! @brief Low-level class describing a base class relationship in the RTTI system.
struct BaseClassInfo
{
	//! @brief The base class' type.
	Type type;
	//! @brief The type cast function for upcasting (derived to base) and downcasting (base to derived).
	operations::TypeCast fnTypeCast;
};

//! @brief Low-level class describing a type in the RTTI system.
//! The getters provide direct access to the class members (no safety checks for the union fields), in order to be equivalent to a direct member access.
//! Support for unions and pointers to member variables/functions is currently very limited.
class KM_RTTI_API TypeInfo : public BaseInfo
{
public:
	using FunctionData = OwnedData<std::unique_ptr<FunctionInfo>>;
	using VariableData = OwnedData<std::unique_ptr<VariableInfo>>;

public:
	//! @brief Create a type info.
	//! @param t_category The type's category.
	explicit TypeInfo(ETypeCategory t_category);

	TypeInfo(TypeInfo const&) = delete;
	TypeInfo(TypeInfo&&) = delete;
	virtual ~TypeInfo();

	//! @brief Get the type's category.
	//! @return The type's category.
	ETypeCategory const& GetCategory() const { return m_categorySpecificInfo.category; }

	//! @brief Get the type's traits.
	//! @return The type's traits.
	TypeTraits const& GetTraits() const { return m_traits; }

	//! @brief Set the type's traits.
	//! @param t_traits The new traits.
	//! @return true on success; false otherwise.
	bool SetTraits(TypeTraits t_traits);

	//! @brief Get the type's name.
	//! @return The type's name.
	std::string_view const& GetName() const { return m_name; }

	//! @brief Set the type's name.
	//! @param t_name The new name.
	//! @return true on success; false otherwise.
	bool SetName(std::string_view t_name);

	//! @brief Get the type's size in bytes.
	//! @return The type's size.
	std::size_t const& GetSize() const { return m_size; }

	//! @brief Set the type's size property.
	//! @param t_size The new size.
	//! @return true on success; false otherwise.
	bool SetSize(std::size_t t_size);

	//! @brief Get the type's alignment in bytes.
	//! @return The type's alignment.
	std::size_t const& GetAlignment() const { return m_alignment; }

	//! @brief Set the type's alignment property.
	//! @param t_alignment The new alignment.
	//! @return true on success; false otherwise.
	bool SetAlignment(std::size_t t_alignment);

	//! @brief Get the type's custom allocator function.
	//! If it's nullptr, then the standard global allocator function will be used (::operator new).
	//! @return The type's custom allocator function.
	operations::Allocator const& GetCustomAllocator() const { return m_fnAllocator; }

	//! @brief Set a custom allocator function for the type.
	//! @param t_fnAllocator The new allocator function.
	//! @return true on success; false otherwise.
	bool SetCustomAllocator(operations::Allocator t_fnAllocator);

	//! @brief Get the type's custom deallocator function.
	//! If it's nullptr, then the standard global deallocator function will be used (::operator delete).
	//! @return The type's custom deallocator function.
	operations::Deallocator const& GetCustomDeallocator() const { return m_fnDeallocator; }

	//! @brief Set a custom deallocator function for the type.
	//! @param t_fnDeallocator The new deallocator function.
	//! @return true on success; false otherwise.
	bool SetCustomDeallocator(operations::Deallocator t_fnDeallocator);

	//! @brief Get the type's custom default constructor function.
	//! If the type is not default constructible, then the custom constructor won't be used.
	//! If it's nullptr and the type is default constructible, then it's considered trivially default-constructible (no op for default initialization, std::memset() to 0 for value initialization).
	//! @return The type's custom default constructor function.
	operations::DefaultConstructor const& GetCustomDefaultConstructor() const { return m_fnDefaultConstructor; }

	//! @brief Set a custom default constructor function for the type.
	//! @param t_fnDefaultConstructor The new default constructor function.
	//! @return true on success; false otherwise.
	bool SetCustomDefaultConstructor(operations::DefaultConstructor t_fnDefaultConstructor);

	//! @brief Get the type's custom copy constructor function.
	//! If the type is not copy constructible, then the custom constructor won't be used.
	//! If it's nullptr and the type is copy constructible, then it's considered trivially copy-constructible (std::memcpy() will be used).
	//! @return The type's custom copy constructor function.
	operations::CopyConstructor const& GetCustomCopyConstructor() const { return m_fnCopyConstructor; }

	//! @brief Set a custom copy constructor function for the type.
	//! @param t_fnCopyConstructor The new copy constructor function.
	//! @return true on success; false otherwise.
	bool SetCustomCopyConstructor(operations::CopyConstructor t_fnCopyConstructor);

	//! @brief Get the type's custom move constructor function.
	//! If the type is not move constructible, then the custom constructor won't be used.
	//! If it's nullptr and the type is move constructible, then it's considered trivially move-constructible (std::memcpy() will be used).
	//! @return The type's custom move constructor function.
	operations::MoveConstructor const& GetCustomMoveConstructor() const { return m_fnMoveConstructor; }

	//! @brief Set a custom move constructor function for the type.
	//! @param t_fnMoveConstructor The new move constructor function.
	//! @return true on success; false otherwise.
	bool SetCustomMoveConstructor(operations::MoveConstructor t_fnMoveConstructor);

	//! @brief Get the type's custom destructor function.
	//! If the type is not destructible, then the custom destructor won't be used.
	//! If it's nullptr and the type is destructible, then it's considered trivially destructible (no op).
	//! @return The type's custom destructor function.
	operations::Destructor const& GetCustomDestructor() const { return m_fnDestructor; }

	//! @brief Set a custom destructor function for the type.
	//! @param t_fnDestructor The new destructor function.
	//! @return true on success; false otherwise.
	bool SetCustomDestructor(operations::Destructor t_fnDestructor);

	//! If the type is not copy-assignable, then the custom operator won't be used.
	//! If it's nullptr and the type is copy-assignable, then it's considered trivially copy-assignable (std::memcpy() will be used).
	//! @return The type's custom copy assignment operator function.
	operations::CopyAssignmentOperator const& GetCustomCopyAssignmentOperator() const { return m_fnCopyAssignmentOperator; }

	//! @brief Set a custom copy assignment operator function for the type.
	//! @param t_fnCopyAssignmentOperator The new copy assignment operator function.
	//! @return true on success; false otherwise.
	bool SetCustomCopyAssignmentOperator(operations::CopyAssignmentOperator t_fnCopyAssignmentOperator);

	//! @brief Get the type's custom move assignment operator function.
	//! If the type is not move-assignable, then the custom operator won't be used.
	//! If it's nullptr and the type is move-assignable, then it's considered trivially move-assignable (std::memcpy() will be used).
	//! @return The type's custom move assignment operator function.
	operations::MoveAssignmentOperator const& GetCustomMoveAssignmentOperator() const { return m_fnMoveAssignmentOperator; }

	//! @brief Set a custom move assignment operator function for the type.
	//! @param t_fnMoveAssignmentOperator The new move assignment operator function.
	//! @return true on success; false otherwise.
	bool SetCustomMoveAssignmentOperator(operations::MoveAssignmentOperator t_fnMoveAssignmentOperator);

	//! @brief Get the type's functions.
	//! @return A vector containing this type's functions.
	std::vector<FunctionData> const& GetFunctions() const { return m_functions; }

	//! @brief Add functions to this type.
	//! On success, the function pointers will be moved into the functions vector, so they won't be valid anymore; on failure, the pointers will be left untouched.
	//! @param t_functions A span containing the functions to add; the functions must be member functions of this type.
	//! @param t_pOwner The extender owning the new functions; nullptr if there's no extender owning them.
	//! @param t_beginIndex Where to insert the new functions; if the value exceeds the current function count then the functions will be added at the end.
	//! @return true on success; false otherwise.
	bool AddFunctions(Span<std::unique_ptr<FunctionInfo>> t_functions, extenders::InfoExtender const* t_pOwner = nullptr, std::size_t t_beginIndex = std::numeric_limits<std::size_t>::max());

	//! @brief Remove functions from this type.
	//! @param t_beginIndex Low end of the range of functions to remove.
	//! @param t_count How many functions to remove.
	//! @return true if at least one function has been removed; false otherwise.
	bool RemoveFunctions(std::size_t t_beginIndex = 0, std::size_t t_count = std::numeric_limits<std::size_t>::max());

	// Pointer-specific methods.

	//! @brief Get the pointee's type for this pointer type.
	//! Access to this property is not guarded; call this method only if this type is a pointer type.
	//! @return The pointee's type.
	CvrType GetPointeeType() const { return m_categorySpecificInfo.pointerSpecific.pointeeType; }

	//! @brief Set the pointee's type for this pointer type.
	//! @param t_pointeeType The new pointee's type.
	//! @return true on success; false otherwise.
	bool SetPointeeType(CvrType t_pointeeType);

	//! @brief Get the dereference operator function for this pointer type.
	//! Access to this property is not guarded; call this method only if this type is a pointer type.
	//! @return The dereference operator function.
	operations::DereferenceOperator GetDereferenceOperator() const { return m_categorySpecificInfo.pointerSpecific.fnDereferenceOperator; }

	//! @brief Set the dereference operator function for this pointer type.
	//! @param t_fnDereferenceOperator The new dereference operator function.
	//! @return true on success; false otherwise.
	bool SetDereferenceOperator(operations::DereferenceOperator t_fnDereferenceOperator);

	// Enumeration-specific methods.

	//! @brief Get the underlying type for this enumeration type.
	//! Access to this property is not guarded; call this method only if this type is an enumeration type.
	//! @return The underlying type.
	Type GetUnderlyingType() const { return m_categorySpecificInfo.enumerationSpecific.underlyingType; }

	//! @brief Set the underlying type for this enumeration type.
	//! @param t_underlyingType The new underlying type.
	//! @return true on success; false otherwise.
	bool SetUnderlyingType(Type t_underlyingType);

	//! @brief Get the enumerators properties function for this enumeration type, if present.
	//! if the function is not available, then no info about enumerators can be retrieved.
	//! Access to this property is not guarded; call this method only if this type is an enumeration type.
	//! @return The enumerator properties function.
	operations::EnumeratorsProperties GetEnumeratorsPropertiesFunction() const { return m_categorySpecificInfo.enumerationSpecific.fnEnumeratorsProperties; }

	//! @brief Set the enumerators properties function for this pointer type.
	//! @param t_fnEnumeratorsProperties The new enumerator properties function.
	//! @return true on success; false otherwise.
	bool SetEnumeratorsPropertiesFunction(operations::EnumeratorsProperties t_fnEnumeratorsProperties);

	// Class-specific methods.

	//! @brief Get the base classes of this class type.
	//! Access to this property is not guarded; call this method only if this type is a class type.
	//! @return A vector containing the base classes of this class type.
	std::vector<BaseClassInfo> const& GetBaseClasses() const { return m_categorySpecificInfo.classSpecific.baseClasses; }

	//! @brief Set the base classes of this class type.
	//! @param t_baseClasses The new base classes.
	//! @return true on success; false otherwise.
	bool SetBaseClasses(Span<BaseClassInfo const> t_baseClasses);

	//! @brief Get the variables of this class type.
	//! Access to this property is not guarded; call this method only if this type is a class type.
	//! @return A vector containing the variables of this class type.
	std::vector<VariableData> const& GetVariables() const { return m_categorySpecificInfo.classSpecific.variables; }

	//! @brief Add variables to this class type.
	//! On success, the variable pointers will be moved into the variables vector, so they won't be valid anymore; on failure, the pointers will be left untouched.
	//! @param t_variables A span containing the variables to add; the variables must be member variables of this type.
	//! @param t_pOwner The extender owning the new variables; nullptr if there's no extender owning them.
	//! @param t_beginIndex Where to insert the new variables; if the value exceeds the current variable count then the variables will be added at the end.
	//! @return true on success; false otherwise.
	bool AddVariables(Span<std::unique_ptr<VariableInfo>> t_variables, extenders::InfoExtender const* t_pOwner = nullptr, std::size_t t_beginIndex = std::numeric_limits<std::size_t>::max());

	//! @brief Remove variables from this type.
	//! @param t_beginIndex Low end of the range of variables to remove.
	//! @param t_count How many variables to remove.
	//! @return true if at least one variable has been removed; false otherwise.
	bool RemoveVariables(std::size_t t_beginIndex = 0, std::size_t t_count = std::numeric_limits<std::size_t>::max());

	// Function-specific methods.

	//! @brief Get the return type of this function type.
	//! Access to this property is not guarded; call this method only if this type is a function type.
	//! @return The return type of this function type.
	CvrType const& GetReturnType() const { return m_categorySpecificInfo.functionSpecific.returnType; }

	//! @brief Set the return type of this function type.
	//! @param t_returnType The new return type.
	//! @return true on success; false otherwise.
	bool SetReturnType(CvrType t_returnType);

	//! @brief Get the arguments types of this function type.
	//! Access to this property is not guarded; call this method only if this type is a function type.
	//! @return The vector containing the arguments types of this function type.
	std::vector<CvrType> const& GetArgumentTypes() const { return m_categorySpecificInfo.functionSpecific.argumentsTypes; }

	//! @brief Set the arguments types of this function type.
	//! @param t_argumentTypes The new arguments types.
	//! @return true on success; false otherwise.
	bool SetArgumentTypes(Span<CvrType const> t_argumentTypes);

	// BaseInfo
	virtual EInfoCategory GetInfoCategory() const override final { return EInfoCategory::Type; }
	virtual void          RemoveExtensions(extenders::InfoExtender const& t_owner) override;
	// ~BaseInfo

	TypeInfo& operator=(TypeInfo const&) = delete;
	TypeInfo& operator=(TypeInfo&&) = delete;

private:
	// Category-specific info.
	// The union fields are active depending on the type's category and are mutually exclusive.
	struct CategorySpecificInfo
	{
		ETypeCategory category;
		union
		{
			struct
			{
				CvrType                         pointeeType;
				operations::DereferenceOperator fnDereferenceOperator;
			} pointerSpecific;

			struct
			{
				Type                              underlyingType;
				operations::EnumeratorsProperties fnEnumeratorsProperties;
			} enumerationSpecific;

			struct
			{
				std::vector<BaseClassInfo> baseClasses;
				std::vector<VariableData>  variables;
			} classSpecific;

			struct
			{
				CvrType              returnType;
				std::vector<CvrType> argumentsTypes;
			} functionSpecific;
		};

		CategorySpecificInfo(ETypeCategory t_category);
		~CategorySpecificInfo();
	} m_categorySpecificInfo;
	TypeTraits                         m_traits;
	std::string_view                   m_name;
	std::size_t                        m_size;
	std::size_t                        m_alignment;
	operations::Allocator              m_fnAllocator;
	operations::Deallocator            m_fnDeallocator;
	operations::DefaultConstructor     m_fnDefaultConstructor;
	operations::CopyConstructor        m_fnCopyConstructor;
	operations::MoveConstructor        m_fnMoveConstructor;
	operations::Destructor             m_fnDestructor;
	operations::CopyAssignmentOperator m_fnCopyAssignmentOperator;
	operations::MoveAssignmentOperator m_fnMoveAssignmentOperator;
	std::vector<FunctionData>          m_functions;
};
}
