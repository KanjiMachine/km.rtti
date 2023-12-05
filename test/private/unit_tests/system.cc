//!
//! @file   unit_tests/system.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::system.
//!

// C++
#include <memory>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/assert.h>
#include <km/rtti/system.h>

#include "utils.h"
#if KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_PLUGIN
#include "plugin_utils.h"
#endif

namespace km::rtti::test
{

// Test that a system can be created that is_system_ready() returns true only when there's a system.
KM_TEST("km/rtti/system/ready")
{
	scoped_assert_handler const use_assert_handler;

	KM_TEST_REQUIRED(!is_system_ready());

	{
		system const rtti_system;
		KM_TEST_REQUIRED(is_system_ready());
	}

	KM_TEST_REQUIRED(!is_system_ready());
}

// Test that a system can be re-created after the previous one has been destroyed.
KM_TEST("km/rtti/system/multiple_systems")
{
	scoped_assert_handler const use_assert_handler;

	KM_TEST_REQUIRED(!is_system_ready());

	{
		system const rtti_system;
		KM_TEST_REQUIRED(is_system_ready());
	}

	KM_TEST_REQUIRED(!is_system_ready());

	{
		system const another_rtti_system;
		KM_TEST_REQUIRED(is_system_ready());
	}

	KM_TEST_REQUIRED(!is_system_ready());
}

// Test that system objects created when another system exists have no effect on the global registry (it's the same object).
// The global registry must belong to the oldest system object.
KM_TEST("km/rtti/system/multiple_systems_at_same_time")
{
	scoped_assert_handler const use_assert_handler;

	KM_TEST_REQUIRED(!is_system_ready());

	{
		system const rtti_system;
		registry const& current_global_registry = global_registry::get();

		KM_TEST_REQUIRED(is_system_ready());

		{
			system const another_rtti_system;
			KM_TEST_REQUIRED(is_system_ready());

			registry const& current_global_registry_2 = global_registry::get();
			KM_TEST_REQUIRED(std::addressof(current_global_registry) == std::addressof(current_global_registry_2));
		}

		KM_TEST_REQUIRED(is_system_ready());

		registry const& current_global_registry_3 = global_registry::get();
		KM_TEST_REQUIRED(std::addressof(current_global_registry) == std::addressof(current_global_registry_3));
	}

	KM_TEST_REQUIRED(!is_system_ready());
}

// Verify that calling methods in the global_registry namespace (excluding the query_...() functions) will trigger an assert if there's no system object.
KM_TEST("km/rtti/system/global_registry_without_system")
{
	scoped_assert_handler const use_assert_handler;

	try
	{
		global_registry::get();
		// This should not be executed.
		KM_TEST_FAILED;
	}
	catch (...)
	{
		KM_TEST_REQUIRED(is_assert_exception());
	}

	try
	{
		global_registry::get_types();
		// This should not be executed.
		KM_TEST_FAILED;
	}
	catch (...)
	{
		KM_TEST_REQUIRED(is_assert_exception());
	}

	try
	{
		global_registry::get_variables();
		// This should not be executed.
		KM_TEST_FAILED;
	}
	catch (...)
	{
		KM_TEST_REQUIRED(is_assert_exception());
	}

	try
	{
		global_registry::get_functions();
		// This should not be executed.
		KM_TEST_FAILED;
	}
	catch (...)
	{
		KM_TEST_REQUIRED(is_assert_exception());
	}
}

//! @brief Test type used in the query_without_system test.
struct type_to_query {};

//! @brief Test global variable used in the query_without_system test.
static bool variable_to_query;

//! @brief Test global function used in the query_without_system test.
void function_to_query() {}

// Verify that calling the query_...() functions without the RTTI system ready will return invalid identifiers.
KM_TEST("km/rtti/system/query_without_system")
{
	scoped_assert_handler const use_assert_handler;

	KM_TEST_REQUIRED(!global_registry::query_type<type_to_query>().is_valid());
	KM_TEST_REQUIRED(!global_registry::query_cvr_type<type_to_query>().is_valid());
	KM_TEST_REQUIRED(!global_registry::query_variable<std::addressof(variable_to_query)>().is_valid());
	KM_TEST_REQUIRED(!global_registry::query_function<std::addressof(function_to_query)>().is_valid());
}

struct registry_info
{
	std::size_t types_count;
	std::size_t variables_count;
	std::size_t functions_count;
};

static constexpr registry_info get_global_registry_expected_info() noexcept
{
	registry_info info{};
	// These numbers must be updated every time the number of types, variables and/or function registered with RTTI changes.
	// The numbers outside the ifdef block are the types, variables and functions defined in the unit test module itself.
	// The numbers inside the ifdef block are the types, variables and functions defined in the external shared library (which might not be available, it depends on the build configuration).
	info.types_count = 60;
	info.variables_count = 3;
	info.functions_count = 4;
#if KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_LIBRARY
	info.types_count += 0;
	info.variables_count += 1;
	info.functions_count += 2;
#endif
	return info;
}

// Dump the content of the global registry.
// In addition, check that the number of types/variables/functions in the global registry is correct.
KM_TEST("km/rtti/system/dump_global_registry")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	dump_registry(global_registry::get());

