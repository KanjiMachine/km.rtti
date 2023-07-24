//!
//! @file   km/rtti/default_data.inl
//! @author KanjiMachine
//! @brief  Collection of predefined and commonly used custom data definitions.
//!

#pragma once

#include "default_data.h"

#include "formal_argument.h"
#include "function.h"
#include "object.h"
#include "system.h"
#include "type.h"
#include "variable.h"
#include "info/data.h"

namespace km::rtti::default_data
{

namespace detail_data_template
{

template<typename Data, typename Identifier, typename = void>
struct has_data_handler : std::false_type {};

template<typename Data, typename Identifier>
struct has_data_handler<
	Data,
	Identifier,
	std::enable_if_t<
		std::is_same_v<
			bool,
			decltype(Data::handler(std::declval<Identifier>(), std::declval<typename Data::data_type const&>(), std::declval<bool>()))
		>
	>
> : std::true_type {};

template<typename Data, typename Identifier>
constexpr bool has_data_handler_v = has_data_handler<Data, Identifier>::value;

template<typename Data, typename Identifier>
bool _data_handler(Identifier t_identifier, object const& t_data, bool t_added)
{
	using data_type = typename Data::data_type;

	// Data::handler() might be executed in the context of an info cleanup handler, so we can't use query_type<>() and, by extension, object::cast<>().
	// We must make the assumption that the data has the correct type.
	auto* const data = static_cast<data_type const*>(t_data.cast_const(t_data.get_type()));
	if (data)
	{
		return Data::handler(t_identifier, *data, t_added);
	}

	return true;
}

template<typename Data, typename Identifier>
constexpr info::data_handler_callback_t<Identifier> get_data_handler()
{
	if constexpr (has_data_handler_v<Data, Identifier>)
	{
		return &_data_handler<Data, Identifier>;
	}
	else
	{
		return nullptr;
	}
}

}

template<typename Data>
info::data_handler const data_template<Data>::handler{
	detail_data_template::get_data_handler<Data, type>(),
	detail_data_template::get_data_handler<Data, variable>(),
	detail_data_template::get_data_handler<Data, function>(),
	detail_data_template::get_data_handler<Data, formal_argument>()
};

template<typename Data>
template<typename Identifier>
auto data_template<Data>::get(Identifier t_identifier)
{
	using view_type = typename Data::view_type;
	using data_type = typename Data::data_type;

	auto* const data = t_identifier.get_data(Data::data_uuid).template cast<data_type const>();
	if (data)
	{
		return view_type{ *data };
	}

	return view_type{};
}

}
