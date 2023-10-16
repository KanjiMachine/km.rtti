//!
//! @file   _cpp/types.cc
//! @author KanjiMachine
//! @brief  RTTI implementation details - C++ types.
//!

#include "_cpp/types.h"

// C++
#include <cstring>
#include <memory>
#include <unordered_map>

// km.common
#include <km/format_string.h>
#include <km/string_view_utils.h>

#include "assert_helper.h"
#include "info/type_info.h"
#include "system.h"

namespace km::rtti
{

namespace detail_cpp_type
{

using init_function = void(*)(info::type_info&);

struct info_map_element
{
	std::unique_ptr<info::type_info> info;
	std::vector<init_function> init_functions;
};

static auto& get_info_map()
{
	static std::unordered_map<type_id, info_map_element> info_map;
	return info_map;
}

//! @brief Custom type info implementation for C++ enumeration types.
class enumeration_type_info final : public info::type_info
{
public:
	enumeration_type_info() :
		type_info{ info::type_category::enumeration_type },
		m_enumerators_values{},
		m_enumerators_names{}
	{
		set_enumerator_properties_function(&enumeration_type_info::enumerator_properties);
	}

	//! @brief Add an enumerator to this type.
	//! @param t_value Pointer to a value of this enumeration type (the enumerator's value).
	//! @param t_name The enumerator's name.
	void add_enumerator(void const* t_value, const_string_view t_name)
	{
		std::size_t const enum_size = get_size_checked();
		KM_RTTI_ASSERT(t_value, "km::rtti::detail_cpp_type::enumeration_type_info::add_enumerator(): Invalid enumerator value.");

		m_enumerators_names.push_back(to_std_string(t_name));

		std::size_t const new_value_offset = m_enumerators_values.size();
		m_enumerators_values.resize(m_enumerators_values.size() + enum_size);
		std::memcpy(m_enumerators_values.data() + new_value_offset, t_value, enum_size);
	}

private:
	//! @brief Enumerator properties function.
	//! @param t_info The enumeration type info (of type enumeration_type_info).
	//! @param t_out Output parameter.
	//! @param t_property The requested property.
	//! @param t_index The index parameter, if required by the property.
	//! @return true on success; false otherwise.
	static bool enumerator_properties(info::type_info const& t_info, void* t_out, operations::enum_property t_property, std::size_t t_index)
	{
		auto const& info = static_cast<enumeration_type_info const&>(t_info);
		switch (t_property)
		{
		case operations::enum_property::count:
			*static_cast<std::size_t*>(t_out) = info.get_enumerators_count();
			return true;

		case operations::enum_property::value:
			return info.get_enumerator_value(t_index, t_out);

		case operations::enum_property::name:
			return info.get_enumerator_name(t_index, *static_cast<const_string_view*>(t_out));

		default:
			KM_RTTI_ASSERT(
				false,
				"km::rtti::detail_cpp_type::enumeration_type_info::enumerator_properties(): Unexpected enum property requested (%d).",
				int(t_property)
			);
		}
	}

	//! @brief Wrapper around get_size() that asserts that the size is valid.
	//! @return get_size().
	std::size_t get_size_checked() const
	{
		std::size_t const enum_size = get_size();
		KM_RTTI_ASSERT(
			enum_size > 0,
			"km::rtti::detail_cpp_type::enumeration_type_info::get_size_checked(): Enum type '" KM_FMT_STRING_VIEW "' has an invalid size.",
			KM_FMTARG_STRING_VIEW((const_string_view{ get_name().data(), get_name().size() }))
		);
		return enum_size;
	}


	//! @brief Get the number of enumerators.
	//! @return The number of enumerators.
	std::size_t get_enumerators_count() const
	{
		return m_enumerators_names.size();
	}

	//! @brief Get an enumerator's value.
	//! @param t_index The enumerator's index.
	//! @param t_out Where to copy the enumerator's value.
	//! @return true on success; false otherwise.
	bool get_enumerator_value(std::size_t t_index, void* t_out) const
	{
		if (t_index < get_enumerators_count())
		{
			std::size_t const enum_size = get_size_checked();
			std::memcpy(t_out, m_enumerators_values.data() + (t_index * enum_size), enum_size);
			return true;
		}

		return false;
	}

	//! @brief Get an enumerator's name.
	//! @param t_index The enumerator's index.
	//! @param t_out Where to copy the enumerator's name.
	//! @return true on success; false otherwise.
	bool get_enumerator_name(std::size_t t_index, const_string_view& t_out) const
	{
		if (t_index < get_enumerators_count())
		{
			t_out = to_string_view(m_enumerators_names[t_index]);
			return true;
		}

		return false;
	}

private:
	std::vector<std::byte> m_enumerators_values;
	std::vector<std::string> m_enumerators_names;
};

}

void _cpp_type::add_enumerator(info::type_info& t_info, void const* t_value, const_string_view t_name)
{
	static_cast<detail_cpp_type::enumeration_type_info&>(t_info).add_enumerator(t_value, t_name);
}

void _cpp_type::basic_node::init()
{
	if ((m_info == nullptr) && is_system_ready())
	{
		auto& info_map = detail_cpp_type::get_info_map();
		detail_cpp_type::info_map_element& element = info_map[m_id];

		bool should_init = false;
		if (element.info == nullptr)
		{
			// Create and (later) initialize the info.
			should_init = true;
			if (m_category != info::type_category::enumeration_type)
			{
				element.info = std::make_unique<info::type_info>(m_category);
			}
			else
			{
				element.info = std::make_unique<detail_cpp_type::enumeration_type_info>();
			}
		}
		m_info = element.info.get();
		element.init_functions.emplace_back(m_init_function);

		if (should_init)
		{
			m_init_function(*element.info);
		}
	}
}

void _cpp_type::basic_node::fini()
{
	if (m_info && is_system_ready())
	{
		m_info = nullptr;

		auto& info_map = detail_cpp_type::get_info_map();
		auto const it = detail_cpp_type::get_info_map().find(m_id);
		if (it != info_map.cend())
		{
			detail_cpp_type::info_map_element& element = it->second;
			// The first init function is the one that has been used to initialize the info object.
			KM_RTTI_ASSERT(!element.init_functions.empty(), "km::rtti::_cpp_type::basic_node: The init functions vector is unexpectedly empty.");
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
				element.init_functions[0](*element.info);
			}
		}
	}
}

}
