//!
//! @file   unit_tests/function.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::Function.
//!

#include "utils.h"

// KM.Common
#include <KM/Traits.h>

// KM.RTTI
#include <km/rtti/default_data.h>
#include <km/rtti/extension_framework.h>
#include <km/rtti/formal_argument.h>
#include <km/rtti/function.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>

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
	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	Function const invalidFunction;
	Function const invalidFunction2 = Function::Invalid();
	KM_TEST_REQUIRED(!invalidFunction.IsValid());
	KM_TEST_REQUIRED(!invalidFunction2.IsValid());
	KM_TEST_REQUIRED(invalidFunction == invalidFunction2);
}

//! @brief Flag used to detect whether testGlobalMethod() has been invoked or not.
bool g_testGlobalMethodInvoked = false;

//! @brief Test global function with void return type and parameters with different types and cvr qualifiers.
void testGlobalMethod(int /*t_myIntParam*/, float& /*t_myFloatReferenceParam*/, char const& /*t_myCharConstReferenceParam*/)
{
	g_testGlobalMethodInvoked = true;
}

//! @brief Test global function (without side effects) with a default value parameter and that returns by value.
//! The use of constexpr should not make any difference.
constexpr int testGlobalFunctionByValue(int t_a, int t_b = 3)
{
	return (2 * t_a) + (4 * t_a * t_b);
}

//! @brief Test global function without parameters that returns by reference.
//! The use of static should not make any difference.
static bool& testGlobalFunctionByReference()
{
	static bool s_value = true;
	return s_value;
}

KM_RTTI_EXTEND_NATIVE_FUNCTION(testGlobalMethod, function)
{
	using namespace std::string_view_literals;

	function.AddData<default_data::Label>("Test global method");
	function.AddData<default_data::Description>("Global method for RTTI unit tests.");

	if (auto argument = function.GetNextFormalArgument("t_myIntParam"sv))
	{
		argument.AddData<default_data::Label>("My int parameter"sv);
	}

	if (auto argument = function.GetNextFormalArgument("t_myFloatReferenceParam"sv))
	{
		argument.AddData<default_data::Label>("My float reference parameter"sv);
	}

	if (auto argument = function.GetNextFormalArgument("t_myCharConstReferenceParam"sv))
	{
		argument.AddData<default_data::Label>("My char const reference parameter"sv);
	}
}

KM_RTTI_EXTEND_NATIVE_FUNCTION(testGlobalFunctionByValue, function)
{
	using namespace std::string_view_literals;

	function.AddData<default_data::Label>("Test global function by value");
	function.AddData<default_data::Description>("Global function for RTTI unit tests.");

	if (auto argument = function.GetNextFormalArgument("t_a"sv))
	{
		argument.AddData<default_data::Label>("First value"sv);
	}

	if (auto argument = function.GetNextFormalArgument("t_b"sv))
	{
		argument.AddData<default_data::Label>("Second value"sv);
		argument.SetDefaultValue(std::in_place_type<int>, 3);
	}
}

KM_RTTI_EXTEND_NATIVE_FUNCTION(testGlobalFunctionByReference, function)
{
	function.AddData<default_data::Label>("Test global function by reference");
	function.AddData<default_data::Description>("Global function for RTTI unit tests.");
}

