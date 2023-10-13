//!
//! @file   _cpp/common.cc
//! @author KanjiMachine
//! @brief  Shared implementation details for C++ RTTI.
//!

#include "_cpp/common.h"

#include "system_private.h"

namespace km::rtti::_cpp
{

//! @brief First node of the static linked list.
static basic_node* first_node = nullptr;

//! @brief Last node of the static linked list.
static basic_node* last_node = nullptr;

basic_node::basic_node() :
	m_next{},
	m_previous{ last_node }
{
	// Insert this node at the end of the static list.
	if (first_node == nullptr)
	{
		first_node = this;

		auto const startup =
			[]
			{
				for (basic_node* node = first_node; node != nullptr; node = node->m_next)
				{
					node->init();
				}
			};

		auto const shutdown =
			[]
			{
				for (basic_node* node = last_node; node != nullptr; node = node->m_previous)
				{
					node->fini();
				}
			};

		detail_rtti::inject_into_system_startup_shutdown(startup, shutdown);
	}
	last_node = this;

	if (m_previous)
	{
		m_previous->m_next = this;
	}
}

basic_node::~basic_node()
{
	// Remove this node from the static list.
	if (m_previous)
	{
		m_previous->m_next = m_next;
	}
	if (m_next)
	{
		m_next->m_previous = m_previous;
	}

	if (this == first_node)
	{
		first_node = m_next;
	}
	if (this == last_node)
	{
		last_node = m_previous;
	}
}

}
