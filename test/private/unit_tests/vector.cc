//!
//! @file   unit_tests/vector.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::vector.
//!

// C++
#include <memory>
#include <new>
#include <type_traits>

// km.common
#include <km/constexpr_utils.h>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/extension_framework.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>
#include <km/rtti/vector.h>

#include "utils.h"

namespace km::rtti::test
{

// Test that a default constructed object vector is invalid.
KM_TEST("km/rtti/vector/invalid")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	vector test_vector;
	KM_TEST_REQUIRED(!test_vector.is_valid());
	KM_TEST_REQUIRED(!test_vector.get_element_type().is_valid());
	KM_TEST_REQUIRED(!test_vector.is_const());
	KM_TEST_REQUIRED(test_vector.is_empty());
	KM_TEST_REQUIRED(test_vector.get_size() == 0);
	KM_TEST_REQUIRED(test_vector.get_capacity() == 0);

	// All the modifying methods except 'set_element(_cvr)_type()' should fail.
	int value = 12;
	object const value_object = object::make(reference_initialization, value);
	KM_TEST_REQUIRED(!test_vector.set_const());
	KM_TEST_REQUIRED(!test_vector.resize(3, default_initialization));
	KM_TEST_REQUIRED(!test_vector.resize(4, value_initialization));
	KM_TEST_REQUIRED(!test_vector.resize(2, copy_initialization, object{}));
	KM_TEST_REQUIRED(!test_vector.resize(2, copy_initialization, value_object));
	KM_TEST_REQUIRED(!test_vector.resize(2, copy_initialization, nullptr));
	KM_TEST_REQUIRED(!test_vector.resize(2, copy_initialization, &value));
	KM_TEST_REQUIRED(!test_vector.reserve(8));
	KM_TEST_REQUIRED(!test_vector.push_back(copy_initialization, object{}));
	KM_TEST_REQUIRED(!test_vector.push_back(copy_initialization, value_object));
	KM_TEST_REQUIRED(!test_vector.push_back(copy_initialization, nullptr));
	KM_TEST_REQUIRED(!test_vector.push_back(copy_initialization, &value));
	KM_TEST_REQUIRED(!test_vector.push_back(move_initialization, object{}));
	KM_TEST_REQUIRED(!test_vector.push_back(move_initialization, value_object));
	KM_TEST_REQUIRED(!test_vector.push_back(move_initialization, nullptr));
	KM_TEST_REQUIRED(!test_vector.push_back(move_initialization, &value));
	KM_TEST_REQUIRED(!test_vector.emplace_back(default_initialization));
	KM_TEST_REQUIRED(!test_vector.emplace_back(value_initialization));
	KM_TEST_REQUIRED(!test_vector.emplace_back(copy_initialization, object{}));
	KM_TEST_REQUIRED(!test_vector.emplace_back(copy_initialization, value_object));
	KM_TEST_REQUIRED(!test_vector.emplace_back(copy_initialization, nullptr));
	KM_TEST_REQUIRED(!test_vector.emplace_back(copy_initialization, &value));
	KM_TEST_REQUIRED(!test_vector.emplace_back(move_initialization, object{}));
	KM_TEST_REQUIRED(!test_vector.emplace_back(move_initialization, value_object));
	KM_TEST_REQUIRED(!test_vector.emplace_back(move_initialization, nullptr));
	KM_TEST_REQUIRED(!test_vector.emplace_back(move_initialization, &value));
	KM_TEST_REQUIRED(test_vector[0].is_empty());
	KM_TEST_REQUIRED(test_vector.access_element(0).is_empty());
	KM_TEST_REQUIRED(test_vector.begin() == test_vector.end());
	KM_TEST_REQUIRED(test_vector.cbegin() == test_vector.cend());
	KM_TEST_REQUIRED(test_vector.rbegin() == test_vector.rend());
	KM_TEST_REQUIRED(test_vector.crbegin() == test_vector.crend());
}

