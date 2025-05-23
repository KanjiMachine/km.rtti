//!
//! \file   km/rtti/extensions/cpp_function_info_extender.h
//! \author KanjiMachine
//! \brief  Extender for native non-member C++ functions.
//!

#pragma once

// km.common
#include <km/traits.h>

#include "../data.h"
#include "cpp_data.h"
#include "function_info_extender.h"

namespace km::rtti
{

inline namespace traits
{

template<auto F, typename DataDefinition, typename ...Arguments>
struct is_data_definition_for_function_constructible_with_arguments : std::conjunction<
	is_data_definition<DataDefinition>,
	std::disjunction<
		std::is_constructible<typename DataDefinition::data_type, extensions::implicit_function_argument_tag<F>&&, Arguments&&...>,
		is_aggregate_initializable<typename DataDefinition::data_type, Arguments&&...>,
		std::is_constructible<typename DataDefinition::data_type, Arguments&&...>
	>
> {};

template<auto F, typename DataDefinition, typename ...Arguments>
constexpr bool is_data_definition_for_function_constructible_with_arguments_v = is_data_definition_for_function_constructible_with_arguments<F, DataDefinition, Arguments...>::value;

}

namespace extensions
{

//! \brief Extender for native non-member C++ functions.
template<auto F>
class cpp_function_info_extender : protected function_info_extender
{
	static_assert(is_function_pointer_v<std::remove_reference_t<decltype(F)>>, "km::rtti::extensions::cpp_function_info_extender: F must be a pointer to non-member function.");

public:
	//! \brief Create a native function info extender.
	//! \param t_token The token that the extender will use.
	explicit cpp_function_info_extender(token const& t_token);

	cpp_function_info_extender(cpp_function_info_extender const&) = default;
	cpp_function_info_extender(cpp_function_info_extender&&) noexcept;

	//! \brief Attach data based on a data definition.
	//! \details An additional argument of type 'implicit_function_argument_tag<F>' will be forwarded as first argument if the data type's constructor supports it.
	//! \tparam DataDefinition The data definition to use.
	//! \param t_arguments Parameters to forward to the data object constructor.
	//! \return true on success; false otherwise.
	template<typename DataDefinition, typename ...Arguments, std::enable_if_t<is_data_definition_for_function_constructible_with_arguments_v<F, DataDefinition, Arguments...>>* = nullptr>
	bool add_data(Arguments&& ...t_arguments);

	using function_info_extender::get_next_formal_argument;
	using function_info_extender::is_valid;
	using function_info_extender::add_custom_data;
	using function_info_extender::operator bool;

	cpp_function_info_extender& operator=(cpp_function_info_extender const&) = default;
	cpp_function_info_extender& operator=(cpp_function_info_extender&&) noexcept;
};

}

}

#include "cpp_function_info_extender.inl"
