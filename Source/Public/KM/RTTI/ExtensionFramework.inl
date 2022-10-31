//!
//! @file   KM/RTTI/ExtensionFramework.inl
//! @author KanjiMachine
//! @brief  Framework for extending info for types/variables/functions.
//!

#pragma once

#include "ExtensionFramework.h"

#include "System.h"

// KM.Common
#include <KM/MacroUtils.h>

// C++
#include <memory>

#define KM_RTTI_EXTEND_NATIVE_TYPE_(T_COUNTER, T_TYPE, T_EXTENDER_ARG_NAME) \
  static void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeTypeInfoExtender<T_TYPE>); \
  static km::rtti::extenders::detail::TypeExtenderNode<T_TYPE> KM_JOIN(s_extender, T_COUNTER)([]{ KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeTypeInfoExtender<T_TYPE>()); }); \
  void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeTypeInfoExtender<T_TYPE> T_EXTENDER_ARG_NAME)

#define KM_RTTI_EXTEND_NATIVE_VARIABLE_(T_COUNTER, T_VARIABLE, T_EXTENDER_ARG_NAME) \
  static void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeVariableInfoExtender<std::addressof(T_VARIABLE)>); \
  static km::rtti::extenders::detail::VariableExtenderNode<std::addressof(T_VARIABLE)> KM_JOIN(s_extender, T_COUNTER)([]{ KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeVariableInfoExtender<std::addressof(T_VARIABLE)>()); }); \
  void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeVariableInfoExtender<std::addressof(T_VARIABLE)> T_EXTENDER_ARG_NAME)

#define KM_RTTI_EXTEND_NATIVE_FUNCTION_(T_COUNTER, T_FUNCTION, T_EXTENDER_ARG_NAME) \
  static void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeFunctionInfoExtender<std::addressof(T_FUNCTION)>); \
  static km::rtti::extenders::detail::FunctionExtenderNode<std::addressof(T_FUNCTION)> KM_JOIN(s_extender, T_COUNTER)([]{ KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeFunctionInfoExtender<std::addressof(T_FUNCTION)>()); }); \
  void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeFunctionInfoExtender<std::addressof(T_FUNCTION)> T_EXTENDER_ARG_NAME)