// Test the 'set_element_type()' method of 'km::rtti::vector'.
KM_TEST("km/rtti/vector/set_element_type")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// Verify which types should be supported and which should not.
		vector test_vector;

		KM_TEST_REQUIRED(test_vector.set_element_type(query_type<int>()));
		KM_TEST_REQUIRED(test_vector.set_element_type(query_type<void*>()));
		KM_TEST_REQUIRED(test_vector.set_element_type(query_type<non_default_constructible>()));
		KM_TEST_REQUIRED(test_vector.set_element_type(query_type<non_copy_constructible>()));
		KM_TEST_REQUIRED(test_vector.set_element_type(type::invalid()));

		KM_TEST_REQUIRED(!test_vector.set_element_type(query_type<void>()));
		KM_TEST_REQUIRED(!test_vector.set_element_type(query_type<bool(int)>()));
		KM_TEST_REQUIRED(!test_vector.set_element_type(query_type<non_move_constructible>()));
		KM_TEST_REQUIRED(!test_vector.set_element_type(query_type<non_destructible>()));
	}

	{
		// Check the vector's properties after 'set_element_type()'.
		vector test_vector;

		KM_TEST_REQUIRED(test_vector.set_element_type(query_type<int>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		// Properties shouldn't change if 'set_element_type()' fails.
		KM_TEST_REQUIRED(!test_vector.set_element_type(query_type<void>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		KM_TEST_REQUIRED(test_vector.set_element_type(type::invalid()));
		KM_TEST_REQUIRED(!test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == type::invalid());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == cvr_type::invalid());
	}

	{
		// 'set_element_type()' clears non-empty vectors if the type changes.
		vector test_vector;

		KM_TEST_REQUIRED(test_vector.set_element_type(query_type<int>()));
		KM_TEST_REQUIRED(test_vector.emplace_back(default_initialization));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.get_size() == 1);
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		// The type doesn't change, the vector stays the same.
		KM_TEST_REQUIRED(test_vector.set_element_type(query_type<int>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.get_size() == 1);
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		// The type changes, the vector is cleared.
		KM_TEST_REQUIRED(test_vector.set_element_type(query_type<float>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<float>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<float>());
	}
}

// Test the 'set_element_cvr_type()' method of 'km::rtti::vector'.
KM_TEST("km/rtti/vector/set_element_cvr_type")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// Verify which cvr-qualified types should be supported and which should not.
		vector test_vector;

		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<int>()));
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<void*>()));
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<non_default_constructible>()));
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<non_copy_constructible>()));
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(cvr_type::invalid()));
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<int const>()));

		KM_TEST_REQUIRED(!test_vector.set_element_cvr_type(query_cvr_type<void>()));
		KM_TEST_REQUIRED(!test_vector.set_element_cvr_type(query_cvr_type<bool(int)>()));
		KM_TEST_REQUIRED(!test_vector.set_element_cvr_type(query_cvr_type<non_move_constructible>()));
		KM_TEST_REQUIRED(!test_vector.set_element_cvr_type(query_cvr_type<non_destructible>()));
		KM_TEST_REQUIRED(!test_vector.set_element_cvr_type(query_cvr_type<int volatile>()));
		KM_TEST_REQUIRED(!test_vector.set_element_cvr_type(query_cvr_type<int&>()));
	}

	{
		// Check the vector's properties after 'set_element_cvr_type()'.
		vector test_vector;

		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<int>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		// Properties shouldn't change if 'set_element_type()' fails.
		KM_TEST_REQUIRED(!test_vector.set_element_cvr_type(query_cvr_type<void>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<int const>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int const>());

		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(cvr_type::invalid()));
		KM_TEST_REQUIRED(!test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == type::invalid());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == cvr_type::invalid());
	}

	{
		// 'set_element_cvr_type()' clears non-empty vectors if the type changes or constness is removed.
		vector test_vector;

		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<int>()));
		KM_TEST_REQUIRED(test_vector.emplace_back(default_initialization));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.get_size() == 1);
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		// The type doesn't change, the vector stays the same.
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<int>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.get_size() == 1);
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		// Constness is added, the vector keeps its elements.
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<int const>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.get_size() == 1);
		KM_TEST_REQUIRED(test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int const>());

		// Constness is removed, the vector is cleared.
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<int>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());

		// The type changes, the vector is cleared.
		KM_TEST_REQUIRED(test_vector.emplace_back(default_initialization));
		KM_TEST_REQUIRED(test_vector.get_size() == 1);
		KM_TEST_REQUIRED(test_vector.set_element_cvr_type(query_cvr_type<float>()));
		KM_TEST_REQUIRED(test_vector.is_valid());
		KM_TEST_REQUIRED(test_vector.is_empty());
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_type() == query_type<float>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<float>());
	}
}

