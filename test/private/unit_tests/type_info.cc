//!
//! @file   unit_tests/type_info.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::info::TypeInfo.
//!

#include "utils.h"

// KM.Common
#include <KM/Span.h>

// KM.RTTI
#include <km/rtti/info/type_info.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>

// KM.Test
#include <KM/Test/TestFramework.h>

// C++
#include <memory>

namespace km::rtti::test
{
using namespace km::test;

// Test if TypeInfo objects created on the stack after the System object are successfully registered in the global registry.
// Also check that, when the TypeInfo object is destroyed, it is correctly removed from the global registry.
KM_TEST("KM/RTTI/TypeInfo/Stack")
{
	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	size_t const typesCount = global_registry::getTypes().size();

	Type type;

	{
		info::TypeInfo typeInfo(info::ETypeCategory::Void);
		type = Type(std::addressof(typeInfo));

		{
			Span<Type const> const span = global_registry::getTypes();
			// There should be one more type.
			KM_TEST_REQUIRED(span.size() == (typesCount + 1));
			// The type must be somewhere in the global registry.
			KM_TEST_REQUIRED(isInContainer(span, type));
		}
	}

	// type's pointer is now stale, but we can still use it as long as it's never dereferenced.
	// Comparing two Type objects for equality doesn't dereference the pointer.

	{
		Span<Type const> const span = global_registry::getTypes();
		// The type should be gone now.
		KM_TEST_REQUIRED(span.size() == typesCount);
		KM_TEST_REQUIRED(!isInContainer(span, type));
	}
}

// Same as TypeInfo/Stack, but the TypeInfo object is created on the heap instead.
KM_TEST("KM/RTTI/TypeInfo/Heap")
{
	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	size_t const typesCount = global_registry::getTypes().size();

	auto pTypeInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::Void);
	Type const type(pTypeInfo.get());

	{
		Span<Type const> const span = global_registry::getTypes();
		// There should be one more type.
		KM_TEST_REQUIRED(span.size() == (typesCount + 1));
		// The type must be somewhere in the global registry.
		KM_TEST_REQUIRED(isInContainer(span, type));
	}

	pTypeInfo.reset();
	// type's pointer is now stale, but we can still use it as long as it's never dereferenced.
	// Comparing two Type objects for equality doesn't dereference the pointer.

	{
		Span<Type const> const span = global_registry::getTypes();
		// The type should be gone now.
		KM_TEST_REQUIRED(span.size() == typesCount);
		KM_TEST_REQUIRED(!isInContainer(span, type));
	}
}
}
