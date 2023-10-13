//!
//! @file   system.cc
//! @author KanjiMachine
//! @brief  RTTI system and global registry API.
//!

#include "system.h"

// C++
#include <vector>
#include <iostream>

#include "assert_helper.h"
#include "system_private.h"

namespace km::rtti
{

namespace detail_rtti
{

//! @brief Struct that holds a pair of startup/shutdown functions.
struct startup_shutdown_functions
{
	system_function startup_function;
	system_function shutdown_function;
};

//! @brief Get the vector that stores all the injected startup and shutdown functions.
//! @return The vector of startup/shutdown functions.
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

_impl::basic_node* _impl::basic_node::m_nodes_list = nullptr;

_impl::basic_node::basic_node() :
	m_info{},
	m_next{ m_nodes_list },
	m_previous{}
{
	// Add this entry to the static list.
	m_nodes_list = this;
	if (m_next)
	{
		m_next->m_previous = this;
	}
}

_impl::basic_node::~basic_node()
{
	// Destroy the info object if still there.
	delete_info();
	
	// Remove this entry from the static list.
	if (m_previous == nullptr)
	{
		// This was the first object in the list.
		m_nodes_list = m_next;
	}
	else
	{
		m_previous->m_next = m_next;
	}

	if (m_next)
	{
		m_next->m_previous = m_previous;
	}
}

info::basic_info* _impl::basic_node::get_or_create_info()
{
	// Don't initialize the info object if the RTTI system is not available.
	if ((m_info == nullptr) && system)
	{
		// Create and initialize the info object.
		create_info(m_info);
	}

	return m_info.get();
}

void _impl::basic_node::delete_info()
{
	m_info.reset();
}

}

struct system::state
{
	registry global_registry;
};

system::system() :
	m_state{ new state }
{
	// Only one system object can be used at a time.
	if (detail_rtti::system == nullptr)
	{
		detail_rtti::system = this;
		detail_rtti::global_registry = &m_state->global_registry;

		// Process the static node list and create the info objects.
		for (detail_rtti::_impl::basic_node* node = detail_rtti::_impl::basic_node::m_nodes_list; node != nullptr; node = node->m_next)
		{
			node->get_or_create_info();
		}

		// Execute the injected startup functions.
		for (auto [startup, shutdown] : detail_rtti::get_startup_shutdown_functions())
		{
			startup();
		}
	}
}

system::~system()
{
	// Don't do anything if this wasn't the actual system object.
	if (detail_rtti::system == this)
	{
		// Clear the global registry first.
		m_state->global_registry.clear();

		// Execute the injected shutdown functions.
		for (auto [startup, shutdown] : detail_rtti::get_startup_shutdown_functions())
		{
			shutdown();
		}

		// Process the static list and destroy the info objects.
		for (detail_rtti::_impl::basic_node* node = detail_rtti::_impl::basic_node::m_nodes_list; node != nullptr; node = node->m_next)
		{
			node->delete_info();
		}

		detail_rtti::global_registry = nullptr;
		detail_rtti::system = nullptr;
	}

	delete m_state;
}

bool is_system_ready()
{
	return (detail_rtti::system != nullptr);
}

namespace global_registry
{

registry const& get()
{
	KM_RTTI_ASSERT(detail_rtti::global_registry != nullptr, "RTTI system not initialized yet!");
	return *detail_rtti::global_registry;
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
