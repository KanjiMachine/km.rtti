//!
//! @file   UnitTests/System.cc
//! @author KanjiMachine
//! @brief  Unit tests centered around km::rtti::System.
//!

#include "Utils.h"

// KM.RTTI
#include <KM/RTTI/System.h>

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

// Not a real test. It just dumps the content of the global registry with all the types used with at least one query(Cvr)Type() call.
KM_TEST("KM/RTTI/System/DumpGlobalRegistry")
{
  System const rttiSystem;

  dumpRegistry(*this, global_registry::get());
}
}
