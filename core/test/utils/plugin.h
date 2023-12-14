//!
//! @file   utils/plugin.h
//! @author KanjiMachine
//! @brief  Utility functions for unit tests that are specific to plugin management.
//!

#pragma once

// km.common
#include <km/string_view.h>

namespace km::test {}

namespace km::rtti::test
{

using namespace km::test;

//! @brief RAII class that manages the lifetime of an external plugin linked at run-time.
class external_plugin_scope
{
public:
	//! @brief Load an external plugin.
	//! @param t_plugin_name The plugin's name; it must be relative to the unit tests module's directory.
	external_plugin_scope(const_string_view t_plugin_name);

	//! @brief Unload the external plugin.
	~external_plugin_scope();

	//! @brief Check if the plugin was loaded successfully.
	//! @return true if it was loaded; false otherwise.
	bool is_loaded() const noexcept { return m_handle != nullptr; }

private:
	void* m_handle;
};

}
