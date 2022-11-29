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

#define KM_RTTI_EXTEND_NATIVE_TYPE_(T_COUNTER, T_TYPE, T_EXTENDER_ARG_NAME) \
  static void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeTypeInfoExtender<T_TYPE>&); \
  static km::rtti::detail_rtti::TypeExtenderNode<T_TYPE> KM_JOIN(s_extender, T_COUNTER)( \
    [] \
    { \
      static km::rtti::extenders::NativeTypeInfoExtender<T_TYPE> s_extender; \
      s_extender.Refresh(); \
      KM_JOIN(extenderFunction, T_COUNTER)(s_extender); \
    }); \
  void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeTypeInfoExtender<T_TYPE>& T_EXTENDER_ARG_NAME)

#define KM_RTTI_EXTEND_NATIVE_VARIABLE_(T_COUNTER, T_VARIABLE, T_EXTENDER_ARG_NAME) \
  static void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeVariableInfoExtender<std::addressof(T_VARIABLE)>&); \
  static km::rtti::detail_rtti::VariableExtenderNode<std::addressof(T_VARIABLE)> KM_JOIN(s_extender, T_COUNTER)( \
    [] \
    { \
      static km::rtti::extenders::NativeVariableInfoExtender<std::addressof(T_VARIABLE)> s_extender; \
      s_extender.Refresh(); \
      KM_JOIN(extenderFunction, T_COUNTER)(s_extender); \
    }); \
  void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeVariableInfoExtender<std::addressof(T_VARIABLE)>& T_EXTENDER_ARG_NAME)

#define KM_RTTI_EXTEND_NATIVE_FUNCTION_(T_COUNTER, T_FUNCTION, T_EXTENDER_ARG_NAME) \
  static void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeFunctionInfoExtender<std::addressof(T_FUNCTION)>&); \
  static km::rtti::detail_rtti::FunctionExtenderNode<std::addressof(T_FUNCTION)> KM_JOIN(s_extender, T_COUNTER)( \
    [] \
    { \
      static km::rtti::extenders::NativeFunctionInfoExtender<std::addressof(T_FUNCTION)> s_extender; \
      s_extender.Refresh(); \
      KM_JOIN(extenderFunction, T_COUNTER)(s_extender); \
    }); \
  void KM_JOIN(extenderFunction, T_COUNTER)(km::rtti::extenders::NativeFunctionInfoExtender<std::addressof(T_FUNCTION)>& T_EXTENDER_ARG_NAME)
