//!
//! @file   unit_tests/interface.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::interface.
//!

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/extension_framework.h>
#include <km/rtti/interface.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>

#include "utils.h"

namespace km::rtti::test
{

//! @brief A simple struct.
struct simple_struct
{
	int a = 0;
};

//! @brief Another struct that is unrelated to simple_struct.
struct another_struct {};

// Test that a default constructed interface is "empty".
KM_TEST("km/rtti/interface/empty")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	interface<simple_struct> const interface;
	KM_TEST_REQUIRED(!interface.is_valid());
	KM_TEST_REQUIRED(!interface);
	KM_TEST_REQUIRED(!interface.get_type().is_valid());
	KM_TEST_REQUIRED(!interface.get_cvr_type().is_valid());
	KM_TEST_REQUIRED(interface.get_pointer() == nullptr);
	KM_TEST_REQUIRED(interface.operator->() == nullptr);
	KM_TEST_REQUIRED(interface.get_object().is_empty());
}

// Test that an interface of a certain class type can be created from an object of the same type.
KM_TEST("km/rtti/interface/same_class")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	interface<simple_struct> const interface{ object::make<simple_struct>(default_initialization) };
	KM_TEST_REQUIRED(interface.is_valid());
	KM_TEST_REQUIRED(interface);
	KM_TEST_REQUIRED(interface.get_type() == query_type<simple_struct>());
	KM_TEST_REQUIRED(interface.get_cvr_type() == query_cvr_type<simple_struct>());
	KM_TEST_REQUIRED(interface.get_pointer() != nullptr);
	KM_TEST_REQUIRED(interface.operator->() == interface.get_pointer());
	KM_TEST_REQUIRED(&interface.get_value() == interface.get_pointer());
	KM_TEST_REQUIRED(&interface.operator*() == interface.get_pointer());
	KM_TEST_REQUIRED(interface.get_object().get_cvr_type() == interface.get_cvr_type());
	KM_TEST_REQUIRED(interface.get_object().get_raw_pointer() == interface.get_pointer());
	KM_TEST_REQUIRED(interface->a == 0);
}

// Test that an interface of a certain class type initialized with an object of an unrelated type produces an invalid interface,
// although the object itself is still non-empty.
KM_TEST("km/rtti/interface/unrelated_types")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	interface<simple_struct> const interface{ object::make<another_struct>(default_initialization) };
	KM_TEST_REQUIRED(!interface.is_valid());
	KM_TEST_REQUIRED(!interface);
	KM_TEST_REQUIRED(!interface.get_type().is_valid());
	KM_TEST_REQUIRED(!interface.get_cvr_type().is_valid());
	KM_TEST_REQUIRED(interface.get_pointer() == nullptr);
	KM_TEST_REQUIRED(interface.operator->() == nullptr);
	KM_TEST_REQUIRED(interface.get_object().get_cvr_type() == query_cvr_type<another_struct>());
	KM_TEST_REQUIRED(interface.get_object().upcast(query_cvr_type<simple_struct&>()).is_empty());
}

//! @brief Test interface class with a single pure virtual function.
class simple_interface
{
public:
	~simple_interface() {}

	virtual float function(float t_a, float t_b) = 0;
};

//! @brief An implementation of simple_interface.
class simple_implementation_a : public simple_interface
{
public:
	virtual float function(float t_a, float t_b) override
	{
		return t_a + t_b;
	}
};

//! @brief Another implementation of simple_interface.
class simple_implementation_b : public simple_interface
{
public:
	virtual float function(float t_a, float t_b) override
	{
		return t_a * t_b;
	}
};

KM_RTTI_EXTEND_CPP_TYPE(simple_implementation_a, t_extender)
{
	t_extender.set_base_classes<simple_interface>();
}

KM_RTTI_EXTEND_CPP_TYPE(simple_implementation_b, t_extender)
{
	t_extender.set_base_classes<simple_interface>();
}

