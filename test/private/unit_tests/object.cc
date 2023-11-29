//!
//! @file   unit_tests/object.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::object.
//!

// C++
#include <memory>
#include <new>
#include <type_traits>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/extension_framework.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>

#include "utils.h"

namespace km::rtti::test
{

// Test that a default constructed object is invalid.
// Its type must be also invalid and it must be neither const nor a reference.
KM_TEST("km/rtti/object/empty")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	object const object;
	KM_TEST_REQUIRED(object.is_empty());
	KM_TEST_REQUIRED(!object.get_type().is_valid());
	KM_TEST_REQUIRED(!object.is_const());
	KM_TEST_REQUIRED(!object.is_reference());
}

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
		void operator()(non_destructible* t_object) const { delete t_object; }
	};

	non_destructible() = default;
	non_destructible(non_destructible const&) = default;
	non_destructible(non_destructible&&) = default;
	non_destructible& operator=(non_destructible const&) = default;
	non_destructible& operator=(non_destructible&&) = default;

	static auto create() { return std::unique_ptr<non_destructible, deleter>{ new non_destructible }; }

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

abstract::~abstract()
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

// Test that an object created with default initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
KM_TEST("km/rtti/object/default_initialization")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		object const object = object::make<int>(default_initialization);
		KM_TEST_REQUIRED(!object.is_empty());
		KM_TEST_REQUIRED(object.get_type() == query_type<int>());
		KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(!object.is_const());
		KM_TEST_REQUIRED(!object.is_reference());
		KM_TEST_REQUIRED(object.get_raw_pointer() != nullptr);
	}

	// The following should fail:
	// - Invalid type.
	KM_TEST_REQUIRED(!object{}.create(default_initialization, type{}));
	// - Non default-constructible type.
	KM_TEST_REQUIRED(!object{}.create(default_initialization, query_type<non_default_constructible>()));
	// - Non destructible type.
	KM_TEST_REQUIRED(!object{}.create(default_initialization, query_type<non_destructible>()));
	// - Abstract type (which is non-destructible in RTTI).
	KM_TEST_REQUIRED(!object{}.create(default_initialization, query_type<abstract>()));
	// - Already created.
	KM_TEST_REQUIRED(!object::make<float>(default_initialization).create(default_initialization, query_type<int>()));
}

// Test that an object created with value initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to a value-initialized object of that type.
KM_TEST("km/rtti/object/value_initialization")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		object const object = object::make<int>(value_initialization);
		KM_TEST_REQUIRED(!object.is_empty());
		KM_TEST_REQUIRED(object.get_type() == query_type<int>());
		KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(!object.is_const());
		KM_TEST_REQUIRED(!object.is_reference());
		KM_TEST_REQUIRED(object.get_raw_pointer() != nullptr);
		// Value initialization check.
		KM_TEST_REQUIRED(*static_cast<int*>(object.get_raw_pointer()) == int{});
	}

	// The following should fail:
	// - Invalid type.
	KM_TEST_REQUIRED(!object{}.create(value_initialization, type{}));
	// - Non default-constructible type.
	KM_TEST_REQUIRED(!object{}.create(value_initialization, query_type<non_default_constructible>()));
	// - Non destructible type.
	KM_TEST_REQUIRED(!object{}.create(value_initialization, query_type<non_destructible>()));
	// - Abstract type (which is non-destructible in RTTI).
	KM_TEST_REQUIRED(!object{}.create(value_initialization, query_type<abstract>()));
	// - Already created.
	KM_TEST_REQUIRED(!object::make<float>(default_initialization).create(value_initialization, query_type<int>()));
}

// Test that an object created with copy initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to the reference object's value.
KM_TEST("km/rtti/object/copy_initialization")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	float source = 42.f;
	{
		object const object = object::make(copy_initialization, source);
		KM_TEST_REQUIRED(!object.is_empty());
		KM_TEST_REQUIRED(object.get_type() == query_type<float>());
		KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<float>());
		KM_TEST_REQUIRED(!object.is_const());
		KM_TEST_REQUIRED(!object.is_reference());
		KM_TEST_REQUIRED(object.get_raw_pointer() != nullptr);
		// Copy initialization check.
		KM_TEST_REQUIRED(*static_cast<float*>(object.get_raw_pointer()) == source);
	}

	// The following should fail:
	// - invalid type.
	KM_TEST_REQUIRED(!object{}.create(copy_initialization, type{}, &source));
	// - invalid pointer.
	KM_TEST_REQUIRED(!object{}.create(copy_initialization, query_type<int>(), nullptr));
	// - Non copy-constructible type.
	KM_TEST_REQUIRED(!object{}.create(copy_initialization, query_type<non_copy_constructible>(), &source));
	// - Non destructible type.
	{
		auto const non_destructible_value = non_destructible::create();
		KM_TEST_REQUIRED(!object{}.create(copy_initialization, query_type<non_destructible>(), non_destructible_value.get()));
	}
	// - Abstract type (which is non-destructible in RTTI).
	{
		auto const abstract_value = abstract::create();
		KM_TEST_REQUIRED(!object{}.create(copy_initialization, query_type<abstract>(), abstract_value.get()));
	}
	// - Already created.
	KM_TEST_REQUIRED(!object::make<float>(default_initialization).create(copy_initialization, source));
}