	registry_info constexpr expected_info = get_global_registry_expected_info();
	KM_TEST_REQUIRED(global_registry::get_types().get_size() == expected_info.types_count);
	KM_TEST_REQUIRED(global_registry::get_variables().get_size() == expected_info.variables_count);
	KM_TEST_REQUIRED(global_registry::get_functions().get_size() == expected_info.functions_count);
}

#if KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_PLUGIN

static constexpr registry_info get_global_registry_expected_info_with_plugin() noexcept
{
	registry_info info = get_global_registry_expected_info();
	// These numbers must be updated every time the number of types, variables and/or function registered with RTTI by the helper plugin changes.
	info.types_count += 1;
	info.variables_count += 1;
	info.functions_count += 1;
	return info;
}

// Check that RTTI data provided by plugins loaded before initializing the RTTI system is correctly available.
KM_TEST("km/rtti/system/external_plugin/before_system")
{
	external_plugin_scope const plugin_scope{ KM_RTTI_UNIT_TESTS_EXTERNAL_PLUGIN_NAME };
	KM_TEST_REQUIRED(plugin_scope.is_loaded());

	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	registry_info constexpr expected_info = get_global_registry_expected_info_with_plugin();
	KM_TEST_REQUIRED(global_registry::get_types().get_size() == expected_info.types_count);
	KM_TEST_REQUIRED(global_registry::get_variables().get_size() == expected_info.variables_count);
	KM_TEST_REQUIRED(global_registry::get_functions().get_size() == expected_info.functions_count);
}

// Check that RTTI data provided by plugins loaded after initializing the RTTI system is correctly available.
// Check also that the RTTI data is correctly removed when the plugin is unloaded.
KM_TEST("km/rtti/system/external_plugin/after_system")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	registry_info constexpr expected_info = get_global_registry_expected_info();
	KM_TEST_REQUIRED(global_registry::get_types().get_size() == expected_info.types_count);
	KM_TEST_REQUIRED(global_registry::get_variables().get_size() == expected_info.variables_count);
	KM_TEST_REQUIRED(global_registry::get_functions().get_size() == expected_info.functions_count);

	{
		external_plugin_scope const plugin_scope{ KM_RTTI_UNIT_TESTS_EXTERNAL_PLUGIN_NAME };
		KM_TEST_REQUIRED(plugin_scope.is_loaded());

		registry_info constexpr expected_info_with_plugin = get_global_registry_expected_info_with_plugin();
		KM_TEST_REQUIRED(global_registry::get_types().get_size() == expected_info_with_plugin.types_count);
		KM_TEST_REQUIRED(global_registry::get_variables().get_size() == expected_info_with_plugin.variables_count);
		KM_TEST_REQUIRED(global_registry::get_functions().get_size() == expected_info_with_plugin.functions_count);
	}

	KM_TEST_REQUIRED(global_registry::get_types().get_size() == expected_info.types_count);
	KM_TEST_REQUIRED(global_registry::get_variables().get_size() == expected_info.variables_count);
	KM_TEST_REQUIRED(global_registry::get_functions().get_size() == expected_info.functions_count);
}

#endif

}
