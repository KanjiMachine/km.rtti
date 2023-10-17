//!
//! @file   utils.h
//! @author KanjiMachine
//! @brief  Utility functions for unit tests.
//!

#pragma once

// C++
#include <array>
#include <vector>

// km.common
#include <km/span.h>
#include <km/traits.h>

// km.rtti
#include <km/rtti/assert.h>

namespace km::test {}

namespace km::rtti
{
class cvr_type;
class function;
class object;
class registry;
class type;
class variable;
}

namespace km::rtti::test
{

using namespace km::test;

//! @brief RAII class that installs a custom assert handler.
//! The assert handler will throw an exception, which will cause the current test to fail.
//! The old handler is restored on destruction.
class scoped_assert_handler
{
public:
	scoped_assert_handler();
	~scoped_assert_handler();

private:
	assert_handler m_previous_handler;
};

//! @brief Check if the current exception has been thrown by the assert handler (that is, an assert has been triggered).
//! Call this function inside the catch clause.
//! @return true if the exception comes from the assert handler, false otherwise.
bool is_assert_exception();

template<typename ...Types>
auto type_list_to_cvr_type_vector(traits::type_list<Types...>);

template<typename ...Types>
auto type_list_to_cvr_type_array(traits::type_list<Types...>);

template<typename ...Types>
auto make_cvr_type_array();

template<typename Container, typename Value>
bool is_in_container(Container const& t_container, Value const& t_value);

template<typename T>
bool are_spans_equal(span<T> t_left, span<T> t_right);

template<typename T, std::size_t N>
auto copy_array_to_object_array(T(&t_array)[N]);

template<typename ...Objects>
auto make_object_array_by_copy(Objects&& ...t_objects);

void dump_registry(registry const& t_registry);

void dump_type(type t_type);

void dump_variable(variable t_variable);

void dump_function(function t_function);

template<typename Identifier>
void dump_data(Identifier t_identifier);

}

#include "utils.inl"