// Test that an object created with move initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to the reference object's value before the move.
KM_TEST("km/rtti/object/move_initialization")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	char source = 'Z';
	{
		char const check_value = source;
		object const object = object::make(move_initialization, std::move(source));
		KM_TEST_REQUIRED(!object.is_empty());
		KM_TEST_REQUIRED(object.get_type() == query_type<char>());
		KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<char>());
		KM_TEST_REQUIRED(!object.is_const());
		KM_TEST_REQUIRED(!object.is_reference());
		KM_TEST_REQUIRED(object.get_raw_pointer() != nullptr);
		// Move initialization check.
		KM_TEST_REQUIRED(*static_cast<char*>(object.get_raw_pointer()) == check_value);
	}

	// The following should fail:
	char another_source = 'N';
	// - Invalid type.
	KM_TEST_REQUIRED(!object{}.create(move_initialization, type{}, &another_source));
	// - Invalid pointer.
	KM_TEST_REQUIRED(!object{}.create(move_initialization, query_type<int>(), nullptr));
	// - Non move-constructible type.
	KM_TEST_REQUIRED(!object{}.create(move_initialization, query_type<non_move_constructible>(), &another_source));
	// - Non destructible type.
	{
		auto const non_destructible_value = non_destructible::create();
		KM_TEST_REQUIRED(!object{}.create(move_initialization, query_type<non_destructible>(), non_destructible_value.get()));
	}
	// - Abstract type (which is non-destructible in RTTI).
	{
		auto const abstract_value = abstract::create();
		KM_TEST_REQUIRED(!object{}.create(move_initialization, query_type<abstract>(), abstract_value.get()));
	}
	// - Already created.
	KM_TEST_REQUIRED(!object::make<float>(default_initialization).create(move_initialization, std::move(another_source)));
}

// @todo Tests for custom_construct.

// Test that an object created as a reference to an existing value of
// type T holds a reference of type T to that value, with the same constness
// as the passed reference.
KM_TEST("km/rtti/object/reference")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	bool source = true;
	{
		// Reference to non-const object is non-const.
		object const object = object::make(reference_initialization, source);
		KM_TEST_REQUIRED(!object.is_empty());
		KM_TEST_REQUIRED(object.get_type() == query_type<bool>());
		KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<bool&>());
		KM_TEST_REQUIRED(!object.is_const());
		KM_TEST_REQUIRED(object.is_reference());
		KM_TEST_REQUIRED(object.get_raw_pointer() == &source);
	}

	double const const_source = 3.14;
	{
		// Reference to const object is const.
		object const const_object = object::make(reference_initialization, const_source);
		KM_TEST_REQUIRED(!const_object.is_empty());
		KM_TEST_REQUIRED(const_object.get_type() == query_type<double>());
		KM_TEST_REQUIRED(const_object.get_cvr_type() == query_cvr_type<double const&>());
		KM_TEST_REQUIRED(const_object.is_const());
		KM_TEST_REQUIRED(const_object.is_reference());
		KM_TEST_REQUIRED(const_object.get_raw_pointer() == nullptr);
		KM_TEST_REQUIRED(const_object.get_raw_const_pointer() == &const_source);
	}

	// Reference to non-destructible type is allowed.
	{
		auto const non_destructible_value = non_destructible::create();
		object non_destructible_object;
		KM_TEST_REQUIRED(non_destructible_object.create(reference_initialization, query_type<non_destructible>(), non_destructible_value.get()));
		KM_TEST_REQUIRED(!non_destructible_object.is_empty());
		KM_TEST_REQUIRED(non_destructible_object.get_type() == query_type<non_destructible>());
		KM_TEST_REQUIRED(non_destructible_object.get_cvr_type() == query_cvr_type<non_destructible&>());
		KM_TEST_REQUIRED(!non_destructible_object.is_const());
		KM_TEST_REQUIRED(non_destructible_object.is_reference());
		KM_TEST_REQUIRED(non_destructible_object.get_raw_pointer() == non_destructible_value.get());
	}

	// Reference to abstract type (which is non-destructible in RTTI) is allowed.
	{
		auto const abstract_value = abstract::create();
		object abstract_object;
		KM_TEST_REQUIRED(abstract_object.create(reference_initialization, query_type<abstract>(), abstract_value.get()));
		KM_TEST_REQUIRED(!abstract_object.is_empty());
		KM_TEST_REQUIRED(abstract_object.get_type() == query_type<abstract>());
		KM_TEST_REQUIRED(abstract_object.get_cvr_type() == query_cvr_type<abstract&>());
		KM_TEST_REQUIRED(!abstract_object.is_const());
		KM_TEST_REQUIRED(abstract_object.is_reference());
		KM_TEST_REQUIRED(abstract_object.get_raw_pointer() == abstract_value.get());
	}

	// The following should fail:
	// - Invalid type.
	KM_TEST_REQUIRED(!object{}.create(reference_initialization, type{}, &source));
	// - Invalid pointer.
	KM_TEST_REQUIRED(!object{}.create(reference_initialization, query_type<int>(), nullptr));
	// - Already created.
	KM_TEST_REQUIRED(!object::make<float>(default_initialization).create(reference_initialization, source));
}