// Test the 'set_const()' method of 'km::rtti::vector'.
KM_TEST("km/rtti/vector/set_const")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// Invalid vector cannot be set const.
		vector test_vector;
		KM_TEST_REQUIRED(!test_vector.set_const());
		KM_TEST_REQUIRED(!test_vector.is_const());
	}

	{
		vector test_vector;
		KM_TEST_REQUIRED(test_vector.set_element_type<int>());
		KM_TEST_REQUIRED(test_vector.emplace_back(default_initialization));
		KM_TEST_REQUIRED(!test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(test_vector.get_size() == 1);

		// Adding const doesn't clear the vector.
		KM_TEST_REQUIRED(test_vector.set_const());
		KM_TEST_REQUIRED(test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int const>());
		KM_TEST_REQUIRED(test_vector.get_size() == 1);

		// If the vector is already const, nothing changes.
		KM_TEST_REQUIRED(test_vector.set_const());
		KM_TEST_REQUIRED(test_vector.is_const());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int const>());
		KM_TEST_REQUIRED(test_vector.get_size() == 1);
	}
}

// Test the 'resize()' method of 'km::rtti::vector'.
KM_TEST("km/rtti/vector/resize")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	{
		// resize(default_initialization).
		vector test_vector;
		KM_TEST_REQUIRED(test_vector.set_element_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(test_vector.get_size() == 0);
		KM_TEST_REQUIRED(test_vector.get_capacity() >= test_vector.get_size());

		KM_TEST_REQUIRED(test_vector.resize(3, default_initialization));
		KM_TEST_REQUIRED(!test_vector.is_empty());
		KM_TEST_REQUIRED(test_vector.get_size() == 3);
		KM_TEST_REQUIRED(test_vector.get_capacity() >= test_vector.get_size());

		for (object o : test_vector)
		{
			KM_TEST_REQUIRED(!o.is_empty());
			KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
			KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		}

		KM_TEST_REQUIRED(test_vector.access_element(test_vector.size()).is_empty());
	}

	{
		// resize(value_initialization).
		vector test_vector;
		KM_TEST_REQUIRED(test_vector.set_element_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(test_vector.get_size() == 0);
		KM_TEST_REQUIRED(test_vector.get_capacity() >= test_vector.get_size());

		KM_TEST_REQUIRED(test_vector.resize(7, value_initialization));
		KM_TEST_REQUIRED(!test_vector.is_empty());
		KM_TEST_REQUIRED(test_vector.get_size() == 7);
		KM_TEST_REQUIRED(test_vector.get_capacity() >= test_vector.get_size());

		for (object o : test_vector)
		{
			KM_TEST_REQUIRED(!o.is_empty());
			KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
			KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
			KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == 0);
		}

		KM_TEST_REQUIRED(test_vector.access_element(test_vector.size()).is_empty());
	}

	{
		// resize(copy_initialization, object const&).
		vector test_vector;
		KM_TEST_REQUIRED(test_vector.set_element_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(test_vector.get_size() == 0);
		KM_TEST_REQUIRED(test_vector.get_capacity() >= test_vector.get_size());

		object const value = object::make(copy_initialization, 42);
		KM_TEST_REQUIRED(test_vector.resize(5, copy_initialization, value));
		KM_TEST_REQUIRED(!test_vector.is_empty());
		KM_TEST_REQUIRED(test_vector.get_size() == 5);
		KM_TEST_REQUIRED(test_vector.get_capacity() >= test_vector.get_size());

		for (object o : test_vector)
		{
			KM_TEST_REQUIRED(!o.is_empty());
			KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
			KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
			KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == 42);
		}

		KM_TEST_REQUIRED(test_vector.access_element(test_vector.size()).is_empty());
	}

	{
		// resize(copy_initialization, void*).
		vector test_vector;
		KM_TEST_REQUIRED(test_vector.set_element_type<int>());
		KM_TEST_REQUIRED(test_vector.get_element_cvr_type() == query_cvr_type<int>());
		KM_TEST_REQUIRED(test_vector.get_size() == 0);
		KM_TEST_REQUIRED(test_vector.get_capacity() >= test_vector.get_size());

		int const value = 13;
		KM_TEST_REQUIRED(test_vector.resize(8, copy_initialization, &value));
		KM_TEST_REQUIRED(!test_vector.is_empty());
		KM_TEST_REQUIRED(test_vector.get_size() == 8);
		KM_TEST_REQUIRED(test_vector.get_capacity() >= test_vector.get_size());

		for (object o : test_vector)
		{
			KM_TEST_REQUIRED(!o.is_empty());
			KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
			KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
			KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == 13);
		}

		KM_TEST_REQUIRED(test_vector.access_element(test_vector.size()).is_empty());
	}

	{
		// Check some invalid scenarios.
		{
			vector invalid_vector;
			object const value = object::make<int>(value_initialization);
			KM_TEST_REQUIRED(!invalid_vector.resize(7, default_initialization));
			KM_TEST_REQUIRED(!invalid_vector.resize(7, value_initialization));
			KM_TEST_REQUIRED(!invalid_vector.resize(7, copy_initialization, {}));
			KM_TEST_REQUIRED(!invalid_vector.resize(7, copy_initialization, nullptr));
			KM_TEST_REQUIRED(!invalid_vector.resize(7, copy_initialization, value));
			KM_TEST_REQUIRED(!invalid_vector.resize(7, copy_initialization, value.get_raw_const_pointer()));
			KM_TEST_REQUIRED(invalid_vector.is_empty());
		}
		{
			vector test_vector;
			object const value_with_wrong_type = object::make<float>(value_initialization);
			KM_TEST_REQUIRED(test_vector.set_element_type<int>());
			KM_TEST_REQUIRED(!test_vector.resize(2, copy_initialization, value_with_wrong_type));
			KM_TEST_REQUIRED(test_vector.is_empty());
		}
		{
			vector test_vector;
			KM_TEST_REQUIRED(test_vector.set_element_type<non_default_constructible>());
			KM_TEST_REQUIRED(!test_vector.resize(3, default_initialization));
			KM_TEST_REQUIRED(!test_vector.resize(3, value_initialization));
			KM_TEST_REQUIRED(test_vector.is_empty());
		}
		{
			vector test_vector;
			object const value = object::make<non_copy_constructible>(default_initialization);
			KM_TEST_REQUIRED(test_vector.set_element_type<non_copy_constructible>());
			KM_TEST_REQUIRED(!test_vector.resize(5, copy_initialization, value));
			KM_TEST_REQUIRED(!test_vector.resize(5, copy_initialization, value.get_raw_const_pointer()));
			KM_TEST_REQUIRED(test_vector.is_empty());
		}
	}
}

