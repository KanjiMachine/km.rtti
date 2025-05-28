//!
//! \file   system.cc
//! \author KanjiMachine
//! \brief  RTTI system and global registry API.
//!

#include "system.h"

// C++
#include <vector>
#include <iostream>

#include "assert.h"
#include "system_private.h"

namespace km::rtti
{

namespace detail_rtti
{

//! \brief Struct that holds a pair of startup/shutdown functions.
struct startup_shutdown_functions
{
	system_function startup_function;
	system_function shutdown_function;
};

//! \brief Get the vector that stores all the injected startup and shutdown functions.
//! \return The vector of startup/shutdown functions.
auto& get_startup_shutdown_functions()
{
	static std::vector<startup_shutdown_functions> functions;
	return functions;
}

void inject_into_system_startup_shutdown(system_function t_startup_function, system_function t_shutdown_function)
{
	KM_RTTI_ASSERT(t_startup_function && t_shutdown_function, "inject_into_system_startup_shutdown: Both functions must be valid.");
	get_startup_shutdown_functions().push_back({ t_startup_function, t_shutdown_function });
}

}

//! \brief RTTI system internal state.
struct system::_state
{
	//! \brief The global RTTI registry.
	registry global_registry;
};

system::system() :
	m_state{}
{
	// Only one system object can be used at a time.
	if (detail_rtti::system_instance == nullptr)
	{
		m_state = std::make_unique<_state>();
		detail_rtti::system_instance = m_state.get();
		detail_rtti::global_registry_instance = &m_state->global_registry;
		// Execute the injected startup functions.
		for (auto [startup, shutdown] : detail_rtti::get_startup_shutdown_functions())
		{
			startup();
		}
	}
}

system::system(system&&) noexcept = default;

system::~system()
{
	// Don't do anything if this is not the "real" RTTI system object.
	if (detail_rtti::system_instance == m_state.get())
	{
		// Clear the global registry first.
		m_state->global_registry.clear();
		// Execute the injected shutdown functions.
		for (auto [startup, shutdown] : detail_rtti::get_startup_shutdown_functions())
		{
			shutdown();
		}
		detail_rtti::global_registry_instance = nullptr;
		detail_rtti::system_instance = nullptr;
	}
}

system& system::operator=(system&&) noexcept = default;

bool is_system_ready()
{
	return (detail_rtti::system_instance != nullptr);
}

namespace global_registry
{

registry const& get()
{
	KM_RTTI_ASSERT(
		detail_rtti::global_registry_instance != nullptr, "RTTI system not initialized yet!");
	return *detail_rtti::global_registry_instance;
}

span<type const> get_types()
{
	return get().get_types();
}

span<variable const> get_variables()
{
	return get().get_variables();
}

span<function const> get_functions()
{
	return get().get_functions();
}

}

}