// Test that an object created as a const reference to an existing value of
// type T holds a const reference of type T to that value.
KM_TEST("km/rtti/object/const_reference")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	float source{};
	{
		// Const reference to object is const.
		object const object = object::make(const_reference_initialization, source);
		KM_TEST_REQUIRED(!object.is_empty());
		KM_TEST_REQUIRED(object.get_type() == query_type<float>());
		KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<float const&>());
		KM_TEST_REQUIRED(object.is_const());
		KM_TEST_REQUIRED(object.is_reference());
		KM_TEST_REQUIRED(object.get_raw_pointer() == nullptr);
		KM_TEST_REQUIRED(object.get_raw_const_volatile_pointer() == &source);
	}

	// Const reference to non-destructible type is allowed.
	{
		auto const non_destructible_value = non_destructible::create();
		object non_destructible_object;
		KM_TEST_REQUIRED(non_destructible_object.create(const_reference_initialization, query_type<non_destructible>(), non_destructible_value.get()));
		KM_TEST_REQUIRED(!non_destructible_object.is_empty());
		KM_TEST_REQUIRED(non_destructible_object.get_type() == query_type<non_destructible>());
		KM_TEST_REQUIRED(non_destructible_object.get_cvr_type() == query_cvr_type<non_destructible const&>());
		KM_TEST_REQUIRED(non_destructible_object.is_const());
		KM_TEST_REQUIRED(non_destructible_object.is_reference());
		KM_TEST_REQUIRED(non_destructible_object.get_raw_pointer() == nullptr);
		KM_TEST_REQUIRED(non_destructible_object.get_raw_const_pointer() == non_destructible_value.get());
	}

	// Const reference to abstract type (which is non-destructible in RTTI) is allowed.
	{
		auto const abstract_value = abstract::create();
		object abstract_object;
		KM_TEST_REQUIRED(abstract_object.create(const_reference_initialization, query_type<abstract>(), abstract_value.get()));
		KM_TEST_REQUIRED(!abstract_object.is_empty());
		KM_TEST_REQUIRED(abstract_object.get_type() == query_type<abstract>());
		KM_TEST_REQUIRED(abstract_object.get_cvr_type() == query_cvr_type<abstract const&>());
		KM_TEST_REQUIRED(abstract_object.is_const());
		KM_TEST_REQUIRED(abstract_object.is_reference());
		KM_TEST_REQUIRED(abstract_object.get_raw_pointer() == nullptr);
		KM_TEST_REQUIRED(abstract_object.get_raw_const_pointer() == abstract_value.get());
	}

	// The following should fail:
	// - Invalid type.
	KM_TEST_REQUIRED(!object{}.create(const_reference_initialization, type{}, &source));
	// - Invalid pointer.
	KM_TEST_REQUIRED(!object{}.create(const_reference_initialization, query_type<int>(), nullptr));
	// - Already created.
	KM_TEST_REQUIRED(!object::make<float>(default_initialization).create(const_reference_initialization, source));
}

// Test that an object created with no initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
KM_TEST("km/rtti/object/no_initialization")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		object object;
		KM_TEST_REQUIRED(object.create(no_initialization, query_type<double>()));
		KM_TEST_REQUIRED(!object.is_empty());
		KM_TEST_REQUIRED(object.get_type() == query_type<double>());
		KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<double>());
		KM_TEST_REQUIRED(!object.is_const());
		KM_TEST_REQUIRED(!object.is_reference());
		KM_TEST_REQUIRED(object.get_raw_pointer() != nullptr);
	}

	// The following should fail:
	// - Invalid type.
	KM_TEST_REQUIRED(!object{}.create(no_initialization, type{}));
	// - Non-destructible type.
	KM_TEST_REQUIRED(!object{}.create(no_initialization, query_type<non_destructible>()));
	// - Abstract type (which is non-destructible in RTTI).
	KM_TEST_REQUIRED(!object{}.create(no_initialization, query_type<abstract>()));
	// - Already created.
	KM_TEST_REQUIRED(!object::make<float>(default_initialization).create(no_initialization, query_type<int>()));
}