// Test the 'push_back()' method of 'km::rtti::vector'.
KM_TEST("km/rtti/vector/push_back")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	vector test_vector;
	KM_TEST_REQUIRED(test_vector.set_element_type<int>());
	KM_TEST_REQUIRED(test_vector.is_valid());
	KM_TEST_REQUIRED(test_vector.is_empty());

	int constexpr values[] = { 2, 4, 6, 7, 3, 42, 77, 91, 12345, -3, 0, -255, 256 };
	std::size_t constexpr values_size = array_size(values);

	// Add the values twice, the first time by copy, the second by move (of a copy).
	std::size_t expected_size = 0;
	for (int value : values)
	{
		KM_TEST_REQUIRED(test_vector.push_back(copy_initialization, object::make(const_reference_initialization, value)));
		++expected_size;
	}
	for (int value : values)
	{
		KM_TEST_REQUIRED(test_vector.push_back(move_initialization, object::make(reference_initialization, value)));
		++expected_size;
	}

	{
		// Check some invalid scenarios.
		float wrong_type_value = .1f;
		int const const_value = 2;
		KM_TEST_REQUIRED(!test_vector.push_back(copy_initialization, nullptr)); // Copying from invalid pointer.
		KM_TEST_REQUIRED(!test_vector.push_back(copy_initialization, object::make(const_reference_initialization, wrong_type_value))); // Copying from wrong type.
		KM_TEST_REQUIRED(!test_vector.push_back(move_initialization, nullptr)); // Moving from invalid pointer.
		KM_TEST_REQUIRED(!test_vector.push_back(move_initialization, object::make(reference_initialization, wrong_type_value))); // Moving from wrong type.
		KM_TEST_REQUIRED(!test_vector.push_back(move_initialization, object::make(const_reference_initialization, const_value))); // Moving from const.

		{
			vector invalid_vector;
			KM_TEST_REQUIRED(!invalid_vector.push_back(copy_initialization, nullptr));
			KM_TEST_REQUIRED(!invalid_vector.push_back(copy_initialization, object::make(const_reference_initialization, wrong_type_value)));
			KM_TEST_REQUIRED(!invalid_vector.push_back(move_initialization, nullptr));
			KM_TEST_REQUIRED(!invalid_vector.push_back(move_initialization, object::make(reference_initialization, wrong_type_value)));
			KM_TEST_REQUIRED(invalid_vector.is_empty());
		}
	}

	KM_TEST_REQUIRED(test_vector.get_size() == expected_size);

	std::size_t i = 0;
	for (int value : values)
	{
		object const o = test_vector[i++];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == value);
	}
	for (int value : values)
	{
		object const o = test_vector[i++];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == value);
	}
	KM_TEST_REQUIRED(i == test_vector.get_size());
}

