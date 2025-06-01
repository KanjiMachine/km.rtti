//!
//! \file   utils/common.h
//! \author KanjiMachine
//! \brief  Generic utility functions for unit tests.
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
#include <km/rtti/extension_framework.h>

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

//! \brief RAII class that installs a custom assert handler.
//! \details The assert handler will throw an exception, which will cause the current test to fail.
//! The old handler is restored on destruction.
class scoped_assert_handler
{
public:
	scoped_assert_handler();
	~scoped_assert_handler();

private:
	assert_handler m_previous_handler;
};

//! \brief Check if the current exception has been thrown by the assert handler (that is, an assert has been triggered).
//! \details Call this function inside the catch clause.
//! \return true if the exception comes from the assert handler, false otherwise.
bool is_assert_exception();

// Various utility functions.

template<typename ...Types>
auto type_list_to_cvr_type_vector(type_list<Types...>);

template<typename ...Types>
auto type_list_to_cvr_type_array(type_list<Types...>);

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

// Test types/variables/functions used in various RTTI tests.

//! \brief Enum type for RTTI unit tests.
enum class simple_enum : std::uint16_t {};

//! \brief Enum type with enumerators used in RTTI unit tests.
enum class enum_with_enumerators : std::int16_t
{
	test_value_a = 0,
	test_value_b,
	test_value_c = 42,
	another_value,
	unregistered_value = 127
};

//! \brief Class/struct type for RTTI unit tests.
struct simple_struct_type {};

//! \brief Union type for RTTI unit tests.
union simple_union
{
	int int_field;
	float float_field;
};

//! \brief Non-default-constructible test type.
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

//! \brief Non-copy-constructible test type.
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

//! \brief Non-move-constructible test type.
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

//! \brief Non-destructible test type.
//! \details The type has a destructor, but since it's private it cannot be destroyed from outside the class, so it will appear as non-destructible.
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

//! \brief Abstract types are not destructible in RTTI.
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

//! \brief Struct used as base class for RTTI unit tests.
class base_class_a
{
	friend void _rtti_base_class_a(extensions::cpp_type_info_extender<base_class_a>&);

public:
	void a(char = 'c') {}

private:
	double m_a;
};

//! \brief Struct used as base class for RTTI unit tests.
class base_class_b
{
	friend void _rtti_base_class_b(extensions::cpp_type_info_extender<base_class_b>&);

public:
	void b(int, int const& = 2) {}

private:
	float m_b{};
};

//! \brief Derived struct for RTTI unit tests.
class derived_class : public base_class_a, public base_class_b
{
	friend void _rtti_derived_class(extensions::cpp_type_info_extender<derived_class>&);

public:
	void b(int) {}
	void b(bool const&) {}
	void c() {}
	void d(base_class_a) {}
	void e(base_class_a&) {}
	void f(base_class_a const&) {}

private:
	int m_b{};
	bool m_c{};
};

//! \brief Class with user-defined constructors.
class custom_constructor_class
{
public:
	//! \brief Non-reflected user-defined constructor.
	//! \param t_b First argument.
	//! \param t_c Second argument.
	explicit custom_constructor_class(int t_b, char t_c) noexcept :
		m_b{ t_b },
		m_c{ t_c }
	{
	}

	int get_b() const noexcept { return m_b; }
	char get_c() const noexcept { return m_c; }

private:
	int m_b;
	char m_c;
};

//! \brief Aggregate struct type.
struct aggregate
{
	float f;
	char c;
	int i;
};
static_assert(std::is_aggregate_v<aggregate>);

//! \brief Class with custom non-default constructors and converters for RTTI unit tests.
class constructors_converters
{
public:
	//! \brief Custom constructor.
	explicit constructors_converters(int t_a, float t_b) :
		m_a{ t_a },
		m_b{ t_b }
	{
	}

	//! \brief Non-converting constructor.
	explicit constructors_converters(int t_a) :
		m_a{ t_a },
		m_b{}
	{
	}

	//! \brief Converting constructor.
	constructors_converters(float t_b) :
		m_a{},
		m_b{ t_b }
	{
	}

	//! \brief Static member function acting as non-converting constructor.
	static constructors_converters static_constructor(float t_b)
	{
		return constructors_converters{ t_b * .5f };
	}

	//! \brief Static member function acting as converting constructor.
	static constructors_converters static_converting_constructor(float t_b)
	{
		return constructors_converters{ t_b * 2.f };
	}

	int get_a() const { return m_a; }
	float get_b() const { return m_b; }

	//! \brief Conversion operator.
	explicit operator bool() const { return (m_a != 0) || (m_b != 0.f); }

	//! \brief Conversion operator as external member function.
	static bool external_bool_converter(constructors_converters const& t_this)
	{
		return (t_this.m_a == 1) && (t_this.m_b == 1.f);
	}

private:
	int m_a;
	float m_b;
};

//! \brief Test function used in RTTI unit tests for pointer types.
bool function_pointer_test(int);

}

#include "common.inl"
