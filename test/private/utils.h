//!
//! @file   utils.h
//! @author KanjiMachine
//! @brief  Utility functions for unit tests.
//!

#pragma once

// C++
#include <array>
#include <memory>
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

//! @brief Non-default-constructible test type.
class non_default_constructible
{
public:
	non_default_constructible() = delete;
	non_default_constructible(non_default_constructible const&) = default;
	non_default_constructible(non_default_constructible&&) = default;
	~non_default_constructible() = default;
	non_default_constructible& operator=(non_default_constructible const&) = default;
	non_default_constructible& operator=(non_default_constructible&&) = default;
};
static_assert(!std::is_default_constructible_v<non_default_constructible>, "km::rtti::test::non_default_constructible must be non-default-constructible.");

//! @brief Non-copy-constructible test type.
class non_copy_constructible
{
public:
	non_copy_constructible() = default;
	non_copy_constructible(non_copy_constructible const&) = delete;
	non_copy_constructible(non_copy_constructible&&) = default;
	~non_copy_constructible() = default;
	non_copy_constructible& operator=(non_copy_constructible const&) = default;
	non_copy_constructible& operator=(non_copy_constructible&&) = default;
};
static_assert(!std::is_copy_constructible_v<non_copy_constructible>, "km::rtti::test::non_copy_constructible must be non-copy-constructible.");

//! @brief Non-move-constructible test type.
class non_move_constructible
{
public:
	non_move_constructible() = default;
	non_move_constructible(non_move_constructible const&) = default;
	non_move_constructible(non_move_constructible&&) = delete;
	~non_move_constructible() = default;
	non_move_constructible& operator=(non_move_constructible const&) = default;
	non_move_constructible& operator=(non_move_constructible&&) = default;
};
static_assert(!std::is_move_constructible_v<non_move_constructible>, "km::rtti::test::non_move_constructible must be non-move-constructible.");

//! @brief Non-destructible test type.
//! The type has a destructor, but since it's private it cannot be destroyed from outside the class, so it will appear as non-destructible.
class non_destructible
{
public:
	class deleter
	{
	public:
		void operator()(non_destructible* t_object) const
		{
			delete t_object;
		}
	};

	non_destructible() = default;
	non_destructible(non_destructible const&) = default;
	non_destructible(non_destructible&&) = default;
	non_destructible& operator=(non_destructible const&) = default;
	non_destructible& operator=(non_destructible&&) = default;

	static auto create()
	{
		return std::unique_ptr<non_destructible, deleter>{ new non_destructible };
	}

private:
	~non_destructible() = default;
};
static_assert(!std::is_destructible_v<non_destructible>, "km::rtti::test::non_destructible must be non-destructible.");

//! @brief Abstract types are not destructible in RTTI.
class abstract
{
public:
	virtual ~abstract() = 0;

	static std::unique_ptr<abstract> create()
	{
		// We need a concrete implementation of the abstract type.
		class concrete : public abstract {};
		return std::make_unique<concrete>();
	}

};
static_assert(std::is_abstract_v<abstract>, "km::rtti::test::abstract must be an abstract class.");
static_assert(std::is_destructible_v<abstract>, "km::rtti::test::abstract must be destructible.");

inline abstract::~abstract()
{
}

class non_copy_assignable
{
public:
	non_copy_assignable() = default;
	non_copy_assignable(non_copy_assignable const&) = default;
	non_copy_assignable(non_copy_assignable&&) = default;
	~non_copy_assignable() = default;
	non_copy_assignable& operator=(non_copy_assignable const&) = delete;
	non_copy_assignable& operator=(non_copy_assignable&&) = default;
};
static_assert(!std::is_copy_assignable_v<non_copy_assignable>, "km::rtti::test::non_copy_assignable must be non-copy-assignable.");

class non_move_assignable
{
public:
	non_move_assignable() = default;
	non_move_assignable(non_move_assignable const&) = default;
	non_move_assignable(non_move_assignable&&) = default;
	~non_move_assignable() = default;
	non_move_assignable& operator=(non_move_assignable const&) = default;
	non_move_assignable& operator=(non_move_assignable&&) = delete;
};
static_assert(!std::is_move_assignable_v<non_move_assignable>, "km::rtti::test::non_move_assignable must be non-move-assignable.");

}

#include "utils.inl"
