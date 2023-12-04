//!
//! @file   km/rtti/extension_framework.inl
//! @author KanjiMachine
//! @brief  Info extension framework for C++ types/variables/functions.
//!

#pragma once

#include "extension_framework.h"

#include "_cpp/extensions.h"

#define KM_RTTI_EXTEND_CPP_TYPE_(T_COUNTER, T_TYPE, T_EXTENDER_ARG_NAME) \
	static void KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_type_info_extender<T_TYPE>); \
	static km::rtti::_cpp::extension_node KM_JOIN(km_rtti_cpp_extension_node_, T_COUNTER){ \
		[] \
		{ \
			KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_type_info_extender<T_TYPE>{ km::rtti::this_module::get_token() }); \
		} \
	}; \
	void KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_type_info_extender<T_TYPE> T_EXTENDER_ARG_NAME)

#define KM_RTTI_EXTEND_CPP_VARIABLE_(T_COUNTER, T_VARIABLE, T_EXTENDER_ARG_NAME) \
	static void KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_variable_info_extender<std::addressof(T_VARIABLE)>); \
	static km::rtti::_cpp::extension_node KM_JOIN(km_rtti_cpp_extension_node_, T_COUNTER){ \
		[] \
		{ \
			KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_variable_info_extender<std::addressof(T_VARIABLE)>{ km::rtti::this_module::get_token() }); \
		} \
	}; \
	void KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_variable_info_extender<std::addressof(T_VARIABLE)> T_EXTENDER_ARG_NAME)

#define KM_RTTI_EXTEND_CPP_FUNCTION_(T_COUNTER, T_FUNCTION, T_EXTENDER_ARG_NAME) \
	static void KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_function_info_extender<std::addressof(T_FUNCTION)>); \
	static km::rtti::_cpp::extension_node KM_JOIN(km_rtti_cpp_extension_node_, T_COUNTER){ \
		[] \
		{ \
			KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_function_info_extender<std::addressof(T_FUNCTION)>{ km::rtti::this_module::get_token() }); \
		} \
	}; \
	void KM_JOIN(km_rtti_cpp_extension_function_, T_COUNTER)(km::rtti::extensions::cpp_function_info_extender<std::addressof(T_FUNCTION)> T_EXTENDER_ARG_NAME)

namespace km::rtti::this_module
{

KM_MODULE_LOCAL inline extensions::token const& get_token() noexcept
{
	static extensions::token module_token;
	return module_token;
}

}
