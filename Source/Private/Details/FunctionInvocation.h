//!
//! @file   Details/FunctionInvocation.h
//! @author KanjiMachine
//! @brief  Function invocation wrappers.
//!

#pragma once

#include "Type.h"

// KM.Common
#include <KM/Span.h>

// C++
#include <memory>

namespace km::rtti
{
class Object;
}

namespace km::rtti::info
{
struct TypeInfo;
struct FunctionInfo;
}

namespace km::rtti::detail_rtti
{
namespace
{
// The function Invoke() accepts a "Return Value Storage" argument (template parameter TReturnValueStorage).
// This type determines how the function's return value is stored.
// Any class that implements the Return Value Storage "concept" must provide the following member functions:
// - void* GetPointer() const;
//     Return a pointer to the memory block that will be initialized with the function's return value.
//     This method will be called after InitAsValue() has been called successfully.
// - bool InitAsReference(void* t_pValue);
//     Initialize the return value as a "reference", using the given pointer.
// - bool InitAsValue();
//     Initialize the return value as a "value"; the class is responsible to allocate appropriate storage.
// - void FinalizeValue();
//     Called after the function has been invoked successfully; it tells the return value class that the value has been initialized.

//! @brief Implementation of the "Return Value Storage" concept that uses an Object.
class ObjectReturnValue
{
public:
  ObjectReturnValue(Object& t_object, CvrType t_type);
  ~ObjectReturnValue();

  void* GetPointer() const;
  bool  InitAsReference(void* t_pValue);
  bool  InitAsValue();
  void  FinalizeValue();

private:
  //! @brief The object that will receive the function's return value.
  Object& m_object;
  //! @brief The type that the object will have once initialized.
  CvrType m_type;
  //! @brief If true, then the object will be destroyed when the destructor of this class is called.
  //! This happens in case of failed function invocation.
  bool m_destroyOnDestructor;
};

//! @brief Implementation of the "Return Value Storage" concept that uses an allocated memory block.
class AllocatingReturnValue
{
public:
  AllocatingReturnValue(info::TypeInfo const& t_typeInfo);
  ~AllocatingReturnValue();

  void* GetPointer() const;
  bool  InitAsReference(void* t_pValue);
  bool  InitAsValue();
  void  FinalizeValue();

private:
  //! @brief Pointer to the allocated memory block or to the referenced object.
  void* m_pValue;
  //! @brief Type of the return value.
  //! The type info is used to allocated an appropriate memory block that will store the return value.
  info::TypeInfo const& m_typeInfo;
  //! @brief If true, then the memory block previously allocated needs to be deallocated when the destructor of this class is called.
  //! This happens in case of failed function invocation.
  bool m_deallocateOnDestructor;
};
}

//! @brief Invoke a function.
//! @param t_functionInfo The function to invoke.
//! @param t_returnValue Object that will store the return value of the function; different types store the return value differently.
//! @param t_pThis The 'this' object.
//! @param t_arguments Span of arguments to pass to the function.
//! @return true if the function was invoked successfully; false otherwise.
template<typename TReturnValueStorage>
static bool Invoke(info::FunctionInfo const& t_functionInfo, TReturnValueStorage& t_returnValue, void* t_pThis, Span<Object const> t_arguments);
}

#include "FunctionInvocation.inl"