// Test the 'emplace_back()' method of 'km::rtti::vector'.
KM_TEST("km/rtti/vector/emplace_back")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	vector test_vector;
	KM_TEST_REQUIRED(test_vector.set_element_type<int>());
	KM_TEST_REQUIRED(test_vector.is_valid());
	KM_TEST_REQUIRED(test_vector.is_empty());

	int constexpr value_a = 32;
	int constexpr value_b = 42;
	int value_b_copy_1 = value_b;
	int value_b_copy_2 = value_b;

	KM_TEST_REQUIRED(test_vector.emplace_back(default_initialization));
	KM_TEST_REQUIRED(test_vector.emplace_back(value_initialization));
	KM_TEST_REQUIRED(test_vector.emplace_back(copy_initialization, object::make(const_reference_initialization, value_a)));
	KM_TEST_REQUIRED(test_vector.emplace_back(copy_initialization, &value_a));
	KM_TEST_REQUIRED(test_vector.emplace_back(move_initialization, object::make(reference_initialization, value_b_copy_1)));
	KM_TEST_REQUIRED(test_vector.emplace_back(move_initialization, &value_b_copy_2));

	{
		// Check some invalid scenarios.
		float wrong_type_value = .1f;
		KM_TEST_REQUIRED(!test_vector.emplace_back(copy_initialization, nullptr)); // Copying from invalid pointer.
		KM_TEST_REQUIRED(!test_vector.emplace_back(copy_initialization, object::make(const_reference_initialization, wrong_type_value))); // Copying from wrong type.
		KM_TEST_REQUIRED(!test_vector.emplace_back(move_initialization, nullptr)); // Moving from invalid pointer.
		KM_TEST_REQUIRED(!test_vector.emplace_back(move_initialization, object::make(reference_initialization, wrong_type_value))); // Moving from wrong type.
		KM_TEST_REQUIRED(!test_vector.emplace_back(move_initialization, object::make(const_reference_initialization, value_b))); // Moving from const.

		{
			vector invalid_vector;
			KM_TEST_REQUIRED(!invalid_vector.emplace_back(default_initialization));
			KM_TEST_REQUIRED(!invalid_vector.emplace_back(value_initialization));
			KM_TEST_REQUIRED(!invalid_vector.emplace_back(copy_initialization, nullptr));
			KM_TEST_REQUIRED(!invalid_vector.emplace_back(copy_initialization, object::make(const_reference_initialization, wrong_type_value)));
			KM_TEST_REQUIRED(!invalid_vector.emplace_back(move_initialization, nullptr));
			KM_TEST_REQUIRED(!invalid_vector.emplace_back(move_initialization, object::make(reference_initialization, wrong_type_value)));
			KM_TEST_REQUIRED(invalid_vector.is_empty());
		}
	}

	KM_TEST_REQUIRED(test_vector.get_size() == 6);

	{
		// Default-initialized.
		object const o = test_vector[0];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
	}
	{
		// Value-initialized.
		object const o = test_vector[1];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == 0);
	}
	{
		// Copy-initialized from value_a, as object.
		object const o = test_vector[2];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == value_a);
	}
	{
		// Copy-initialized from value_a, as pointer.
		object const o = test_vector[3];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == value_a);
	}
	{
		// Move-initialized from a copy of value_b, as object.
		object const o = test_vector[4];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == value_b);
	}
	{
		// Move-initialized from a copy of value_b, as pointer.
		object const o = test_vector[5];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<int&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		KM_TEST_REQUIRED(*static_cast<int*>(o.get_raw_pointer()) == value_b);
	}

	{
		// Some more invalid scenarios.
		{
			vector other_test_vector;
			KM_TEST_REQUIRED(other_test_vector.set_element_type<non_default_constructible>());
			KM_TEST_REQUIRED(!other_test_vector.emplace_back(default_initialization));
			KM_TEST_REQUIRED(!other_test_vector.emplace_back(value_initialization));
			KM_TEST_REQUIRED(other_test_vector.is_empty());
		}
		{
			vector other_test_vector;
			object const value = object::make<non_copy_constructible>(default_initialization);
			KM_TEST_REQUIRED(other_test_vector.set_element_type<non_copy_constructible>());
			KM_TEST_REQUIRED(!other_test_vector.emplace_back(copy_initialization, value));
			KM_TEST_REQUIRED(!other_test_vector.emplace_back(copy_initialization, value.get_raw_const_pointer()));
			KM_TEST_REQUIRED(other_test_vector.is_empty());
		}
	}

	{
		// Custom initialization.
		vector other_vector;
		KM_TEST_REQUIRED(other_vector.set_element_type<constructors_converters>());
		KM_TEST_REQUIRED(other_vector.emplace_back(custom_initialization, to_span(make_object_array_by_copy(int(1), float(2.f)))));
		KM_TEST_REQUIRED(other_vector.get_size() == 1);
		object const o = other_vector[0];
		KM_TEST_REQUIRED(!o.is_empty());
		KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<constructors_converters&>());
		KM_TEST_REQUIRED(o.get_raw_pointer() != nullptr);
		KM_TEST_REQUIRED(static_cast<constructors_converters*>(o.get_raw_pointer())->get_a() == 1);
		KM_TEST_REQUIRED(static_cast<constructors_converters*>(o.get_raw_pointer())->get_b() == 2.f);
	}
}