// Test that reflected global functions can be accessed correctly.
KM_TEST("KM/RTTI/Function/Global")
{
	using namespace std::string_view_literals;

	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	// Global method.
	Function const globalMethod = queryFunction<std::addressof(testGlobalMethod)>();
	KM_TEST_REQUIRED(globalMethod.IsValid());
	// The name of a global function is implementation-defined.
	KM_TEST_REQUIRED(globalMethod.IsGlobal());
	KM_TEST_REQUIRED(globalMethod.IsInvokable());
	KM_TEST_REQUIRED(!globalMethod.IsMember());
	KM_TEST_REQUIRED(!globalMethod.IsStaticMember());
	KM_TEST_REQUIRED(!globalMethod.IsConst());
	KM_TEST_REQUIRED(!globalMethod.GetObjectType().IsValid());
	KM_TEST_REQUIRED(!globalMethod.GetObjectCvType().IsValid());
	KM_TEST_REQUIRED(globalMethod.GetReturnType() == queryCvrType<void>());
	KM_TEST_REQUIRED(globalMethod.GetFormalArgumentsCount() == 3);
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(0).GetName() == "t_myIntParam"sv);
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(0).GetType() == queryCvrType<int>());
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(0).GetDefaultValue().IsEmpty());
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(1).GetName() == "t_myFloatReferenceParam"sv);
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(1).GetType() == queryCvrType<float&>());
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(1).GetDefaultValue().IsEmpty());
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(2).GetName() == "t_myCharConstReferenceParam"sv);
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(2).GetType() == queryCvrType<char const&>());
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(2).GetDefaultValue().IsEmpty());
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(3).GetName().empty());
	KM_TEST_REQUIRED(!globalMethod.GetFormalArgument(3).GetType().IsValid());
	KM_TEST_REQUIRED(globalMethod.GetFormalArgument(3).GetDefaultValue().IsEmpty());

	// Global function returning by value.
	Function const globalFunctionByValue = queryFunction<std::addressof(testGlobalFunctionByValue)>();
	KM_TEST_REQUIRED(globalFunctionByValue.IsValid());
	// The name of a global function is implementation-defined.
	KM_TEST_REQUIRED(globalFunctionByValue.IsGlobal());
	KM_TEST_REQUIRED(globalFunctionByValue.IsInvokable());
	KM_TEST_REQUIRED(!globalFunctionByValue.IsMember());
	KM_TEST_REQUIRED(!globalFunctionByValue.IsStaticMember());
	KM_TEST_REQUIRED(!globalFunctionByValue.IsConst());
	KM_TEST_REQUIRED(!globalFunctionByValue.GetObjectType().IsValid());
	KM_TEST_REQUIRED(!globalFunctionByValue.GetObjectCvType().IsValid());
	KM_TEST_REQUIRED(globalFunctionByValue.GetReturnType() == queryType<int>());
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgumentsCount() == 2);
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(0).GetName() == "t_a"sv);
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(0).GetType() == queryCvrType<int>());
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(0).GetDefaultValue().IsEmpty());
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(1).GetName() == "t_b"sv);
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(1).GetType() == queryCvrType<int>());
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(1).GetDefaultValue().Cast<int const>() != nullptr);
	KM_TEST_REQUIRED(*globalFunctionByValue.GetFormalArgument(1).GetDefaultValue().Cast<int const>() == 3);
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(2).GetName().empty());
	KM_TEST_REQUIRED(!globalFunctionByValue.GetFormalArgument(2).GetType().IsValid());
	KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(2).GetDefaultValue().IsEmpty());

	// Global function returning by reference.
	Function const globalFunctionByReference = queryFunction<std::addressof(testGlobalFunctionByReference)>();
	KM_TEST_REQUIRED(globalFunctionByReference.IsValid());
	// The name of a global function is implementation-defined.
	KM_TEST_REQUIRED(globalFunctionByReference.IsGlobal());
	KM_TEST_REQUIRED(globalFunctionByReference.IsInvokable());
	KM_TEST_REQUIRED(!globalFunctionByReference.IsMember());
	KM_TEST_REQUIRED(!globalFunctionByReference.IsStaticMember());
	KM_TEST_REQUIRED(!globalFunctionByReference.IsConst());
	KM_TEST_REQUIRED(!globalFunctionByReference.GetObjectType().IsValid());
	KM_TEST_REQUIRED(!globalFunctionByReference.GetObjectCvType().IsValid());
	KM_TEST_REQUIRED(globalFunctionByReference.GetReturnType() == queryType<bool&>());
	KM_TEST_REQUIRED(globalFunctionByReference.GetFormalArgumentsCount() == 0);
	KM_TEST_REQUIRED(globalFunctionByReference.GetFormalArgument(0).GetName().empty());
	KM_TEST_REQUIRED(!globalFunctionByReference.GetFormalArgument(0).GetType().IsValid());
	KM_TEST_REQUIRED(globalFunctionByReference.GetFormalArgument(0).GetDefaultValue().IsEmpty());

	// All the functions must be different.
	KM_TEST_REQUIRED(globalFunctionByValue     != globalMethod);
	KM_TEST_REQUIRED(globalFunctionByReference != globalMethod);
	KM_TEST_REQUIRED(globalFunctionByReference != globalFunctionByValue);
}

//! @brief Struct type with member functions for RTTI unit tests.
struct TestFunction
{
	int value = 33;

	//! @brief Reflected non-static non-const method with non-defaulted parameter.
	void SetValue(int t_value)
	{
		value = t_value;
	}

