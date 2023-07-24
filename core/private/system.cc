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
	//! Query calls are temporarily disabled inside a safe info handler, since this might cause an accidental re-creation
	//! of an already destroyed info object, which might lead to a crash when the basic_node is destroyed.
	if (is_inside_info_cleanup_handler)
	{
		return nullptr;
	}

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

extender_node::extender_node(callback t_callback) :
	m_callback{ t_callback },
	m_next{},
	m_previous{}
{
}

extender_node::~extender_node()
{
}

void extender_node::execute() const
{
	if (m_callback)
	{
		m_callback();
	}
}

void extender_node::add_to_node_list(extender_node*& t_node_list)
{
	// Insert this at the beginning of the node list.
	m_next = t_node_list;
	t_node_list = this;
	if (m_next)
	{
		m_next->m_previous = this;
	}
}

void extender_node::remove_from_node_list(extender_node*& t_node_list)
{
	// Remove this from the node list.
	if (m_previous == nullptr)
	{
		// This was the first object in the list.
		t_node_list = m_next;
	}
	else
	{
		m_previous->m_next = m_next;
	}

	if (m_next)
	{
		m_next->m_previous = m_previous;
	}

	m_previous = nullptr;
	m_next = nullptr;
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
	}
}

system::~system()
{
	// Don't do anything if this wasn't the actual system object.
	if (detail_rtti::system == this)
	{
		// Clear the global registry first.
		m_state->global_registry.clear();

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