static bool custom_operations_default_constructor_invoked = false;
static bool custom_operations_copy_constructor_invoked = false;
static bool custom_operations_move_constructor_invoked = false;
static bool custom_operations_destructor_invoked = false;
static bool custom_operations_copy_assignment_operator_invoked = false;
static bool custom_operations_move_assignment_operator_invoked = false;

//! @brief Test type with custom default/copy/move constructor, destructor and copy/move assignment operator.
class custom_operations
{
public:
	custom_operations()
	{
		custom_operations_default_constructor_invoked = true;
	}

	custom_operations(const custom_operations&)
	{
		custom_operations_copy_constructor_invoked = true;
	}

	custom_operations(custom_operations&&) noexcept
	{
		custom_operations_move_constructor_invoked = true;
	}

	~custom_operations()
	{
		custom_operations_destructor_invoked = true;
	}

	custom_operations& operator=(const custom_operations&)
	{
		custom_operations_copy_assignment_operator_invoked = true;
		return *this;
	}

	custom_operations& operator=(custom_operations&&) noexcept
	{
		custom_operations_move_assignment_operator_invoked = true;
		return *this;
	}
};

// Test that if a type defines custom constructors, then constructing an object
// of that type invokes the corresponding custom constructor.
KM_TEST("km/rtti/object/custom_constructors")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		object object;
		// Default initialization must invoke the custom default constructor.
		custom_operations_default_constructor_invoked = false;
		KM_TEST_REQUIRED(object.create<custom_operations>(default_initialization));
		KM_TEST_REQUIRED(custom_operations_default_constructor_invoked);
	}

	{
		object object;
		// Value initialization must invoke the custom default constructor.
		custom_operations_default_constructor_invoked = false;
		KM_TEST_REQUIRED(object.create<custom_operations>(value_initialization));
		KM_TEST_REQUIRED(custom_operations_default_constructor_invoked);
	}

	{
		object object;
		// Copy initialization must invoke the custom copy constructor.
		custom_operations_copy_constructor_invoked = false;
		KM_TEST_REQUIRED(object.create(copy_initialization, custom_operations{}));
		KM_TEST_REQUIRED(custom_operations_copy_constructor_invoked);
	}

	{
		object object;
		// Move initialization must invoke the custom move constructor.
		custom_operations_move_constructor_invoked = false;
		KM_TEST_REQUIRED(object.create(move_initialization, custom_operations{}));
		KM_TEST_REQUIRED(custom_operations_move_constructor_invoked);
	}
}

// Test that if a fully initialized object of type T that has a custom destructor
// is destroyed, then its custom destructor is invoked.
KM_TEST("km/rtti/object/custom_destructor_initialized")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// Fully initialized with default_initialization.
	custom_operations_destructor_invoked = false;
	{
		object object;
		object.create<custom_operations>(default_initialization);
	}
	KM_TEST_REQUIRED(custom_operations_destructor_invoked);

	// Fully initialized with value_initialization.
	custom_operations_destructor_invoked = false;
	{
		object object;
		object.create<custom_operations>(value_initialization);
	}
	KM_TEST_REQUIRED(custom_operations_destructor_invoked);

	// Fully initialized with copy_initialization.
	custom_operations_destructor_invoked = false;
	{
		object object;
		custom_operations value;
		object.create(copy_initialization, value);
	}
	KM_TEST_REQUIRED(custom_operations_destructor_invoked);

	// Fully initialized with move_initialization.
	custom_operations_destructor_invoked = false;
	{
		object object;
		custom_operations value;
		object.create(move_initialization, std::move(value));
	}
	KM_TEST_REQUIRED(custom_operations_destructor_invoked);

	// Fully initialize with no_initialization + set_initialized().
	custom_operations_destructor_invoked = false;
	{
		object object;
		object.create(no_initialization, query_type<custom_operations>());

		// Initialize the object by manually invoking its default constructor.
		void* const object_value = object.get_raw_pointer();
		KM_TEST_REQUIRED(object_value);
		::new (object_value) custom_operations{};

		object.set_initialized();
	}
	KM_TEST_REQUIRED(custom_operations_destructor_invoked);
}

// Test that if a non-fully initialized object of type T that has a custom destructor
// is destroyed, then its custom destructor is not invoked.
KM_TEST("km/rtti/object/custom_destructor_uninitialized")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	custom_operations_destructor_invoked = false;
	{
		object object;
		object.create(no_initialization, query_type<custom_operations>());
	}
	KM_TEST_REQUIRED(!custom_operations_destructor_invoked);
}

// @todo Tests for Convert and dereference.