	//! @brief Reflected non-static const function that returns by reference and has no parameters.
	const int& GetValue() const
	{
		return value;
	}

	//! @brief Reflected static function that returns by value and has a parameter with a default value.
	static float Random(bool t_even = false)
	{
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

		if (auto argument = function.GetNextFormalArgument("t_value"sv))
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

	if (auto function = type.AddStaticFunction<&TestFunction::Random>("Random"sv))
	{
		function.AddData<default_data::Label>("Random"sv);
		function.AddData<default_data::Description>("Reflected static function that returns by value and has a parameter with a default value."sv);

		if (auto argument = function.GetNextFormalArgument("t_even"sv))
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

	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	Type const type = queryType<TestFunction>();
	KM_TEST_REQUIRED(type.GetFunctionsCount() == 3);

	// Non-static non-const member.
	Function const memberSetValue = type.GetFunction(0);
	KM_TEST_REQUIRED(memberSetValue.IsValid());
	KM_TEST_REQUIRED(memberSetValue.GetName() == "SetValue"sv);
	KM_TEST_REQUIRED(memberSetValue.IsInvokable());
	KM_TEST_REQUIRED(!memberSetValue.IsGlobal());
	KM_TEST_REQUIRED(memberSetValue.IsMember());
	KM_TEST_REQUIRED(!memberSetValue.IsStaticMember());
	KM_TEST_REQUIRED(!memberSetValue.IsConst());
	KM_TEST_REQUIRED(memberSetValue.GetObjectType() == queryType<TestFunction>());
	KM_TEST_REQUIRED(memberSetValue.GetObjectCvType() == queryCvrType<TestFunction>());
	KM_TEST_REQUIRED(memberSetValue.GetReturnType() == queryCvrType<void>());
	KM_TEST_REQUIRED(memberSetValue.GetFormalArgumentsCount() == 1);
	KM_TEST_REQUIRED(memberSetValue.GetFormalArgument(0).GetName() == "t_value"sv);
	KM_TEST_REQUIRED(memberSetValue.GetFormalArgument(0).GetType() == queryCvrType<int>());
	KM_TEST_REQUIRED(memberSetValue.GetFormalArgument(0).GetDefaultValue().IsEmpty());
	KM_TEST_REQUIRED(memberSetValue.GetFormalArgument(1).GetName().empty());
	KM_TEST_REQUIRED(!memberSetValue.GetFormalArgument(1).GetType().IsValid());
	KM_TEST_REQUIRED(memberSetValue.GetFormalArgument(1).GetDefaultValue().IsEmpty());

	// Non-static const member.
	Function const memberGetValue = type.GetFunction(1);
	KM_TEST_REQUIRED(memberGetValue.IsValid());
	KM_TEST_REQUIRED(memberGetValue.GetName() == "GetValue"sv);
	KM_TEST_REQUIRED(memberGetValue.IsInvokable());
	KM_TEST_REQUIRED(!memberGetValue.IsGlobal());
	KM_TEST_REQUIRED(memberGetValue.IsMember());
	KM_TEST_REQUIRED(!memberGetValue.IsStaticMember());
	KM_TEST_REQUIRED(memberGetValue.IsConst());
	KM_TEST_REQUIRED(memberGetValue.GetObjectType() == queryType<TestFunction>());
	KM_TEST_REQUIRED(memberGetValue.GetObjectCvType() == queryCvrType<TestFunction const>());
	KM_TEST_REQUIRED(memberGetValue.GetReturnType() == queryCvrType<int const&>());
	KM_TEST_REQUIRED(memberGetValue.GetFormalArgumentsCount() == 0);
	KM_TEST_REQUIRED(memberGetValue.GetFormalArgument(0).GetName().empty());
	KM_TEST_REQUIRED(!memberGetValue.GetFormalArgument(0).GetType().IsValid());
	KM_TEST_REQUIRED(memberGetValue.GetFormalArgument(0).GetDefaultValue().IsEmpty());

	// Static member.
	Function const memberRandom = type.GetFunction(2);
	KM_TEST_REQUIRED(memberRandom.IsValid());
	KM_TEST_REQUIRED(memberRandom.GetName() == "Random"sv);
	KM_TEST_REQUIRED(memberRandom.IsInvokable());
	KM_TEST_REQUIRED(!memberRandom.IsGlobal());
	KM_TEST_REQUIRED(memberRandom.IsMember());
	KM_TEST_REQUIRED(memberRandom.IsStaticMember());
	KM_TEST_REQUIRED(!memberRandom.IsConst());
	KM_TEST_REQUIRED(memberRandom.GetObjectType() == queryType<TestFunction>());
	KM_TEST_REQUIRED(memberRandom.GetObjectCvType() == queryCvrType<TestFunction>());
	KM_TEST_REQUIRED(memberRandom.GetReturnType() == queryCvrType<float>());
	KM_TEST_REQUIRED(memberRandom.GetFormalArgumentsCount() == 1);
	KM_TEST_REQUIRED(memberRandom.GetFormalArgument(0).GetName() == "t_even"sv);
	KM_TEST_REQUIRED(memberRandom.GetFormalArgument(0).GetType() == queryCvrType<bool>());
	KM_TEST_REQUIRED(memberRandom.GetFormalArgument(0).GetDefaultValue().Cast<bool const>() != nullptr);
	KM_TEST_REQUIRED(*memberRandom.GetFormalArgument(0).GetDefaultValue().Cast<bool const>() == false);
	KM_TEST_REQUIRED(memberRandom.GetFormalArgument(1).GetName().empty());
	KM_TEST_REQUIRED(!memberRandom.GetFormalArgument(1).GetType().IsValid());
	KM_TEST_REQUIRED(memberRandom.GetFormalArgument(1).GetDefaultValue().IsEmpty());

	// No other functions.
	KM_TEST_REQUIRED(!type.GetFunction(3).IsValid());

	// All the functions must be different.
	KM_TEST_REQUIRED(memberGetValue != memberSetValue);
	KM_TEST_REQUIRED(memberRandom   != memberSetValue);
	KM_TEST_REQUIRED(memberRandom   != memberGetValue);
}

// Test that invokable functions can be invoked with the correct parameters.
KM_TEST("KM/RTTI/Function/Invoke")
{
	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	{
		// Global method.
		Function const globalMethod = queryFunction<std::addressof(testGlobalMethod)>();
		KM_TEST_REQUIRED(globalMethod.IsInvokable());

		Object const arguments[] = { Object::MakeCopy<int>(1), Object::MakeCopy<float>(3.14f), Object::MakeCopy<char const>('c') };
		g_testGlobalMethodInvoked = false;
		std::optional<Object> const result = globalMethod.Invoke(arguments);

		KM_TEST_REQUIRED(result.has_value());
		// Methods with void return type return an empty object on success.
		KM_TEST_REQUIRED(result.value().IsEmpty());
		// Verify the side effect.
		KM_TEST_REQUIRED(g_testGlobalMethodInvoked);
	}

	{
		// Global function returning by value.
		Function const globalFunctionByValue = queryFunction<std::addressof(testGlobalFunctionByValue)>();
		KM_TEST_REQUIRED(globalFunctionByValue.IsInvokable());

		constexpr int params[] = { 3, 8 };
		Object const arguments[] = { Object::MakeCopy(params[0]), Object::MakeCopy(params[1]) };
		std::optional<Object> const result = globalFunctionByValue.Invoke(arguments);

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<int>());
		KM_TEST_REQUIRED(*result.value().Cast<int const>() == testGlobalFunctionByValue(params[0], params[1]));
	}

	{
		// Global function returning by reference.
		Function const globalFunctionByReference = queryFunction<std::addressof(testGlobalFunctionByReference)>();
		KM_TEST_REQUIRED(globalFunctionByReference.IsInvokable());

		std::optional<Object> const result = globalFunctionByReference.Invoke({});

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<bool&>());
		KM_TEST_REQUIRED(result.value().Cast<bool>() == std::addressof(testGlobalFunctionByReference()));
	}

