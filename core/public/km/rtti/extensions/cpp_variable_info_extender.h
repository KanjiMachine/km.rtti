//!
//! @file   km/rtti/extensions/cpp_variable_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for native non-member C++ variables.
//!

#pragma once

// km.common
#include <km/traits.h>

#include "../data.h"
#include "cpp_data.h"
#include "variable_info_extender.h"

namespace km::rtti::extensions
{

//! @brief Extender for native non-member C++ variables.
template<auto V>
class cpp_variable_info_extender : protected variable_info_extender
{
	static_assert(traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>, "Variable must be a pointer to non-member variable.");

	template<typename DataDefinition, typename ...Arguments>
	static constexpr bool _is_data_definition_constructible_with_arguments_v = std::conjunction_v<
		traits::is_data_definition<DataDefinition>,
		std::disjunction<
		std::is_constructible<typename DataDefinition::data_type, implicit_variable_argument_tag<V>&&, Arguments&&...>,
		std::is_constructible<typename DataDefinition::data_type, Arguments&&...>
		>
	>;

public:
	//! @brief Create a native variable info extender.
	//! @param t_token The token that the extender will use.
	explicit cpp_variable_info_extender(token const& t_token);

	cpp_variable_info_extender(cpp_variable_info_extender const&) = default;
	cpp_variable_info_extender(cpp_variable_info_extender&&) noexcept;

	//! @brief Attach data based on a data definition.
	//! An additional argument of type 'implicit_variable_argument_tag<V>' will be forwarded as first argument if the data type's constructor supports it.
	//! @tparam DataDefinition The data definition to use.
	//! @param t_arguments Parameters to forward to the data object constructor.
	//! @return true on success; false otherwise.
	template<typename DataDefinition, typename ...Arguments, typename = std::enable_if_t<_is_data_definition_constructible_with_arguments_v<DataDefinition, Arguments...>>>
	bool add_data(Arguments&& ...t_arguments);

	using variable_info_extender::is_valid;
	using variable_info_extender::add_custom_data;
	using variable_info_extender::operator bool;

	cpp_variable_info_extender& operator=(cpp_variable_info_extender const&) = default;
	cpp_variable_info_extender& operator=(cpp_variable_info_extender&&) noexcept;
};

}

#include "cpp_variable_info_extender.inl"