// Test that an interface of a certain class type can be created from an object of a type that derives from the first type.
KM_TEST("km/rtti/interface/derived_class")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		interface<simple_interface> const interface{ object::make<simple_implementation_a>(default_initialization) };
		KM_TEST_REQUIRED(interface.is_valid());
		KM_TEST_REQUIRED(interface);
		KM_TEST_REQUIRED(interface.get_type() == query_type<simple_implementation_a>());
		KM_TEST_REQUIRED(interface.get_cvr_type() == query_cvr_type<simple_implementation_a>());
		KM_TEST_REQUIRED(interface.get_pointer() != nullptr);
		KM_TEST_REQUIRED(interface.operator->() == interface.get_pointer());
		KM_TEST_REQUIRED(&interface.get_value() == interface.get_pointer());
		KM_TEST_REQUIRED(&interface.operator*() == interface.get_pointer());
		KM_TEST_REQUIRED(interface.get_object().get_cvr_type() == query_cvr_type<simple_implementation_a>());
		KM_TEST_REQUIRED(interface.get_object().upcast(query_cvr_type<simple_interface&>()).get_raw_pointer() == interface.get_pointer());
		KM_TEST_REQUIRED(interface->function(51.f, 4.f) == simple_implementation_a{}.function(51.f, 4.f));
	}

	{
		interface<simple_interface> const interface{ object::make<simple_implementation_b>(default_initialization) };
		KM_TEST_REQUIRED(interface.is_valid());
		KM_TEST_REQUIRED(interface);
		KM_TEST_REQUIRED(interface.get_type() == query_type<simple_implementation_b>());
		KM_TEST_REQUIRED(interface.get_cvr_type() == query_cvr_type<simple_implementation_b>());
		KM_TEST_REQUIRED(interface.get_pointer() != nullptr);
		KM_TEST_REQUIRED(interface.operator->() == interface.get_pointer());
		KM_TEST_REQUIRED(&interface.get_value() == interface.get_pointer());
		KM_TEST_REQUIRED(&interface.operator*() == interface.get_pointer());
		KM_TEST_REQUIRED(interface.get_object().get_cvr_type() == query_cvr_type<simple_implementation_b>());
		KM_TEST_REQUIRED(interface.get_object().upcast(query_cvr_type<simple_interface&>()).get_raw_pointer() == interface.get_pointer());
		KM_TEST_REQUIRED(interface->function(77.f, 3.f) == simple_implementation_b{}.function(77.f, 3.f));
	}
}

// Test that interface::reset() without arguments moves the object owned by interface out of it.
// Also test that interface::Reset() with an object argument assigns the new object to the interface and releases the old one.
KM_TEST("km/rtti/interface/reset")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// Calling Reset() should give us the object that was owned by the interface.
		interface<simple_struct> interface { object::make<simple_struct>(copy_initialization, { 68 }) };
		KM_TEST_REQUIRED(interface);

		object const old_object = interface.reset();
		KM_TEST_REQUIRED(!interface);
		KM_TEST_REQUIRED(interface.get_object().is_empty());
		KM_TEST_REQUIRED(old_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(old_object.get_raw_pointer())->a == 68);
	}

	{
		// Calling Reset(object const&) should replace the object owned by the interface with the new one.
		interface<simple_struct> interface { object::make<simple_struct>(copy_initialization, { 33 }) };
		KM_TEST_REQUIRED(interface);

		object const new_object = object::make<simple_struct>(copy_initialization, { 50 });
		KM_TEST_REQUIRED(new_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(new_object.get_raw_pointer())->a == 50);

		object const old_object = interface.reset(new_object);
		KM_TEST_REQUIRED(interface);
		KM_TEST_REQUIRED(interface->a == 50);
		KM_TEST_REQUIRED(old_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(old_object.get_raw_pointer())->a == 33);
		KM_TEST_REQUIRED(new_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(new_object.get_raw_pointer())->a == 50);
	}

	{
		// Calling Reset(object&&) should replace the object owned by the interface with the new one.
		interface<simple_struct> interface { object::make<simple_struct>(copy_initialization, { 326 }) };
		KM_TEST_REQUIRED(interface);

		object new_object = object::make<simple_struct>(copy_initialization, { 9 });
		KM_TEST_REQUIRED(new_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(new_object.get_raw_pointer())->a == 9);

		object const old_object = interface.reset(std::move(new_object));
		KM_TEST_REQUIRED(interface);
		KM_TEST_REQUIRED(interface->a == 9);
		KM_TEST_REQUIRED(old_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(old_object.get_raw_pointer())->a == 326);
		KM_TEST_REQUIRED(new_object.is_empty());
	}
}

