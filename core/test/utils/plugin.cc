//!
//! @file   utils/plugin.cc
//! @author KanjiMachine
//! @brief  Utility functions for unit tests that are specific to plugin management.
//!

#if KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_POSIX_DLFCN
// This macro must be defined before any other include, in order to have 'Dl_info' and 'dladdr()' available for POSIX platforms.
#define _GNU_SOURCE
#endif

#include "utils/plugin.h"

// C++
#include <filesystem>
#include <string>

#if KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_WINAPI
// Windows
#include <Windows.h>
#elif KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_POSIX_DLFCN
// POSIX
#include <dlfcn.h>
#endif

// km.common
#include <km/string_view_utils.h>

namespace km::rtti::test
{

static std::filesystem::path _get_module_dir()
{
#if KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_WINAPI

	static char const module_symbol{};
	::HMODULE this_module_handle;
	if (::GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS, &module_symbol, &this_module_handle) != FALSE)
	{
		::SetLastError(ERROR_SUCCESS);
		char module_path_buffer[MAX_PATH];
		::DWORD const module_path_length = ::GetModuleFileNameA(this_module_handle, module_path_buffer, sizeof(module_path_buffer));
		if ((module_path_length > 0) && (::GetLastError() == ERROR_SUCCESS))
		{
			std::filesystem::path const module_path{ module_path_buffer, module_path_buffer + module_path_length };
			return module_path.parent_path();
		}
	}
	return {};

#elif KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_POSIX_DLFCN

	static char const module_symbol{};
	::Dl_info module_info{};
	::dladdr(&module_symbol, &module_info);
	if (module_info.dli_fname != nullptr)
	{
		std::filesystem::path const module_path = module_info.dli_fname;
		return module_path.parent_path();
	}
	return {};

#else

	return {};

#endif
}

static void* _load_plugin(char const* t_path)
{
#if KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_WINAPI

	::UINT const old_error_mode = ::GetErrorMode();
	::SetErrorMode(old_error_mode | SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
	HMODULE const handle = ::LoadLibraryA(t_path);
	::SetErrorMode(old_error_mode);
	return static_cast<void*>(handle);

#elif KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_POSIX_DLFCN

	void* const handle = ::dlopen(t_path, RTLD_LAZY);
	// Clear errors.
	::dlerror();
	return handle;

#else

	return nullptr;

#endif
}

static void _unload_plugin(void* t_handle)
{
#if KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_WINAPI

	::UINT const old_error_mode = ::GetErrorMode();
	::SetErrorMode(old_error_mode | SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
	::FreeLibrary(static_cast<HMODULE>(t_handle));
	::SetErrorMode(old_error_mode);

#elif KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_POSIX_DLFCN

	::dlclose(t_handle);
	// Clear errors.
	::dlerror();

#endif
}

external_plugin_scope::external_plugin_scope(const_string_view t_plugin_name) :
	m_handle{}
{
	std::filesystem::path plugin_path = _get_module_dir();
	plugin_path /= std::filesystem::path{ t_plugin_name.cbegin(), t_plugin_name.cend() };
	std::string const plugin_full_path = std::filesystem::absolute(plugin_path).string();
	m_handle = _load_plugin(plugin_full_path.c_str());
}

external_plugin_scope::~external_plugin_scope()
{
	if (m_handle)
	{
		_unload_plugin(m_handle);
	}
}

}