// Test that object::set_const() marks the object as const.
KM_TEST("km/rtti/object/set_const")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	object object = object::make<int>(default_initialization);
	KM_TEST_REQUIRED(!object.is_const());
	KM_TEST_REQUIRED(!object.is_reference());
	KM_TEST_REQUIRED(object.get_type() == query_type<int>());
	KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<int>());
	KM_TEST_REQUIRED(object.get_raw_pointer() != nullptr);
	KM_TEST_REQUIRED(object.get_raw_const_pointer() != nullptr);

	object.set_const();
	KM_TEST_REQUIRED(object.is_const());
	KM_TEST_REQUIRED(!object.is_reference());
	KM_TEST_REQUIRED(object.get_type() == query_type<int>());
	KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<int const>());
	KM_TEST_REQUIRED(object.get_raw_pointer() == nullptr);
	KM_TEST_REQUIRED(object.get_raw_const_pointer() != nullptr);

	// Calling set_const() twice should have no effect.
	object.set_const();
	KM_TEST_REQUIRED(object.is_const());
	KM_TEST_REQUIRED(!object.is_reference());
	KM_TEST_REQUIRED(object.get_type() == query_type<int>());
	KM_TEST_REQUIRED(object.get_cvr_type() == query_cvr_type<int const>());
	KM_TEST_REQUIRED(object.get_raw_pointer() == nullptr);
	KM_TEST_REQUIRED(object.get_raw_const_pointer() != nullptr);
}

template<typename T>
static bool check_object_value(object const& t_object, T const& t_value)
{
	// Type must match exactly.
	if (t_object.get_type() != query_type<T>())
	{
		return false;
	}

	auto const object_value = static_cast<T const*>(t_object.get_raw_const_pointer());
	if (object_value == nullptr)
	{
		return false;
	}

	// Value must be equal.
	return (*object_value == t_value);
}

//! @brief Copy-assignable struct type for RTTI unit tests.
class copy_assignable
{
public:
	copy_assignable(int t_value = 3) :
		m_value{ t_value }
	{
	}

	copy_assignable(copy_assignable const&) = default;
	copy_assignable(copy_assignable&&) = delete;
	~copy_assignable() = default;
	copy_assignable& operator=(copy_assignable const&) = default;
	copy_assignable& operator=(copy_assignable&&) = delete;

	bool operator==(copy_assignable const& t_other) const
	{
		return (m_value == t_other.m_value);
	}

private:
	int m_value;
};
static_assert(std::is_copy_assignable_v<copy_assignable>, "km::rtti::test::copy_assignable must be copy-assignable.");

//! @brief Move-assignable struct type for RTTI unit tests.
class move_assignable
{
public:
	static constexpr float value_after_move = 0.f;

public:
	move_assignable(float t_value = 1) :
		m_value{ t_value }
	{
	}

	move_assignable(move_assignable const&) = delete;

	move_assignable(move_assignable&& t_other) noexcept
	{
		m_value = std::exchange(t_other.m_value, value_after_move);
	}

	~move_assignable() = default;
	move_assignable& operator=(move_assignable const&) = delete;
	move_assignable& operator=(move_assignable&& t_other) noexcept
	{
		if (this != &t_other)
		{
			m_value = std::exchange(t_other.m_value, value_after_move);
		}

		return *this;
	}

	bool operator==(move_assignable const& t_other) const
	{
		return (m_value == t_other.m_value);
	}

private:
	float m_value;
};
static_assert(std::is_move_assignable_v<move_assignable>, "km::rtti::test::move_assignable must be copy-assignable.");

