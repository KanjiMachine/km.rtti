//!
//! @file   UnitTests.cc
//! @author KanjiMachine
//! @brief  Unit tests for KM.RTTI.
//!

// KM.Common
#include <KM/Traits.h>

// KM.RTTI
#include <KM/RTTI/DefaultData.h>
#include <KM/RTTI/ExtensionFramework.h>
#include <KM/RTTI/Function.h>
#include <KM/RTTI/Object.h>
#include <KM/RTTI/System.h>
#include <KM/RTTI/Type.h>

// KM.Test
#include <KM/Test/TestFramework.h>

// C++
#include <memory>
#include <type_traits>

namespace km::rtti::test
{
using namespace km::test;

// Test the IsValid() and Invalid() methods of Function.
KM_TEST("KM/RTTI/Function/Invalid")
{
  System const rttiSystem;

  Function const invalidFunction;
  Function const invalidFunction2 = Function::Invalid();
  KM_TEST_REQUIRED(!invalidFunction.IsValid());
  KM_TEST_REQUIRED(!invalidFunction2.IsValid());
  KM_TEST_REQUIRED(invalidFunction == invalidFunction2);
}

//! @brief Flag used to detect whether testGlobalMethod() has been invoked or not.
bool testGlobalMethodInvoked = false;

//! @brief Test global function with void return type and parameters with different types and cvr qualifiers.
void testGlobalMethod(int /*t_myIntParam*/, float& /*t_myFloatReferenceParam*/, char const& /*t_myCharConstReferenceParam*/)
{
  testGlobalMethodInvoked = true;
}

//! @brief Flag used to detect whether testGlobalFunctionByValue() has been invoked or not.
bool testGlobalFunctionByValueInvoked = false;

//! @brief Test global function without parameters that returns by value.
//! The use of static should not make any difference.
static bool testGlobalFunctionByValue()
{
  testGlobalFunctionByValueInvoked = true;
  return true;
}

//! @brief Flag used to detect whether testGlobalFunctionByReference() has been invoked or not.
bool testGlobalFunctionByReferenceInvoked = false;

//! @brief Test global function without parameters that returns by reference.
bool& testGlobalFunctionByReference()
{
  testGlobalFunctionByReferenceInvoked = true;
  return testGlobalFunctionByReferenceInvoked;
}

KM_RTTI_EXTEND_NATIVE_FUNCTION(testGlobalMethod, function)
{
  using namespace std::string_view_literals;

  function.AddData<default_data::Label>("Test global method");
  function.AddData<default_data::Description>("Global method for RTTI unit tests.");

  if (auto argument = function.AddFormalArgument("t_myIntParam"sv))
  {
    argument.AddData<default_data::Label>("My int parameter"sv);
  }

  if (auto argument = function.AddFormalArgument("t_myFloatReferenceParam"sv))
  {
    argument.AddData<default_data::Label>("My float reference parameter"sv);
  }

  if (auto argument = function.AddFormalArgument("t_myCharConstReferenceParam"sv))
  {
    argument.AddData<default_data::Label>("My char const reference parameter"sv);
  }
}

KM_RTTI_EXTEND_NATIVE_FUNCTION(testGlobalFunctionByValue, function)
{
  using namespace std::string_view_literals;

  function.AddData<default_data::Label>("Test global function by value");
  function.AddData<default_data::Description>("Global function for RTTI unit tests.");
}

KM_RTTI_EXTEND_NATIVE_FUNCTION(testGlobalFunctionByReference, function)
{
  using namespace std::string_view_literals;

  function.AddData<default_data::Label>("Test global function by reference");
  function.AddData<default_data::Description>("Global function for RTTI unit tests.");
}

// Test that reflected global functions can be accessed correctly.
KM_TEST("KM/RTTI/Function/Global")
{
  System const rttiSystem;

  // Global method (return type is void).
  Function const globalMethod = queryFunction<std::addressof(testGlobalMethod)>();
  KM_TEST_REQUIRED(globalMethod.IsValid());
  // The name of a global function is implementation-defined.
  KM_TEST_REQUIRED(globalMethod.GetType() == queryType<decltype(testGlobalMethod)>());
  KM_TEST_REQUIRED(!globalMethod.GetObjectType().IsValid());
  KM_TEST_REQUIRED(!globalMethod.GetObjectCvrType().IsValid());
  KM_TEST_REQUIRED(globalMethod.IsGlobal());
  KM_TEST_REQUIRED(globalMethod.IsInvokable());
  KM_TEST_REQUIRED(!globalMethod.IsMember());
  KM_TEST_REQUIRED(!globalMethod.IsStaticMember());
  KM_TEST_REQUIRED(!globalMethod.IsConst());

  // Global function returning by value.
  Function const globalFunctionByValue = queryFunction<std::addressof(testGlobalFunctionByValue)>();
  KM_TEST_REQUIRED(globalFunctionByValue.IsValid());
  // The name of a global function is implementation-defined.
  KM_TEST_REQUIRED(globalFunctionByValue.GetType() == queryType<decltype(testGlobalFunctionByValue)>());
  KM_TEST_REQUIRED(!globalFunctionByValue.GetObjectType().IsValid());
  KM_TEST_REQUIRED(!globalFunctionByValue.GetObjectCvrType().IsValid());
  KM_TEST_REQUIRED(globalFunctionByValue.IsGlobal());
  KM_TEST_REQUIRED(globalFunctionByValue.IsInvokable());
  KM_TEST_REQUIRED(!globalFunctionByValue.IsMember());
  KM_TEST_REQUIRED(!globalFunctionByValue.IsStaticMember());
  KM_TEST_REQUIRED(!globalFunctionByValue.IsConst());

  // Global function returning by reference.
  Function const globalFunctionByReference = queryFunction<std::addressof(testGlobalFunctionByReference)>();
  KM_TEST_REQUIRED(globalFunctionByReference.IsValid());
  // The name of a global function is implementation-defined.
  KM_TEST_REQUIRED(globalFunctionByReference.GetType() == queryType<decltype(testGlobalFunctionByReference)>());
  KM_TEST_REQUIRED(!globalFunctionByReference.GetObjectType().IsValid());
  KM_TEST_REQUIRED(!globalFunctionByReference.GetObjectCvrType().IsValid());
  KM_TEST_REQUIRED(globalFunctionByReference.IsGlobal());
  KM_TEST_REQUIRED(globalFunctionByReference.IsInvokable());
  KM_TEST_REQUIRED(!globalFunctionByReference.IsMember());
  KM_TEST_REQUIRED(!globalFunctionByReference.IsStaticMember());
  KM_TEST_REQUIRED(!globalFunctionByReference.IsConst());

  // All the functions must be different.
  KM_TEST_REQUIRED(globalFunctionByValue     != globalMethod);
  KM_TEST_REQUIRED(globalFunctionByReference != globalMethod);
  KM_TEST_REQUIRED(globalFunctionByReference != globalFunctionByValue);
}

//! @brief Struct type with member functions for RTTI unit tests.
struct TestFunction
{
  int value = 33;

