//!
//! \file   km/rtti/extensions/cpp_variable_info_extender.h
//! \author KanjiMachine
//! \brief  Extender for native non-member C++ variables.
//!

#pragma once

// km.common
#include <km/traits.h>

#include "../data.h"
#include "cpp_data.h"
#include "variable_info_extender.h"

namespace km::rtti
{

inline namespace traits
{

template<auto V, typename DataDefinition, typename ...Arguments>
struct is_data_definition_for_variable_constructible_with_arguments : std::conjunction<
	is_data_definition<DataDefinition>,
	std::disjunction<
		std::is_constructible<typename DataDefinition::data_type, extensions::implicit_variable_argument_tag<V>&&, Arguments&&...>,
		is_aggregate_initializable<typename DataDefinition::data_type, Arguments&&...>,
		std::is_constructible<typename DataDefinition::data_type, Arguments&&...>
	>
> {};

template<auto V, typename DataDefinition, typename ...Arguments>
constexpr bool is_data_definition_for_variable_constructible_with_arguments_v = is_data_definition_for_variable_constructible_with_arguments<V, DataDefinition, Arguments...>::value;

}

namespace extensions
{

//! \brief Extender for native non-member C++ variables.
template<auto V>
class cpp_variable_info_extender : protected variable_info_extender
{
	static_assert(is_object_pointer_v<std::remove_reference_t<decltype(V)>>, "km::rtti::extensions::cpp_function_info_extender: V must be a pointer to non-member variable.");

public:
	//! \brief Create a native variable info extender.
	//! \param t_token The token that the extender will use.
	explicit cpp_variable_info_extender(token const& t_token);

	cpp_variable_info_extender(cpp_variable_info_extender const&) = default;
	cpp_variable_info_extender(cpp_variable_info_extender&&) noexcept;

	//! \brief Attach data based on a data definition.
	//! \details An additional argument of type 'implicit_variable_argument_tag<V>' will be forwarded as first argument if the data type's constructor supports it.
	//! \tparam DataDefinition The data definition to use.
	//! \param t_arguments Parameters to forward to the data object constructor.
	//! \return true on success; false otherwise.
	template<typename DataDefinition, typename ...Arguments, std::enable_if_t<is_data_definition_for_variable_constructible_with_arguments_v<V, DataDefinition, Arguments...>>* = nullptr>
	bool add_data(Arguments&& ...t_arguments);

	using variable_info_extender::is_valid;
	using variable_info_extender::add_custom_data;
	using variable_info_extender::operator bool;

	cpp_variable_info_extender& operator=(cpp_variable_info_extender const&) = default;
	cpp_variable_info_extender& operator=(cpp_variable_info_extender&&) noexcept;
};

}

}

#include "cpp_variable_info_extender.inl"