// Test that a object holding a non-const value of copy-assignable type can be copy-assigned from another (maybe const) object holding a value of the same type.
// In all the other cases the assignment should fail and hold no effect.
KM_TEST("km/rtti/object/copy_assign")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	KM_TEST_REQUIRED(query_type<copy_assignable>().is_copy_assignable());

	object const test_object = object::make<copy_assignable>(default_initialization);
	KM_TEST_REQUIRED(check_object_value(test_object, copy_assignable()));

	object const another_object = object::make(copy_initialization, copy_assignable{ 42 });
	KM_TEST_REQUIRED(check_object_value(another_object, copy_assignable{ 42 }));

	KM_TEST_REQUIRED(test_object.assign(copy_initialization, another_object));
	KM_TEST_REQUIRED(check_object_value(test_object, copy_assignable{ 42 }));
	KM_TEST_REQUIRED(check_object_value(another_object, copy_assignable{ 42 }));

	object another_const_object = object::make(copy_initialization, copy_assignable{ 7 });
	another_const_object.set_const();
	KM_TEST_REQUIRED(check_object_value(another_const_object, copy_assignable{ 7 }));

	KM_TEST_REQUIRED(test_object.assign(copy_initialization, another_const_object));
	KM_TEST_REQUIRED(check_object_value(test_object, copy_assignable{ 7 }));
	KM_TEST_REQUIRED(check_object_value(another_const_object, copy_assignable{ 7 }));

	// Assignment to object with const value should not be possible.
	object const_object = object::make(copy_initialization, copy_assignable{ 2 });
	const_object.set_const();
	KM_TEST_REQUIRED(check_object_value(const_object, copy_assignable{ 2 }));

	KM_TEST_REQUIRED(!const_object.assign(copy_initialization, another_object));
	KM_TEST_REQUIRED(check_object_value(const_object, copy_assignable{ 2 }));
	KM_TEST_REQUIRED(check_object_value(another_object, copy_assignable{ 42 }));

	KM_TEST_REQUIRED(!const_object.assign(copy_initialization, another_const_object));
	KM_TEST_REQUIRED(check_object_value(const_object, copy_assignable{ 2 }));
	KM_TEST_REQUIRED(check_object_value(another_const_object, copy_assignable{ 7 }));

	// Assignment from object with value of different type should not be possible.
	object const object_with_different_type = object::make(copy_initialization, int(3));
	KM_TEST_REQUIRED(check_object_value(object_with_different_type, int(3)));

	KM_TEST_REQUIRED(!test_object.assign(copy_initialization, object_with_different_type));
	KM_TEST_REQUIRED(check_object_value(test_object, copy_assignable{ 7 }));
	KM_TEST_REQUIRED(check_object_value(object_with_different_type, int(3)));

	// Assignment for objects with non-copy-assignable types should fail.
	KM_TEST_REQUIRED(!query_type<non_copy_assignable>().is_copy_assignable());
	object const non_copy_assignable_object = object::make<non_copy_assignable>(default_initialization);
	object const other_non_copy_assignable_object = object::make<non_copy_assignable>(default_initialization);
	KM_TEST_REQUIRED(non_copy_assignable_object.get_type() == query_type<non_copy_assignable>());
	KM_TEST_REQUIRED(other_non_copy_assignable_object.get_type() == query_type<non_copy_assignable>());
	KM_TEST_REQUIRED(!non_copy_assignable_object.assign(copy_initialization, other_non_copy_assignable_object));
}

// Test that a object holding a non-const value of move-assignable type can be move-assigned from another non-const object holding a value of the same type.
// In all the other cases the assignment should fail and hold no effect.
KM_TEST("km/rtti/object/move_assign")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	KM_TEST_REQUIRED(query_type<move_assignable>().is_move_assignable());

	object const test_object = object::make<move_assignable>(default_initialization);
	KM_TEST_REQUIRED(check_object_value(test_object, move_assignable()));

	object const another_object = object::make(move_initialization, move_assignable{ 42.f });
	KM_TEST_REQUIRED(check_object_value(another_object, move_assignable{ 42.f }));

	KM_TEST_REQUIRED(test_object.assign(move_initialization, another_object));
	KM_TEST_REQUIRED(check_object_value(test_object, move_assignable{ 42.f }));
	KM_TEST_REQUIRED(check_object_value(another_object, move_assignable(move_assignable::value_after_move)));

	// Assignment from object with const value should not be possible.
	object another_const_object = object::make(move_initialization, move_assignable{ 7.f });
	another_const_object.set_const();
	KM_TEST_REQUIRED(check_object_value(another_const_object, move_assignable{ 7.f }));

	KM_TEST_REQUIRED(!test_object.assign(move_initialization, another_const_object));
	KM_TEST_REQUIRED(check_object_value(test_object, move_assignable{ 42.f }));
	KM_TEST_REQUIRED(check_object_value(another_const_object, move_assignable{ 7.f }));

	// Assignment to object with const value should not be possible.
	object const_object = object::make(move_initialization, move_assignable{ 5.f });
	const_object.set_const();
	KM_TEST_REQUIRED(check_object_value(const_object, move_assignable{ 5.f }));

	object const another_object_2 = object::make(move_initialization, move_assignable{ 77.f });
	KM_TEST_REQUIRED(check_object_value(another_object_2, move_assignable{ 77.f }));

	KM_TEST_REQUIRED(!const_object.assign(move_initialization, another_object_2));
	KM_TEST_REQUIRED(check_object_value(const_object, move_assignable{ 5.f }));
	KM_TEST_REQUIRED(check_object_value(another_object_2, move_assignable{ 77.f }));

	KM_TEST_REQUIRED(!const_object.assign(move_initialization, another_const_object));
	KM_TEST_REQUIRED(check_object_value(const_object, move_assignable{ 5.f }));
	KM_TEST_REQUIRED(check_object_value(another_const_object, move_assignable{ 7.f }));

	// Assignment from object with value of different type should not be possible.
	object const object_with_different_type = object::make(move_initialization, char('c'));
	KM_TEST_REQUIRED(check_object_value(object_with_different_type, char('c')));

	KM_TEST_REQUIRED(!test_object.assign(move_initialization, object_with_different_type));
	KM_TEST_REQUIRED(check_object_value(test_object, move_assignable{ 42.f }));
	KM_TEST_REQUIRED(check_object_value(object_with_different_type, char('c')));

	// Assignment for objects with non-move-assignable types should fail.
	KM_TEST_REQUIRED(!query_type<non_move_assignable>().is_move_assignable());
	object const non_move_assignable_object = object::make<non_move_assignable>(default_initialization);
	object const other_non_move_assignable_object = object::make<non_move_assignable>(default_initialization);
	KM_TEST_REQUIRED(non_move_assignable_object.get_type() == query_type<non_move_assignable>());
	KM_TEST_REQUIRED(other_non_move_assignable_object.get_type() == query_type<non_move_assignable>());
	KM_TEST_REQUIRED(!non_move_assignable_object.assign(move_initialization, other_non_move_assignable_object));
}