	// Type with member functions.
	Type const type = queryType<TestFunction>();
	Object const thisObject = Object::MakeDefault<TestFunction>();
	KM_TEST_REQUIRED(!thisObject.IsEmpty());
	TestFunction* pThisObject = thisObject.Cast<TestFunction>();
	KM_TEST_REQUIRED(pThisObject != nullptr);

	{
		// Non-static non-const member method.
		Function const memberSetValue = type.GetFunction(0);
		KM_TEST_REQUIRED(memberSetValue.IsInvokable());

		constexpr int params[] = { 2 };
		Object const arguments[] = { Object::MakeCopy(params[0]) };
		pThisObject->value = 5;
		std::optional<Object> const result = memberSetValue.Invoke(thisObject, arguments);

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().IsEmpty());
		// Verify the side effect.
		KM_TEST_REQUIRED(pThisObject->value == params[0]);
	}

	{
		// Non-static const member function.
		Function const memberGetValue = type.GetFunction(1);
		KM_TEST_REQUIRED(memberGetValue.IsInvokable());

		pThisObject->value = 77;
		std::optional<Object> const result = memberGetValue.Invoke(thisObject, {});

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<const int&>());
		KM_TEST_REQUIRED(result.value().Cast<int const>() == &pThisObject->value);
	}

	{
		// Static member.
		Function const memberRandom = type.GetFunction(2);
		KM_TEST_REQUIRED(memberRandom.IsInvokable());

		constexpr bool params[] = { true };
		Object const arguments[] = { Object::MakeCopy(params[0]) };
		// Static methods can be invoked without an object.
		std::optional<Object> const result = memberRandom.Invoke(arguments);

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<float>());
		KM_TEST_REQUIRED(*result.value().Cast<float const>() == TestFunction::Random(params[0]));
	}
}

