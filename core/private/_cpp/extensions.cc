//!
//! @file   _cpp/extensions.cc
//! @author KanjiMachine
//! @brief  Extension nodes for C++ RTTI.
//!

#include "_cpp/extensions.h"

#include "assert_helper.h"
#include "system.h"

namespace km::rtti::_cpp
{

extension_node::extension_node(extension_function t_extension_function) :
	basic_node{},
	m_extension_function{ t_extension_function }
{
	KM_RTTI_ASSERT(m_extension_function, "km::rtti::_cpp::extension_node: Invalid extension function.");
	if (is_system_ready())
	{
		// Execute the extension function immediately, because init() won't be called.
		m_extension_function();
	}
}

extension_node::~extension_node()
{
}

void extension_node::init()
{
	m_extension_function();
}

void extension_node::fini()
{
	// Nothing to do.
}

}
