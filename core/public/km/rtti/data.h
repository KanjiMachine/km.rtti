//!
//! \file   km/rtti/data.h
//! \author KanjiMachine
//! \brief  Custom data definitions and utility functions to query attached data from identifiers.
//!

#pragma once

// km.common
#include <km/class_utils.h>
#include <km/traits.h>
#include <km/uuid.h>

namespace km::rtti
{

//! \brief Base class for data definitions.
struct data_definition {};

namespace traits
{

using namespace km::traits;

namespace detail_traits
{

//! \brief Helper trait class that determines if a data definition's UUID is a random UUID (version 4, variant 1).
//! \details The type must have a public static member 'data_uuid' of type 'km::uuid const(expr)'.
//! \note This trait exists to workaround a bug in the MSVC compiler where invoking constexpr functions on a type-dependent constexpr object makes the enclosing SFINAE expression fail.
//! \tparam T The data definition type.
template<typename T>
struct data_definition_uuid_is_random : std::bool_constant<T::data_uuid.is_random()> {};

}

//! \brief Type trait that determines if a type is a valid data definition.
//! \details A valid data definition type satisifes the following requirements:
//! - It has km::rtti::data_definition as (public) base class.
//! - It has a static member 'data_uuid' of type 'km::uuid const(expr)' equal to a random UUID (version 4, variant 1).
//! - It has a public member type 'data_type' that defines the object type representing the data.
//! Data definition types can be used with the following functions:
//! - 'km::rtti::query_data()'.
//! - The template version of 'add_data()' in all the info extender classes.
//! \tparam T The type to check.
template<typename T, typename = void>
struct is_data_definition : std::false_type {};

template<typename T>
struct is_data_definition<
	T,
	std::enable_if_t<
		std::conjunction_v<
			std::is_base_of<data_definition, T>,
			std::is_same<decltype(T::data_uuid), uuid const>,
			detail_traits::data_definition_uuid_is_random<T>,
			traits::is_unqualified<typename T::data_type>
		>
	>
> : std::true_type {};

template<typename T>
constexpr bool is_data_definition_v = is_data_definition<T>::value;

}

//! \brief Query attached data from an identifier using a data definition.
//! \tparam DataDefinition The data definition to use.
//! \param t_identifier The identifier to query.
//! \return A valid const pointer to an object of type 'DataDefinition::data_type' on success; nullptr otherwise.
template<typename DataDefinition, typename Identifier, std::enable_if_t<traits::is_data_definition_v<DataDefinition>>* = nullptr>
typename DataDefinition::data_type const* query_data(Identifier t_identifier);

}

#include "data.inl"