// Test that global and static member functions can be invoked regardless of whether a 'this' object is provided or not.
KM_TEST("KM/RTTI/Function/InvokeStaticGlobalWithThis")
{
	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	{
		// Global method.
		Function const globalMethod = queryFunction<std::addressof(testGlobalMethod)>();
		KM_TEST_REQUIRED(globalMethod.IsInvokable());

		Object const arguments[] = { Object::MakeCopy<int>(2), Object::MakeCopy<float>(7.15f), Object::MakeCopy<char const>('d') };
		g_testGlobalMethodInvoked = false;
		// Invoke with a 'this' object as argument.
		std::optional<Object> const result = globalMethod.Invoke({}, arguments);

		KM_TEST_REQUIRED(result.has_value());
		// Methods with void return type return an empty object on success.
		KM_TEST_REQUIRED(result.value().IsEmpty());
		// Verify the side effect.
		KM_TEST_REQUIRED(g_testGlobalMethodInvoked);
	}

	{
		// Global function returning by value.
		Function const globalFunctionByValue = queryFunction<std::addressof(testGlobalFunctionByValue)>();
		KM_TEST_REQUIRED(globalFunctionByValue.IsInvokable());

		constexpr int params[] = { 7, 2 };
		Object const arguments[] = { Object::MakeCopy(params[0]), Object::MakeCopy(params[1]) };
		// Invoke with a 'this' object as argument.
		std::optional<Object> const result = globalFunctionByValue.Invoke({}, arguments);

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<int>());
		KM_TEST_REQUIRED(*result.value().Cast<int const>() == testGlobalFunctionByValue(params[0], params[1]));
	}

	{
		// Global function returning by reference.
		Function const globalFunctionByReference = queryFunction<std::addressof(testGlobalFunctionByReference)>();
		KM_TEST_REQUIRED(globalFunctionByReference.IsInvokable());

		// Invoke with a 'this' object as argument.
		std::optional<Object> const result = globalFunctionByReference.Invoke({}, {});

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<bool&>());
		KM_TEST_REQUIRED(result.value().Cast<bool>() == std::addressof(testGlobalFunctionByReference()));
	}

	{
		// Static member.
		Function const memberRandom = queryType<TestFunction>().GetFunction(2);
		KM_TEST_REQUIRED(memberRandom.IsInvokable());

		constexpr bool params[] = { false };
		Object const arguments[] = { Object::MakeCopy(params[0]) };
		// Invoke with a 'this' object as argument.
		std::optional<Object> const result = memberRandom.Invoke({}, arguments);

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<float>());
		KM_TEST_REQUIRED(*result.value().Cast<float const>() == TestFunction::Random(params[0]));
	}
}