class access_invoke_base
{
	friend void _rtti_access_invoke_base(extensions::cpp_type_info_extender<access_invoke_base>&);

public:
	int function(int t_a, int t_b = 42) const
	{
		return t_a + t_b + m_i;
	}

	void set(int t_value)
	{
		m_i = t_value;
	}

	int& i() { return m_i; }
	int const& i() const { return m_i; }

private:
	int m_i = 123;
};

class access_invoke_derived final : public access_invoke_base
{
	friend void _rtti_access_invoke_derived(extensions::cpp_type_info_extender<access_invoke_derived>&);

public:
	int function(int t_a, int t_b) const
	{
		return t_a + t_b + (i() * 2);
	}

	void reset()
	{
		m_b = false;
	}

	bool& b() { return m_b; }
	bool const& b() const { return m_b; }
	char const& c() const { return m_c; }

private:
	bool m_b = true;
	char const m_c = 'x';
};

KM_RTTI_EXTEND_CPP_TYPE(access_invoke_base, t_extender) { _rtti_access_invoke_base(t_extender); }
void _rtti_access_invoke_base(extensions::cpp_type_info_extender<access_invoke_base>& t_extender)
{
	t_extender.add_variable<&access_invoke_base::m_i>("i"_sv);

	if (auto function_extender = t_extender.add_function<&access_invoke_base::function>("function"_sv))
	{
		function_extender.get_next_formal_argument();
		function_extender.get_next_formal_argument().set_default_value(std::in_place_type<int>, 42);
	}

	t_extender.add_function<&access_invoke_base::set>("set"_sv);
}

KM_RTTI_EXTEND_CPP_TYPE(access_invoke_derived, t_extender) { _rtti_access_invoke_derived(t_extender); }
void _rtti_access_invoke_derived(extensions::cpp_type_info_extender<access_invoke_derived>& t_extender)
{
	t_extender.set_base_classes<access_invoke_base>();

	t_extender.add_variable<&access_invoke_derived::m_b>("b"_sv);
	t_extender.add_variable<&access_invoke_derived::m_c>("c"_sv);

	t_extender.add_function<&access_invoke_derived::function>("function"_sv);
	t_extender.add_function<&access_invoke_derived::reset>("reset"_sv);
}

// Test that reflected member variables of an object's value type can be accessed with object::access().
KM_TEST("km/rtti/object/access")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	object test_object = object::make<access_invoke_derived>(default_initialization);
	KM_TEST_REQUIRED(test_object.get_cvr_type() == query_cvr_type<access_invoke_derived>());
	access_invoke_derived const* const object_value = static_cast<access_invoke_derived*>(test_object.get_raw_pointer());
	KM_TEST_REQUIRED(object_value != nullptr);

	// Access member variable 'b'.
	object member = test_object.access("b"_sv);
	KM_TEST_REQUIRED(!member.is_empty());
	KM_TEST_REQUIRED(member.is_reference());
	KM_TEST_REQUIRED(!member.is_const());
	KM_TEST_REQUIRED(member.get_cvr_type() == query_cvr_type<bool&>());
	KM_TEST_REQUIRED(member.get_raw_pointer() == &object_value->b());

	// Access const member variable 'c'.
	member = test_object.access("c"_sv);
	KM_TEST_REQUIRED(!member.is_empty());
	KM_TEST_REQUIRED(member.is_reference());
	KM_TEST_REQUIRED(member.is_const());
	KM_TEST_REQUIRED(member.get_cvr_type() == query_cvr_type<char const&>());
	KM_TEST_REQUIRED(member.get_raw_const_pointer() == &object_value->c());

	// Access base member variable 'i'.
	member = test_object.access("i"_sv);
	KM_TEST_REQUIRED(!member.is_empty());
	KM_TEST_REQUIRED(member.is_reference());
	KM_TEST_REQUIRED(!member.is_const());
	KM_TEST_REQUIRED(member.get_cvr_type() == query_cvr_type<int&>());
	KM_TEST_REQUIRED(member.get_raw_pointer() == &object_value->i());

	// No member variable named 'm'.
	member = test_object.access("m"_sv);
	KM_TEST_REQUIRED(member.is_empty());

	test_object.set_const();

	// Access member variable 'b' on const object should give a const reference.
	member = test_object.access("b"_sv);
	KM_TEST_REQUIRED(!member.is_empty());
	KM_TEST_REQUIRED(member.is_reference());
	KM_TEST_REQUIRED(member.is_const());
	KM_TEST_REQUIRED(member.get_cvr_type() == query_cvr_type<bool const&>());
	KM_TEST_REQUIRED(member.get_raw_const_pointer() == &object_value->b());

	// Access const member variable 'c' on const object should still give a const reference.
	member = test_object.access("c"_sv);
	KM_TEST_REQUIRED(!member.is_empty());
	KM_TEST_REQUIRED(member.is_reference());
	KM_TEST_REQUIRED(member.is_const());
	KM_TEST_REQUIRED(member.get_cvr_type() == query_cvr_type<char const&>());
	KM_TEST_REQUIRED(member.get_raw_const_pointer() == &object_value->c());

	// Access base member variable 'i' on const object should give a const reference.
	member = test_object.access("i"_sv);
	KM_TEST_REQUIRED(!member.is_empty());
	KM_TEST_REQUIRED(member.is_reference());
	KM_TEST_REQUIRED(member.is_const());
	KM_TEST_REQUIRED(member.get_cvr_type() == query_cvr_type<int const&>());
	KM_TEST_REQUIRED(member.get_raw_const_pointer() == &object_value->i());
}

