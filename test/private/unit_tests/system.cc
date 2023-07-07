//!
//! @file   unit_tests/system.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::System.
//!

#include "utils.h"

// KM.RTTI
#include <km/rtti/assert.h>
#include <km/rtti/system.h>

// KM.Test
#include <KM/Test/TestFramework.h>

// C++
#include <memory>

namespace km::rtti::test
{
using namespace km::test;

// Test that a System can be created that IsReady() returns true only when there's a System.
KM_TEST("KM/RTTI/System/Ready")
{
	ScopedAssertHandler const assertHandler;

	KM_TEST_REQUIRED(!isSystemReady());

	{
		System const rttiSystem;
		KM_TEST_REQUIRED(isSystemReady());
	}

	KM_TEST_REQUIRED(!isSystemReady());
}

// Test that a System can be re-created after the previous one has been destroyed.
KM_TEST("KM/RTTI/System/MultipleSystems")
{
	ScopedAssertHandler const assertHandler;

	KM_TEST_REQUIRED(!isSystemReady());

	{
		System const rttiSystem;
		KM_TEST_REQUIRED(isSystemReady());
	}

	KM_TEST_REQUIRED(!isSystemReady());

	{
		System anotherRttiSystem;
		KM_TEST_REQUIRED(isSystemReady());
	}

	KM_TEST_REQUIRED(!isSystemReady());
}

// Test that System objects created when another System exists have no effect on the global registry (it's the same object).
// The global registry must belong to the oldest System object.
KM_TEST("KM/RTTI/System/MultipleSystemsAtSameTime")
{
	ScopedAssertHandler const assertHandler;

	KM_TEST_REQUIRED(!isSystemReady());

	{
		System const rttiSystem;
		Registry const& globalRegistry = global_registry::get();

		KM_TEST_REQUIRED(isSystemReady());

		{
			System const anotherRttiSystem;
			KM_TEST_REQUIRED(isSystemReady());

			Registry const& globalRegistry2 = global_registry::get();
			KM_TEST_REQUIRED(std::addressof(globalRegistry) == std::addressof(globalRegistry2));
		}

		KM_TEST_REQUIRED(isSystemReady());

		Registry const& globalRegistry3 = global_registry::get();
		KM_TEST_REQUIRED(std::addressof(globalRegistry) == std::addressof(globalRegistry3));
	}

	KM_TEST_REQUIRED(!isSystemReady());
}

// Verify that calling methods in the global_registry namespace (excluding the query...() functions) will trigger an assert if there's no System object.
KM_TEST("KM/RTTI/System/GlobalRegistryWithoutSystem")
{
	ScopedAssertHandler const assertHandler;

	try
	{
		global_registry::get();
		// This should not be executed.
		KM_TEST_FAILED;
	}
	catch (...)
	{
		KM_TEST_REQUIRED(isAssertException());
	}

	try
	{
		global_registry::getTypes();
		// This should not be executed.
		KM_TEST_FAILED;
	}
	catch (...)
	{
		KM_TEST_REQUIRED(isAssertException());
	}

	try
	{
		global_registry::getVariables();
		// This should not be executed.
		KM_TEST_FAILED;
	}
	catch (...)
	{
		KM_TEST_REQUIRED(isAssertException());
	}

	try
	{
		global_registry::getFunctions();
		// This should not be executed.
		KM_TEST_FAILED;
	}
	catch (...)
	{
		KM_TEST_REQUIRED(isAssertException());
	}
}

namespace
{
//! @brief Test type used in the GlobalRegistryWithoutSystem test.
struct GlobalRegistryQueryTypeTest
{
};

//! @brief Test global variable used in the GlobalRegistryWithoutSystem test.
bool s_globalRegistryQueryVariableTest;

//! @brief Test global function used in the GlobalRegistryWithoutSystem test.
void globalRegistryQueryFunctionTest()
{
}
}

// Verify that calling the query...() functions without the RTTI system ready will return invalid identifiers.
KM_TEST("KM/RTTI/System/QueryWithoutSystem")
{
	ScopedAssertHandler const assertHandler;

	KM_TEST_REQUIRED(!global_registry::queryType<GlobalRegistryQueryTypeTest>().IsValid());
	KM_TEST_REQUIRED(!global_registry::queryCvrType<GlobalRegistryQueryTypeTest>().IsValid());
	KM_TEST_REQUIRED(!global_registry::queryVariable<std::addressof(s_globalRegistryQueryVariableTest)>().IsValid());
	KM_TEST_REQUIRED(!global_registry::queryFunction<std::addressof(globalRegistryQueryFunctionTest)>().IsValid());
}

// Not a real test. It just dumps the content of the global registry with all the types used with at least one query(Cvr)Type() call.
KM_TEST("KM/RTTI/System/DumpGlobalRegistry")
{
	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	dumpRegistry(global_registry::get());
}
}
