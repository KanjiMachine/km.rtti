//!
//! @file   TypeInfo.h
//! @author KanjiMachine
//! @brief  Type info object.
//!

#pragma once

#include "ExtendableInfo.h"
#include "Operations.h"
#include "SafeInfo.h"
#include "SafeInfoPointer.h"
#include "../Type.h"

// C++
#include <compare>
#include <cstddef>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace km::rtti::info
{
class FunctionInfo;
class VariableInfo;
}

namespace km::rtti::info
{
//! @brief Class that collects information about a base class.
struct BaseClassInfo
{
	//! @brief The base class' type.
	Type type;
	//! @brief The type cast function for upcasting (derived to base) and downcasting (base to derived).
	operations::TypeCast fnTypeCast;
};

//! @brief Class that collects information and operators for a type.
//! When a TypeInfo object is created, it automatically registers itself in the global type registry
//! and deregisters upon destruction.
struct KM_RTTI_API TypeInfo : SafeInfo, ExtendableInfo
{
	//! @brief The type's category.
	enum class ECategory : std::size_t
	{
		Void,                  //!< The type is void.
		Arithmetic,            //!< The type is an arithmetic type.
		Pointer,               //!< The type is a pointer (not a pointer to non-static member).
		Enum,                  //!< The type is an enumeration.
		Class,                 //!< The type is a class/struct.
		Union,                 //!< The type is an union.
		Function,              //!< The type is a function.
		MemberObjectPointer,   //!< The type is a pointer to non-static member object.
		MemberFunctionPointer, //!< The type is a pointer to non-static member function.
	};

	//! @brief Type traits.
	enum class ETrait : std::size_t
	{
		None                 = 0,        //!< No traits.
		AlwaysAllocated      = bitsz(0), //!< The storage used for objects of this type must be always allocated, regardless of the type's size and alignment requirements (it effectively disables use of Object's local storage for this type). It's typically used in combination with a custom allocator/deallocator.
		DefaultConstructible = bitsz(1), //!< The type is default constructible. If fnDefaultConstructor is nullptr then it's trivially default constructible.
		CopyConstructible    = bitsz(2), //!< The type is copy constructible. If fnCopyConstructor is nullptr then it's trivially copy constructible.
		MoveConstructible    = bitsz(3), //!< The type is move constructible. If fnMoveConstructor is nullptr then it's trivially move constructible.
		Destructible         = bitsz(4), //!< The type is destructible. If fnDestructor is nullptr then it's trivially destructible. Non-destructible types cannot be created via the RTTI API (although references to them can be). Native abstract types must omit their destructor as it serves no purpose in RTTI.
		CopyAssignable       = bitsz(5), //!< The type is copy assignable. It fnCopyAssignmentOperator is nullptr then it's trivially copy assignable.
		MoveAssignable       = bitsz(6)  //!< The type is move assignable. It fnMoveAssignmentOperator is nullptr then it's trivially move assignable.
	};
	KM_DEFINE_CLASS_BITMASK_TYPE(Traits, ETrait)

	//! @brief The TypeInfo's category cannot be changed after construction.
	explicit TypeInfo(ECategory t_category);
	TypeInfo(TypeInfo const&) = delete;
	TypeInfo(TypeInfo&&) = delete;
	~TypeInfo();

	TypeInfo& operator=(TypeInfo const&) = delete;
	TypeInfo& operator=(TypeInfo&&) = delete;

	//! @brief The type's category.
	ECategory const category;
	//! @brief Additional type traits.
	Traits traits;
	//! @brief Implementation-defined name for the type.
	std::string_view name;
	//! @brief The type's size in bytes.
	std::size_t size;
	//! @brief The type's alignment in bytes.
	std::size_t alignment;
	//! @brief Custom allocator function for the type.
	//! If nullptr, then the standard global allocator function is used (::operator new).
	operations::Allocator fnAllocator;
	//! @brief Custom deallocator function for the type.
	//! If nullptr, then the standard global deallocator function is used (::operator delete).
	operations::Deallocator fnDeallocator;
	//! @brief Custom default constructor.
	//! Required only if the type is default constructible and not trivially default constructible.
	operations::DefaultConstructor fnDefaultConstructor;
	//! @brief Custom copy constructor.
	//! Required only if the type is copy constructible and not trivially copy constructible.
	operations::CopyConstructor fnCopyConstructor;
	//! @brief Custom move constructor.
	//! Required only if the type is move constructible and not trivially move constructible.
	operations::MoveConstructor fnMoveConstructor;
	//! @brief Custom destructor.
	//! Required only if the type is destructible and not trivially destructible.
	operations::Destructor fnDestructor;
	//! @brief Custom copy assignment operator.
	//! Required only if the type is copy assignable and not trivially copy assignable.
	operations::CopyAssignmentOperator fnCopyAssignmentOperator;
	//! @brief Custom move assignment operator.
	//! Required only if the type is move assignable and not trivially move assignable.
	operations::MoveAssignmentOperator fnMoveAssignmentOperator;
	// Category-specific union.
	// The following fields depend on the type's category and are mutually exclusive.
	union
	{
		struct
		{
			//! @brief The underlying type for enums, the pointee type for pointers.
			//! @todo We could move this to the exclusive section and provide separate names.
			CvrType pointeeType;
		} pointerSpecific;

		struct
		{
			//! @brief The underlying type for enums, the pointee type for pointers.
			//! @todo We could move this to the exclusive section and provide separate names.
			Type underlyingType;
			//! @brief Enum types can optionally provide this function to provide enumerators properties.
			operations::GetEnumeratorsProperties fnGetEnumeratorsProperties;
		} enumSpecific;

		struct
		{
			//! @brief Base types for this type.
			std::vector<BaseClassInfo> baseClasses;
			//! @brief Class member variables info.
			std::vector<InfoPointer<VariableInfo>> variables;
			//! @brief Class member functions info.
			std::vector<InfoPointer<FunctionInfo>> functions;
		} classSpecific;

		struct
		{
			//! @brief The function's return type.
			CvrType returnType;
			//! @brief The function's arguments types.
			std::vector<CvrType> argumentsTypes;
		} functionSpecific;
	};
};

using TypeInfoPointer = InfoPointer<TypeInfo>;
}