// Test that functions invoked with the wrong arguments (wrong number or type, including 'this') return an empty optional.
KM_TEST("KM/RTTI/Function/InvokeWrongArguments")
{
	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	{
		// Less arguments (including default arguments).
		Function const globalMethod = queryFunction<std::addressof(testGlobalMethod)>();
		KM_TEST_REQUIRED(globalMethod.IsInvokable());

		Object const arguments[] = { Object::MakeCopy<int>(3), Object::MakeCopy<float>(0.f) };
		g_testGlobalMethodInvoked = false;
		std::optional<Object> const result = globalMethod.Invoke(arguments);
		KM_TEST_REQUIRED(!result.has_value());
	}

	{
		// More arguments.
		Function const globalFunctionByReference = queryFunction<std::addressof(testGlobalFunctionByReference)>();
		KM_TEST_REQUIRED(globalFunctionByReference.IsInvokable());

		Object const arguments[] = { Object::MakeCopy<signed short>(1000) };
		std::optional<Object> const result = globalFunctionByReference.Invoke(arguments);
		KM_TEST_REQUIRED(!result.has_value());
	}

	{
		// Arguments with wrong type.
		Function const globalFunctionByValue = queryFunction<std::addressof(testGlobalFunctionByValue)>();
		KM_TEST_REQUIRED(globalFunctionByValue.IsInvokable());

		Object const arguments[] = { Object::MakeCopy<float>(4.f), Object::MakeCopy<int>(17) };
		std::optional<Object> const result = globalFunctionByValue.Invoke(arguments);
		KM_TEST_REQUIRED(!result.has_value());
	}

	{
		// Empty or no 'this' at all for non-static member method.
		Function const memberSetValue = queryType<TestFunction>().GetFunction(0);
		KM_TEST_REQUIRED(memberSetValue.IsInvokable());

		constexpr int params[] = { 999 };
		Object const arguments[] = { Object::MakeCopy(params[0]) };

		{
			// Empty 'this'.
			std::optional<Object> const result = memberSetValue.Invoke({}, arguments);
			KM_TEST_REQUIRED(!result.has_value());
		}

		{
			// No 'this' at all.
			std::optional<Object> const result = memberSetValue.Invoke(arguments);
			KM_TEST_REQUIRED(!result.has_value());
		}
	}

	{
		// Wrong type of 'this' for non-static member function.
		Function const memberGetValue = queryType<TestFunction>().GetFunction(1);
		KM_TEST_REQUIRED(memberGetValue.IsInvokable());

		Object const thisObject = Object::MakeDefault<int>();
		std::optional<Object> const result = memberGetValue.Invoke(thisObject, {});
		KM_TEST_REQUIRED(!result.has_value());
	}
}
// Test that functions can be invoked with less actual arguments than their formal ones if they provide default values for the missing arguments.
KM_TEST("KM/RTTI/Function/InvokeDefaultArguments")
{
	ScopedAssertHandler const assertHandler;
	System const rttiSystem;

	{
		Function const globalFunctionByValue = queryFunction<std::addressof(testGlobalFunctionByValue)>();
		KM_TEST_REQUIRED(globalFunctionByValue.IsInvokable());
		// Sanity check to make sure the default value stored in the function's info is correct.
		KM_TEST_REQUIRED(globalFunctionByValue.GetFormalArgument(1).GetDefaultValue().Cast<int const>() != nullptr);
		KM_TEST_REQUIRED(testGlobalFunctionByValue(8) == testGlobalFunctionByValue(8, *globalFunctionByValue.GetFormalArgument(1).GetDefaultValue().Cast<int const>()));

		constexpr int params[] = { 17 };
		Object const arguments[] = { Object::MakeCopy<int>(params[0]) };
		std::optional<Object> const result = globalFunctionByValue.Invoke(arguments);

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<int>());
		KM_TEST_REQUIRED(*result.value().Cast<int const>() == testGlobalFunctionByValue(params[0]));
	}

	{
		// Static member.
		Function const memberRandom = queryType<TestFunction>().GetFunction(2);
		KM_TEST_REQUIRED(memberRandom.IsInvokable());
		// Sanity check to make sure the default value stored in the function's info is correct.
		KM_TEST_REQUIRED(memberRandom.GetFormalArgument(0).GetDefaultValue().Cast<bool const>() != nullptr);
		KM_TEST_REQUIRED(TestFunction::Random() == TestFunction::Random(*memberRandom.GetFormalArgument(0).GetDefaultValue().Cast<bool const>()));

		// Static methods can be invoked without an object.
		std::optional<Object> const result = memberRandom.Invoke({});

		KM_TEST_REQUIRED(result.has_value());
		KM_TEST_REQUIRED(result.value().GetCvrType() == queryCvrType<float>());
		KM_TEST_REQUIRED(*result.value().Cast<float const>() == TestFunction::Random());
	}
}
}
