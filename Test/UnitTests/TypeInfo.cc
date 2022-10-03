//!
//! @file   UnitTests/TypeInfo.cc
//! @author KanjiMachine
//! @brief  Unit tests centered around km::rtti::info::TypeInfo.
//!

#include "Utils.h"

// KM.Common
#include <KM/Span.h>

// KM.RTTI
#include <KM/RTTI/Info/TypeInfo.h>
#include <KM/RTTI/System.h>
#include <KM/RTTI/Type.h>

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
  System const rttiSystem;
  size_t const typesCount = global_registry::getTypes().size();

  Type type;

  {
    info::TypeInfo typeInfo(info::TypeInfo::ECategory::Void);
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
  System const rttiSystem;
  size_t const typesCount = global_registry::getTypes().size();

  auto pTypeInfo = info::TypeInfoPointer(std::in_place, info::TypeInfo::ECategory::Void);
  Type const type(pTypeInfo.Get());

  {
    Span<Type const> const span = global_registry::getTypes();
    // There should be one more type.
    KM_TEST_REQUIRED(span.size() == (typesCount + 1));
    // The type must be somewhere in the global registry.
    KM_TEST_REQUIRED(isInContainer(span, type));
  }

  pTypeInfo.Reset();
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
