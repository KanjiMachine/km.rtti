//!
//! @file   utils.inl
//! @author KanjiMachine
//! @brief  Utility functions for unit tests.
//!

#pragma once

#include "utils.h"

// C++
#include <string_view>
#include <type_traits>

// km.common
#include <km/uuid.h>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/default_data.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>

namespace km::rtti::test
{

template<typename ...Types>
auto type_list_to_cvr_type_vector(traits::type_list<Types...>)
{
	return std::vector<cvr_type>{ query_cvr_type<Types>()... };
}

template<typename ...Types>
auto type_list_to_cvr_type_array(traits::type_list<Types...>)
{
	return std::array<cvr_type, sizeof...(Types)>{ query_cvr_type<Types>()... };
}

template<typename ...Types>
auto make_cvr_type_array()
{
	return type_list_to_cvr_type_array(traits::type_list<Types...>{});
}

template<typename Container, typename Value>
bool is_in_container(Container const& t_container, Value const& t_value)
{
	return std::find(t_container.cbegin(), t_container.cend(), t_value) != t_container.cend();
}

template<typename T>
bool are_spans_equal(span<T> t_left, span<T> t_right)
{
	if (t_left.get_size() != t_right.get_size())
	{
		return false;
	}

	for (std::size_t i = 0; i < t_left.get_size(); ++i)
	{
		if (t_left[i] != t_right[i])
		{
			return false;
		}
	}

	return true;
}

namespace detail_test
{

template<typename T, std::size_t N, std::size_t ...Indices>
auto _copy_array_to_object_array(T(&t_array)[N], std::index_sequence<Indices...>)
{
	return std::array<object, N>{ object::make_copy(t_array[Indices])...};
}

}

template<typename T, std::size_t N>
auto copy_array_to_object_array(T(&t_array)[N])
{
	return detail_test::_copy_array_to_object_array(t_array, std::make_index_sequence<N>{});
}

template<typename ...Objects>
auto make_object_array_by_copy(Objects&& ...t_objects)
{
	return std::array<object, sizeof...(Objects)>{ object::make_copy(std::forward<Objects>(t_objects))... };
}

template<typename Identifier>
void dump_data(Identifier t_identifier)
{
	std::string_view const label = default_data::label::get(t_identifier);
	std::string_view const description  = default_data::description::get(t_identifier);
	uuid const persistent_id = default_data::persistent_id::get(t_identifier);

	if (!label.empty() || !description.empty() || (persistent_id != uuid::nil()))
	{
		log() << "Additional data:";

		log_indent const data_scope;
		if (!label.empty())
		{
			log() << "Label: '" << label << "'";
		}
		if (!description.empty())
		{
			log() << "Description: " << description;
		}
		if (persistent_id != uuid::nil())
		{
			log() << "Persistent ID: " << persistent_id.to_string();
		}
	}
}

}