  //! @brief Flag used to detect whether SetValue() has been invoked or not.
  inline static bool s_setValueInvoked = false;

  //! @brief Reflected non-static non-const method with non-defaulted parameter.
  void SetValue(int t_value)
  {
    s_setValueInvoked = true;
    value = t_value;
  }

  //! @brief Flag used to detect whether GetValue() has been invoked or not.
  inline static bool s_getValueInvoked = false;

  //! @brief Reflected non-static const function that returns by reference and has no parameters.
  const int& GetValue() const
  {
    s_getValueInvoked = true;
    return value;
  }

  //! @brief Flag used to detect whether Random() has been invoked or not.
  inline static bool s_randomInvoked = false;

  //! @brief Reflected static function that returns by value and has a parameter with a default value.
  static float Random(bool t_even = false)
  {
    s_randomInvoked = true;
    return t_even ? 42 : 3;
  }
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestFunction, type)
{
  using namespace std::string_view_literals;

  type.AddData<default_data::Label>("Function Test"sv);
  type.AddData<default_data::Description>("Test struct used for RTTI Function unit tests."sv);

  if (auto function = type.AddFunction<&TestFunction::SetValue>("SetValue"sv))
  {
    function.AddData<default_data::Label>("Set Value"sv);
    function.AddData<default_data::Description>("Reflected non-static non-const method with non-defaulted parameter."sv);

    if (auto argument = function.AddFormalArgument("t_value"sv))
    {
      argument.AddData<default_data::Label>("Value"sv);
      argument.AddData<default_data::Description>("The new value."sv);
    }
  }

  if (auto function = type.AddFunction<&TestFunction::GetValue>("GetValue"sv))
  {
    function.AddData<default_data::Label>("Get Value"sv);
    function.AddData<default_data::Description>("Reflected non-static const function that returns by reference and has no parameters."sv);
  }

  if (auto function = type.AddFunction<&TestFunction::Random>("Random"sv))
  {
    function.AddData<default_data::Label>("Random"sv);
    function.AddData<default_data::Description>("Reflected static function that returns by value and has a parameter with a default value."sv);

    if (auto argument = function.AddFormalArgument("t_even"sv))
    {
      argument.AddData<default_data::Label>("Even?"sv);
      argument.AddData<default_data::Description>("Whether the random number should be even or not."sv);
      argument.SetDefaultValue(std::in_place_type<bool>, false);
    }
  }
}

// Test that member functions are reflected correctly.
KM_TEST("KM/RTTI/Function/Member")
{
  using namespace std::string_view_literals;

  System const rttiSystem;

  Type const type = queryType<TestFunction>();
  KM_TEST_REQUIRED(type.GetFunctionsCount() == 3);

  // Non-static non-const member.
  using Traits_SetValue = traits::MemberFunctionPointerTraits<decltype(&TestFunction::SetValue)>;
  Function const setValue = type.GetFunction(0);
  KM_TEST_REQUIRED(setValue.IsValid());
  KM_TEST_REQUIRED(setValue.GetName() == "SetValue"sv);
  KM_TEST_REQUIRED(setValue.GetType() == queryType<typename Traits_SetValue::FunctionType>());
  KM_TEST_REQUIRED(setValue.GetObjectType() == queryType<typename Traits_SetValue::ObjectType>());
  KM_TEST_REQUIRED(setValue.GetObjectCvrType() == queryCvrType<typename Traits_SetValue::ObjectCvrType>());
  KM_TEST_REQUIRED(!setValue.IsGlobal());
  KM_TEST_REQUIRED(setValue.IsMember());
  KM_TEST_REQUIRED(!setValue.IsStaticMember());
  KM_TEST_REQUIRED(!setValue.IsConst());

  // Non-static const member.
  using Traits_GetValue = traits::MemberFunctionPointerTraits<decltype(&TestFunction::GetValue)>;
  Function const getValue = type.GetFunction(1);
  KM_TEST_REQUIRED(getValue.IsValid());
  KM_TEST_REQUIRED(getValue.GetName() == "GetValue"sv);
  KM_TEST_REQUIRED(getValue.GetType() == queryType<typename Traits_GetValue::FunctionType>());
  KM_TEST_REQUIRED(getValue.GetObjectType() == queryType<typename Traits_GetValue::ObjectType>());
  KM_TEST_REQUIRED(getValue.GetObjectCvrType() == queryType<typename Traits_GetValue::ObjectCvrType>());
  KM_TEST_REQUIRED(!getValue.IsGlobal());
  KM_TEST_REQUIRED(getValue.IsMember());
  KM_TEST_REQUIRED(!getValue.IsStaticMember());
  KM_TEST_REQUIRED(getValue.IsConst());

  // Static member.
  using Traits_Random = traits::FunctionTraits<decltype(&TestFunction::Random)>;
  Function const random = type.GetFunction(2);
  KM_TEST_REQUIRED(random.IsValid());
  KM_TEST_REQUIRED(random.GetName() == "Random"sv);
  KM_TEST_REQUIRED(random.GetType() == queryType<typename Traits_Random::FunctionType>());
  KM_TEST_REQUIRED(random.GetObjectType() == queryType<TestFunction>());
  KM_TEST_REQUIRED(random.GetObjectCvrType() == queryCvrType<TestFunction>());
  KM_TEST_REQUIRED(!random.IsGlobal());
  KM_TEST_REQUIRED(random.IsMember());
  KM_TEST_REQUIRED(random.IsStaticMember());
  KM_TEST_REQUIRED(!random.IsConst());

  // No other functions.
  KM_TEST_REQUIRED(!type.GetFunction(3).IsValid());

  // All the functions must be different.
  KM_TEST_REQUIRED(getValue != setValue);
  KM_TEST_REQUIRED(random   != setValue);
  KM_TEST_REQUIRED(random   != getValue);
}

// @todo Test for Function::Invoke().
}