// Test that reflected member functions of an object's value type can be invoked with object::invoke().
KM_TEST("km/rtti/object/invoke")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	object test_object = object::make<access_invoke_derived>(default_initialization);
	KM_TEST_REQUIRED(test_object.get_cvr_type() == query_cvr_type<access_invoke_derived>());
	access_invoke_derived* const object_value = static_cast<access_invoke_derived*>(test_object.get_raw_pointer());

	{
		// Invoke member method 'void access_invoke_derived::Reset()'.
		object_value->b() = true;
		std::optional<object> const result = test_object.invoke("reset"_sv, {});
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().is_empty());
		KM_TEST_REQUIRED(!object_value->b());
	}

	{
		// Invoke member function 'int access_invoke_derived::function(int, int)'.
		int const args[] = { 55, 321 };
		std::optional<object> const result = test_object.invoke("function"_sv, to_span(copy_array_to_object_array(args)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(*static_cast<int*>(result.value().get_raw_pointer()) == object_value->function(args[0], args[1]));
	}

	{
		// Invoke member function 'void access_invoke_base::Set(int)' in the base class.
		int const args[] = { 3 };
		object_value->i() = 0;
		std::optional<object> const result = test_object.invoke("set"_sv, to_span(copy_array_to_object_array(args)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().is_empty());
		KM_TEST_REQUIRED(object_value->i() == args[0]);
	}

	{
		// Invoke member function 'int access_invoke_base::function(int, int)' in the base class by exploiting the default argument of the function.
		int const args[] = { 25 };
		std::optional<object> const result = test_object.invoke("function"_sv, to_span(copy_array_to_object_array(args)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(*static_cast<int*>(result.value().get_raw_pointer()) == object_value->access_invoke_base::function(args[0]));
	}

	// Try to invoke functions/methods on a const object.
	test_object.set_const();

	{
		// Member method 'void access_invoke_derived::Reset()' is not const and cannot be invoked.
		std::optional<object> const result = test_object.invoke("reset"_sv, {});
		KM_TEST_REQUIRED(!result.has_value());
	}

	{
		// Member function 'int access_invoke_derived::function(int, int)' is const and can be invoked.
		int const args[] = { 88, 77 };
		std::optional<object> const result = test_object.invoke("function"_sv, to_span(copy_array_to_object_array(args)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(*static_cast<int*>(result.value().get_raw_pointer()) == object_value->function(args[0], args[1]));
	}

	{
		// Member function 'void access_invoke_base::Set(int)' in the base class is not const and cannot be invoked.
		int const args[] = { 7 };
		std::optional<object> const result = test_object.invoke("set"_sv, to_span(copy_array_to_object_array(args)));
		KM_TEST_REQUIRED(!result.has_value());
	}

	{
		// Member function 'int access_invoke_base::function(int, int)' in the base class is const and can be invoked by exploiting the default argument.
		int const args[] = { 99 };
		std::optional<object> const result = test_object.invoke("function"_sv, to_span(copy_array_to_object_array(args)));
		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().get_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(*static_cast<int*>(result.value().get_raw_pointer()) == object_value->access_invoke_base::function(args[0]));
	}
}

}
