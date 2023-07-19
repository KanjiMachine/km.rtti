//!
//! @file   unit_tests/type_info.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::info::type_info.
//!

// C++
#include <memory>

// km.common
#include <km/span.h>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/info/type_info.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>

#include "utils.h"

namespace km::rtti::test
{

// Test if type_info objects created on the stack after the system object are successfully registered in the global registry.
// Also check that, when the type_info object is destroyed, it is correctly removed from the global registry.
KM_TEST("km/rtti/type_info/stack")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	size_t const types_count = global_registry::get_types().get_size();

	type test_type;

	{
		info::type_info test_type_info(info::type_category::void_type);
		test_type = std::addressof(test_type_info);

		{
			span<type const> const type_span = global_registry::get_types();
			// There should be one more type.
			KM_TEST_REQUIRED(type_span.get_size() == (types_count + 1));
			// The type must be somewhere in the global registry.
			KM_TEST_REQUIRED(is_in_container(type_span, test_type));
		}
	}

	// type's pointer is now stale, but we can still use it as long as it's never dereferenced.
	// Comparing two type objects for equality doesn't dereference the pointer.

	{
		span<type const> const type_span = global_registry::get_types();
		// The type should be gone now.
		KM_TEST_REQUIRED(type_span.get_size() == types_count);
		KM_TEST_REQUIRED(!is_in_container(type_span, test_type));
	}
}

// Same as type_info/stack, but the type_info object is created on the heap instead.
KM_TEST("km/rtti/type_info/heap")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	size_t const types_count = global_registry::get_types().get_size();

	auto test_type_info = std::make_unique<info::type_info>(info::type_category::void_type);
	type const test_type{ test_type_info.get() };

	{
		span<type const> const type_span = global_registry::get_types();
		// There should be one more type.
		KM_TEST_REQUIRED(type_span.get_size() == (types_count + 1));
		// The type must be somewhere in the global registry.
		KM_TEST_REQUIRED(is_in_container(type_span, test_type));
	}

	test_type_info.reset();
	// type's pointer is now stale, but we can still use it as long as it's never dereferenced.
	// Comparing two type objects for equality doesn't dereference the pointer.

	{
		span<type const> const type_span = global_registry::get_types();
		// The type should be gone now.
		KM_TEST_REQUIRED(type_span.get_size() == types_count);
		KM_TEST_REQUIRED(!is_in_container(type_span, test_type));
	}
}

}
