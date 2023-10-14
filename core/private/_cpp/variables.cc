//!
//! @file   _cpp/variables.cc
//! @author KanjiMachine
//! @brief  RTTI implementation details - C++ global variables.
//!

#include "_cpp/variables.h"

// C++
#include <memory>
#include <unordered_map>
#include <unordered_set>

// km.common
#include <km/hashed_string.h>

#include "assert_helper.h"
#include "info/variable_info.h"

namespace km::rtti
{

namespace detail_cpp_var
{

using init_function = void(*)(info::variable_info&);

struct info_map_element
{
	info::variable_info info;
	std::vector<init_function> init_functions;
};

static auto& get_info_map()
{
	static std::unordered_map<_cpp_var::var_id, info_map_element> info_map;
	return info_map;
}

}

void const* _cpp_var::var_id::name_to_handle(const_string_view t_name)
{
	if (t_name.is_empty())
	{
		return nullptr;
	}

	static std::unordered_set<hashed_string> names_map;
	auto const [it, inserted] = names_map.emplace(t_name);

	// The address of the hashed string is stable, so we can use it as a handle.
	return std::addressof(*it);
}

const_string_view _cpp_var::var_id::handle_to_name(void const* t_handle)
{
	if (t_handle == nullptr)
	{
		return {};
	}

	// The handle is a pointer to the hashed_string containing the variable's name.
	return *static_cast<hashed_string const*>(t_handle);
}

void _cpp_var::basic_node::init()
{
	if ((m_info == nullptr) && is_system_ready())
	{
		auto& info_map = detail_cpp_var::get_info_map();
		detail_cpp_var::info_map_element& element = info_map[m_id];

		bool const should_init = element.init_functions.empty();
		m_info = &element.info;
		element.init_functions.emplace_back(m_init_function);

		if (should_init)
		{
			m_init_function(element.info);
		}
	}
}

void _cpp_var::basic_node::fini()
{
	if (m_info && is_system_ready())
	{
		m_info = nullptr;

		auto& info_map = detail_cpp_var::get_info_map();
		auto const it = detail_cpp_var::get_info_map().find(m_id);
		if (it != info_map.cend())
		{
			detail_cpp_var::info_map_element& element = it->second;
			// The first init function is the one that has been used to initialize the info object.
			KM_RTTI_ASSERT(!element.init_functions.empty(), "km::rtti::_cpp_var::basic_node: The init functions vector is unexpectedly empty.");
			bool const reinit_info = (element.init_functions[0] == m_init_function);
			auto const new_end = std::remove(
				element.init_functions.begin(),
				element.init_functions.end(),
				m_init_function);
			element.init_functions.erase(new_end, element.init_functions.end());
			if (element.init_functions.empty())
			{
				// This was the last node referencing the type info; we can remove it.
				info_map.erase(it);
			}
			else if (reinit_info)
			{
				// The init function is responsible of setting up basic info properties.
				// These properties contain pointers to functions whose definitions are part of the same binary module as the init function itself.
				// Nodes are static objects, so node shutdown usually happens when the containing module is unloaded, which would make info properties pointers "dangling".
				// To solve this situation we need to "fix" the dangling pointers; we re-initialize the info's basic properties by running the first init function available in the vector after the current one has been removed.
				element.init_functions[0](element.info);
			}
		}
	}
}

}