// Test the 'reserve()' method of 'km::rtti::vector'.
KM_TEST("km/rtti/vector/reserve")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	vector test_vector;
	KM_TEST_REQUIRED(test_vector.set_element_type<int>());
	KM_TEST_REQUIRED(test_vector.is_valid());
	KM_TEST_REQUIRED(test_vector.is_empty());
	KM_TEST_REQUIRED(test_vector.get_size() == 0);
	KM_TEST_REQUIRED(test_vector.get_capacity() == 0);

	KM_TEST_REQUIRED(test_vector.reserve(14));
	KM_TEST_REQUIRED(test_vector.get_capacity() >= 14);
	KM_TEST_REQUIRED(test_vector.get_size() == 0);

	// The capacity can't be reduced by 'reserve()'.
	std::size_t const old_capacity = test_vector.get_capacity();
	KM_TEST_REQUIRED(test_vector.reserve(10));
	KM_TEST_REQUIRED(test_vector.get_capacity() == old_capacity);
	KM_TEST_REQUIRED(test_vector.get_size() == 0);

	KM_TEST_REQUIRED(test_vector.reserve(old_capacity + 1));
	KM_TEST_REQUIRED(test_vector.get_capacity() >= (old_capacity + 1));
	KM_TEST_REQUIRED(test_vector.get_size() == 0);
}

// Test the 'pop_back()' method of 'km::rtti::vector'.
KM_TEST("km/rtti/vector/pop_back")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	vector test_vector;
	KM_TEST_REQUIRED(test_vector.set_element_type<int>());
	KM_TEST_REQUIRED(test_vector.is_empty());
	KM_TEST_REQUIRED(!test_vector.pop_back());

	KM_TEST_REQUIRED(test_vector.emplace_back(value_initialization));
	KM_TEST_REQUIRED(test_vector.emplace_back(copy_initialization, object::make(const_reference_initialization, 3)));
	KM_TEST_REQUIRED(test_vector.emplace_back(copy_initialization, object::make(const_reference_initialization, 6)));
	KM_TEST_REQUIRED(test_vector.get_size() == 3);
	KM_TEST_REQUIRED(test_vector.back().get_cvr_type() == query_cvr_type<int&>());
	KM_TEST_REQUIRED(*static_cast<int*>(test_vector.back().get_raw_pointer()) == 6);
	KM_TEST_REQUIRED(test_vector.pop_back());
	KM_TEST_REQUIRED(test_vector.get_size() == 2);
	KM_TEST_REQUIRED(test_vector.back().get_cvr_type() == query_cvr_type<int&>());
	KM_TEST_REQUIRED(*static_cast<int*>(test_vector.back().get_raw_pointer()) == 3);
	KM_TEST_REQUIRED(test_vector.pop_back());
	KM_TEST_REQUIRED(test_vector.get_size() == 1);
	KM_TEST_REQUIRED(test_vector.back().get_cvr_type() == query_cvr_type<int&>());
	KM_TEST_REQUIRED(*static_cast<int*>(test_vector.back().get_raw_pointer()) == 0);
	KM_TEST_REQUIRED(test_vector.pop_back());
	KM_TEST_REQUIRED(test_vector.is_empty());
	KM_TEST_REQUIRED(!test_vector.pop_back());
}

}
