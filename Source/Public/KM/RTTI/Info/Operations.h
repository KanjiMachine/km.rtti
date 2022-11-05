//!
//! @file   KM/RTTI/Info/Operations.h
//! @author KanjiMachine
//! @brief  Signature of the operations available for types.
//!

#pragma once

// KM.Common
#include <KM/Span.h>

// C++
#include <cstddef>

namespace km::rtti
{
class Type;
}

namespace km::rtti::info
{
struct FunctionInfo;
struct TypeInfo;
struct VariableInfo;
}

//! @brief Namespace containing the signature of the operations available for types.
namespace km::rtti::operations
{
using Allocator              = void*(*)(info::TypeInfo const&, std::size_t t_size, std::size_t t_alignment);
using Deallocator            = void(*)(info::TypeInfo const&, void*, std::size_t t_alignment);
using DefaultConstructor     = void(*)(info::TypeInfo const&, void*, bool t_valueInitialize);
using CopyConstructor        = void(*)(info::TypeInfo const&, void*, void const*);
using MoveConstructor        = void(*)(info::TypeInfo const&, void*, void*);
using Destructor             = void(*)(info::TypeInfo const&, void*);
using CopyAssignmentOperator = void(*)(info::TypeInfo const&, void*, void const*);
using MoveAssignmentOperator = void(*)(info::TypeInfo const&, void*, void*);

//! @brief Enum describing which enumerator property to retrieve in a GetEnumeratorProperties function.
//! It also determines the return parameter's actual type.
enum class EEnumProperty
{
  Count, //!< Retrieve the enumerators count. The parameter t_index must be ignored. The return parameter is size_t.
  Value, //!< Retrieve the value of the enumerator at t_index. The return parameter is T (the enum type).
  Name   //!< Retrieve the name of the enumerator at t_index. The return parameter is std::string_view.
};

//! @brief Signature of a function that gives access to enumerators-specific properties for an enum type.
//! @param t_pOut The return parameter; it's a (always valid) pointer to an existing object whose type depends on t_property.
//! @param t_property Which property to get. It affects the return parameter's actual type and whether t_index is meaningful or not.
//! @param t_index The index of the enumerator to access. Whether this parameter is relevant or not depends on t_property.
//! @return True if the function was able to set the return parameter successfully, false otherwise.
//! @see EEnumProperty.
using GetEnumeratorsProperties = bool(*)(info::TypeInfo const&, void* t_pOut, EEnumProperty t_property, std::size_t t_index);

//! @brief Signature of a function that performs pointer dereferencing akin to the built-in operator*.
//! A pointer to the actual pointer value is passed either as t_pPointer or t_pVolatilePointer, depending on whether the pointer itself is volatile or not.
//! @param t_pPointer Pointer to the pointer object; if it's nullptr, then t_pVolatilePointer MUST be used.
//! @param t_pPointer Pointer to the volatile pointer object; it MUST be used ONLY if t_pPointer is nullptr.
//! @return A pointer to the dereferenced object on success; nullptr otherwise.
using DereferenceOperator = void const volatile*(*)(info::TypeInfo const&, void const* t_pPointer, void const volatile* t_pVolatilePointer);

//! @brief Signature of a function that performs upcasting or downcasting.
//! @param t_baseType The base's type.
//! @param t_castToBase The cast direction (true: upcast / derived to base; false: downcast / base to derived).
//! @param t_pObject The pointer to cast. If t_castToBase is true then it's a pointer to derived, otherwise a pointer to base.
//! @return The result of the cast operation.
using TypeCast = void const volatile*(*)(info::TypeInfo const&, Type t_baseType, bool t_castToBase, void const volatile* t_pObject);

//! @brief Signature of a function that access a variable.
//! @param t_pObject A pointer to the object that owns the variable (only for non-static member variables).
//! @return A pointer to the member variable.
using VariableAccess = void const volatile*(*)(info::VariableInfo const&, void const volatile* t_pObject);

//! @brief Signature of a proxy that executes a function with the given arguments.
//! @param t_pReturnValue Pointer to uninitialized storage where the return value of the function will be stored (only if the function returns by value).
//!                       The function must initialize the storage by constructing in place an object of the same type as the function's return type (e.g. via placement new).
//! @param t_pThis Pointer to the object on which the non-static member function is invoked; for global and static member function, this is nullptr.
//! @param t_arguments The function's actual arguments.
//! @return A pointer to the referenced object returned by the function (only if the function returns by reference)/a pointer to the return value (only if the function returns by value) on success; nullptr otherwise.
using FunctionInvoke = void const volatile*(*)(info::FunctionInfo const&, void* t_pReturnValue, void* t_pThis, Span<void* const> t_arguments);
}