// Test that assigment operators behave like reset().
KM_TEST("km/rtti/interface/assignment_operator")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// operator=(object const&).
		interface<simple_struct> interface{ object::make<simple_struct>(copy_initialization, { 24 }) };
		KM_TEST_REQUIRED(interface);
		KM_TEST_REQUIRED(interface->a == 24);

		object const new_object = object::make<simple_struct>(copy_initialization, { 90 });
		KM_TEST_REQUIRED(new_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(new_object.get_raw_pointer())->a == 90);

		interface = new_object;
		KM_TEST_REQUIRED(interface);
		KM_TEST_REQUIRED(interface->a == 90);
		KM_TEST_REQUIRED(new_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(new_object.get_raw_pointer())->a == 90);
	}

	{
		// operator=(object&&).
		interface<simple_struct> interface{ object::make<simple_struct>(copy_initialization, { 70 }) };
		KM_TEST_REQUIRED(interface);
		KM_TEST_REQUIRED(interface->a == 70);

		object new_object = object::make<simple_struct>(copy_initialization, { -1 });
		KM_TEST_REQUIRED(new_object.get_cvr_type() == query_cvr_type<simple_struct>());
		KM_TEST_REQUIRED(static_cast<simple_struct*>(new_object.get_raw_pointer())->a == -1);

		interface = std::move(new_object);
		KM_TEST_REQUIRED(interface);
		KM_TEST_REQUIRED(interface->a == -1);
		KM_TEST_REQUIRED(new_object.is_empty());
	}

	{
		// operator=(interface const&).
		interface<simple_struct> interface_a{ object::make<simple_struct>(copy_initialization, { 22 }) };
		KM_TEST_REQUIRED(interface_a);
		KM_TEST_REQUIRED(interface_a->a == 22);

		interface<simple_struct> interface_b{ object::make<simple_struct>(copy_initialization, { 21 }) };
		KM_TEST_REQUIRED(interface_b);
		KM_TEST_REQUIRED(interface_b->a == 21);

		interface_a = interface_b;
		KM_TEST_REQUIRED(interface_a);
		KM_TEST_REQUIRED(interface_a->a == 21);
		KM_TEST_REQUIRED(interface_b);
		KM_TEST_REQUIRED(interface_b->a == 21);
	}

	{
		// operator=(interface&&).
		interface<simple_struct> interface_a{ object::make<simple_struct>(copy_initialization, { 7 }) };
		KM_TEST_REQUIRED(interface_a);
		KM_TEST_REQUIRED(interface_a->a == 7);

		interface<simple_struct> interface_b{ object::make<simple_struct>(copy_initialization, { 1001 }) };
		KM_TEST_REQUIRED(interface_b);
		KM_TEST_REQUIRED(interface_b->a == 1001);

		interface_a = std::move(interface_b);
		KM_TEST_REQUIRED(interface_a);
		KM_TEST_REQUIRED(interface_a->a == 1001);
		KM_TEST_REQUIRED(!interface_b);
		KM_TEST_REQUIRED(interface_b.get_object().is_empty());
	}
}

}
