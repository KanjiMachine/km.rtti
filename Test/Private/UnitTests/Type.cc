//!
//! @file   UnitTests/Type.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::Type.
//!

#include "Utils.h"

// KM.Common
#include <KM/Span.h>
#include <KM/SpanUtils.h>
#include <KM/Traits.h>

// KM.RTTI
#include <KM/RTTI/DefaultData.h>
#include <KM/RTTI/ExtensionFramework.h>
#include <KM/RTTI/Object.h>
#include <KM/RTTI/System.h>
#include <KM/RTTI/Type.h>

// KM.Test
#include <KM/Test/TestFramework.h>

namespace km::rtti::test
{
using namespace km::test;

// Test the IsValid() and Invalid() methods of Type.
KM_TEST("KM/RTTI/Type/Invalid")
{
  System const rttiSystem;

  Type const invalidType;
  Type const invalidType2 = Type::Invalid();
  KM_TEST_REQUIRED(!invalidType.IsValid());
  KM_TEST_REQUIRED(!invalidType2.IsValid());
  KM_TEST_REQUIRED(invalidType == invalidType2);
}

// Test that the Type object returned by queryType() is valid.
// Also check that the type is in the global registry.
KM_TEST("KM/RTTI/Type/QueryType")
{
  System const rttiSystem;

  Type const voidType = queryType<void>();
  KM_TEST_REQUIRED(voidType.IsValid());
  KM_TEST_REQUIRED(voidType != Type::Invalid());

  // The type must be in the global registry.
  KM_TEST_REQUIRED(isInContainer(global_registry::getTypes(), voidType));
}

// Test that multiple calls to queryType() with the same type return equivalent Type objects.
KM_TEST("KM/RTTI/Type/QuerySame")
{
  System const rttiSystem;

  Type const intType1 = queryType<int>();
  Type const intType2 = queryType<int>();
  KM_TEST_REQUIRED(intType1.IsValid());
  KM_TEST_REQUIRED(intType2.IsValid());
  KM_TEST_REQUIRED(intType1 == intType2);
}

//! @brief Enum type for RTTI unit tests.
enum class TestEnum : uint16_t {};

//! @brief Class/struct type for RTTI unit tests.
struct TestStruct {};

// Test that multiple calls to queryType() with different types return different Type objects.
KM_TEST("KM/RTTI/Type/QueryDifferent")
{
  System const rttiSystem;

  Type const voidType = queryType<void>();
  Type const charType = queryType<char>();
  Type const charPointerType = queryType<char*>();
  Type const floatType = queryType<float>();
  Type const testEnumType = queryType<TestEnum>();
  Type const testStructType = queryType<TestStruct>();

  KM_TEST_REQUIRED(voidType.IsValid());
  KM_TEST_REQUIRED(charType.IsValid());
  KM_TEST_REQUIRED(charPointerType.IsValid());
  KM_TEST_REQUIRED(floatType.IsValid());
  KM_TEST_REQUIRED(testEnumType.IsValid());
  KM_TEST_REQUIRED(testStructType.IsValid());

  KM_TEST_REQUIRED(voidType != charType);
  KM_TEST_REQUIRED(voidType != charPointerType);
  KM_TEST_REQUIRED(voidType != floatType);
  KM_TEST_REQUIRED(voidType != testEnumType);
  KM_TEST_REQUIRED(voidType != testStructType);

  KM_TEST_REQUIRED(charType != charPointerType);
  KM_TEST_REQUIRED(charType != floatType);
  KM_TEST_REQUIRED(charType != testEnumType);
  KM_TEST_REQUIRED(charType != testStructType);

  KM_TEST_REQUIRED(charPointerType != floatType);
  KM_TEST_REQUIRED(charPointerType != testEnumType);
  KM_TEST_REQUIRED(charPointerType != testStructType);

  KM_TEST_REQUIRED(floatType != testEnumType);
  KM_TEST_REQUIRED(floatType != testStructType);

  KM_TEST_REQUIRED(testEnumType != testStructType);
}

// Test that proper type decay applies to queryType().
// That is, cvr qualifiers don't matter and arrays decay to pointers.
KM_TEST("KM/RTTI/Type/QueryDecay")
{
  System const rttiSystem;

  Type const intType = queryType<int>();
  Type const intConstType = queryType<int const>();
  Type const intVolatileType = queryType<int volatile>();
  Type const intConstVolatileType = queryType<int const volatile>();

  Type const intLReferenceType = queryType<int&>();
  Type const intConstLReferenceType = queryType<int const&>();
  Type const intVolatileLReferenceType = queryType<int volatile&>();
  Type const intConstVolatileLReferenceType = queryType<int const volatile&>();

  Type const intRReferenceType = queryType<int&&>();
  Type const intConstRReferenceType = queryType<int const&&>();
  Type const intVolatileRReferenceType = queryType<int volatile&&>();
  Type const intConstVolatileRReferenceType = queryType<int const volatile&&>();

  Type const intPointerType = queryType<int*>();
  Type const intArrayUnboundType = queryType<int[]>();
  Type const intArray4Type = queryType<int[4]>();

  Type const intConstPointerType = queryType<int const*>();
  Type const intConstArrayUnboundType = queryType<int const []>();
  Type const intConstArray7Type = queryType<int const [7]>();

  Type const intVolatilePointerType = queryType<int volatile*>();
  Type const intVolatileArrayUnboundType = queryType<int volatile[]>();
  Type const intVolatileArray3Type = queryType<int volatile[3]>();

  Type const intConstVolatilePointerType = queryType<int const volatile*>();
  Type const intConstVolatileArrayUnboundType = queryType<int const volatile[]>();
  Type const intConstVolatileArray2Type = queryType<int const volatile[2]>();

  KM_TEST_REQUIRED(intType.IsValid());
  KM_TEST_REQUIRED(intConstType.IsValid());
  KM_TEST_REQUIRED(intVolatileType.IsValid());
  KM_TEST_REQUIRED(intConstVolatileType.IsValid());

  KM_TEST_REQUIRED(intLReferenceType.IsValid());
  KM_TEST_REQUIRED(intConstLReferenceType.IsValid());
  KM_TEST_REQUIRED(intVolatileLReferenceType.IsValid());
  KM_TEST_REQUIRED(intConstVolatileLReferenceType.IsValid());

  KM_TEST_REQUIRED(intRReferenceType.IsValid());
  KM_TEST_REQUIRED(intConstRReferenceType.IsValid());
  KM_TEST_REQUIRED(intVolatileRReferenceType.IsValid());
  KM_TEST_REQUIRED(intConstVolatileRReferenceType.IsValid());

  KM_TEST_REQUIRED(intPointerType.IsValid());
  KM_TEST_REQUIRED(intArrayUnboundType.IsValid());
  KM_TEST_REQUIRED(intArray4Type.IsValid());

  KM_TEST_REQUIRED(intConstPointerType.IsValid());
  KM_TEST_REQUIRED(intConstArrayUnboundType.IsValid());
  KM_TEST_REQUIRED(intConstArray7Type.IsValid());

  KM_TEST_REQUIRED(intVolatilePointerType.IsValid());
  KM_TEST_REQUIRED(intVolatileArrayUnboundType.IsValid());
  KM_TEST_REQUIRED(intVolatileArray3Type.IsValid());

  KM_TEST_REQUIRED(intConstVolatilePointerType.IsValid());
  KM_TEST_REQUIRED(intConstVolatileArrayUnboundType.IsValid());
  KM_TEST_REQUIRED(intConstVolatileArray2Type.IsValid());

  KM_TEST_REQUIRED(intType == intConstType);
  KM_TEST_REQUIRED(intType == intVolatileType);
  KM_TEST_REQUIRED(intType == intConstVolatileType);
  KM_TEST_REQUIRED(intType == intLReferenceType);
  KM_TEST_REQUIRED(intType == intConstLReferenceType);
  KM_TEST_REQUIRED(intType == intVolatileLReferenceType);
  KM_TEST_REQUIRED(intType == intConstVolatileLReferenceType);
  KM_TEST_REQUIRED(intType == intRReferenceType);
  KM_TEST_REQUIRED(intType == intConstRReferenceType);
  KM_TEST_REQUIRED(intType == intVolatileRReferenceType);
  KM_TEST_REQUIRED(intType == intConstVolatileRReferenceType);
  KM_TEST_REQUIRED(intType != intPointerType);
  KM_TEST_REQUIRED(intType != intConstPointerType);
  KM_TEST_REQUIRED(intType != intVolatilePointerType);
  KM_TEST_REQUIRED(intType != intConstVolatilePointerType);

  KM_TEST_REQUIRED(intPointerType == intArrayUnboundType);
  KM_TEST_REQUIRED(intPointerType == intArray4Type);
  KM_TEST_REQUIRED(intPointerType != intConstPointerType);
  KM_TEST_REQUIRED(intPointerType != intVolatilePointerType);
  KM_TEST_REQUIRED(intPointerType != intConstVolatilePointerType);

  KM_TEST_REQUIRED(intConstPointerType == intConstArrayUnboundType);
  KM_TEST_REQUIRED(intConstPointerType == intConstArray7Type);
  KM_TEST_REQUIRED(intConstPointerType != intVolatilePointerType);
  KM_TEST_REQUIRED(intConstPointerType != intConstVolatilePointerType);

  KM_TEST_REQUIRED(intVolatilePointerType == intVolatileArrayUnboundType);
  KM_TEST_REQUIRED(intVolatilePointerType == intVolatileArray3Type);
  KM_TEST_REQUIRED(intVolatilePointerType != intConstVolatilePointerType);

  KM_TEST_REQUIRED(intConstVolatilePointerType == intConstVolatileArrayUnboundType);
  KM_TEST_REQUIRED(intConstVolatilePointerType == intConstVolatileArray2Type);
}

//! @brief Union type for RTTI unit tests.
union TestUnion
{
  int   intField;
  float floatField;
};

// Test that the info provided by queryType<T>() is correct for various native C++ types.
KM_TYPED_TEST(NativeTypesProperties, "KM/RTTI/Type/NativeTypesProperties")
{
  System const rttiSystem;

  Type const type = queryType<KM_TEST_TYPE>();

  using T = std::remove_cv_t<std::remove_reference_t<KM_TEST_TYPE>>;

  KM_TEST_REQUIRED(type.IsValid());
  KM_TEST_REQUIRED(type.IsVoid() == std::is_void_v<T>);
  KM_TEST_REQUIRED(type.IsArithmetic() == std::is_arithmetic_v<T>);
  KM_TEST_REQUIRED(type.IsPointer() == std::is_pointer_v<T>);
  KM_TEST_REQUIRED(type.IsEnum() == std::is_enum_v<T>);
  KM_TEST_REQUIRED(type.IsClass() == std::is_class_v<T>);
  KM_TEST_REQUIRED(type.IsUnion() == std::is_union_v<T>);
  KM_TEST_REQUIRED(type.IsFunction() == std::is_function_v<T>);
  KM_TEST_REQUIRED(type.IsMemberPointer() == std::is_member_pointer_v<T>);
  KM_TEST_REQUIRED(type.IsMemberObjectPointer() == std::is_member_object_pointer_v<T>);
  KM_TEST_REQUIRED(type.IsMemberFunctionPointer() == std::is_member_function_pointer_v<T>);
  KM_TEST_REQUIRED(type.IsDefaultConstructible() == std::is_default_constructible_v<T>);
  KM_TEST_REQUIRED(type.IsCopyConstructible() == std::is_copy_constructible_v<T>);
  KM_TEST_REQUIRED(type.IsMoveConstructible() == std::is_move_constructible_v<T>);
  KM_TEST_REQUIRED(type.IsDestructible() == (std::is_destructible_v<T> && !std::is_abstract_v<T>)); // Native abstract types are non-destructible in RTTI, which also prevents them from being created.
  KM_TEST_REQUIRED(type.IsCopyAssignable() == std::is_copy_assignable_v<T>);
  KM_TEST_REQUIRED(type.IsMoveAssignable() == std::is_move_assignable_v<T>);

  size_t expectedSize = 0;
  size_t expectedAlignment = 0;
  if constexpr (!std::is_void_v<T> && !std::is_function_v<T>)
  {
    expectedSize = sizeof(T);
    expectedAlignment = alignof(T);
  }
  KM_TEST_REQUIRED(type.GetSize() == expectedSize);
  KM_TEST_REQUIRED(type.GetAlignment() == expectedAlignment);

  CvrType expectedPointeeType;
  if constexpr (std::is_pointer_v<T>)
  {
    expectedPointeeType = queryCvrType<std::remove_pointer_t<T>>();
  }
  KM_TEST_REQUIRED(type.GetPointeeType() == expectedPointeeType);

  Type expectedUnderlyingType;
  if constexpr (std::is_enum_v<T>)
  {
    expectedUnderlyingType = queryType<std::underlying_type_t<T>>();
  }
  KM_TEST_REQUIRED(type.GetUnderlyingType() == expectedUnderlyingType);

  CvrType expectedReturnType;
  std::vector<CvrType> expectedArgumentTypes;
  if constexpr (std::is_function_v<T>)
  {
    using FunctionTraits = traits::FunctionTraits<std::decay_t<T>>;
    expectedReturnType = queryCvrType<typename FunctionTraits::ReturnType>();
    expectedArgumentTypes = typeListToCvrTypeVector(typename FunctionTraits::ArgumentTypes{});
  }
  KM_TEST_REQUIRED(type.GetReturnType() == expectedReturnType);
  KM_TEST_REQUIRED(areSpansEqual<CvrType const>(type.GetArgumentTypes(), ToSpan(expectedArgumentTypes)));
}
// Test with all the fundamental types.
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, void)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, char)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, signed int)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, signed short int)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, signed long int)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, signed long long int)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, signed char)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, unsigned int)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, unsigned short int)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, unsigned long int)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, unsigned long long int)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, unsigned char)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, float)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, double)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, long double)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, void*) // Pointer.
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, bool(int)) // Function.
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, TestEnum) // Enum.
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, TestStruct) // Class / struct.
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, TestUnion) // Union.

//! @brief Struct used as base class for RTTI unit tests.
struct TestBaseStructA
{
  double a;

  void A(char = 'c') {}
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestBaseStructA, type)
{
  using namespace std::string_view_literals;

  type.AddData<default_data::Label>("Test Base Struct A");
  type.AddData<default_data::Description>("Base struct for RTTI unit tests.");

  type.AddVariable<&TestBaseStructA::a>("a"sv);

  if (auto function = type.AddFunction<&TestBaseStructA::A>("A"sv))
  {
    function.GetNextFormalArgument().SetDefaultValue(std::in_place_type<char>, 'c');
  }
}

//! @brief Struct used as base class for RTTI unit tests.
struct TestBaseStructB
{
  float b;

  void B(int, int const& = 2) {}
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestBaseStructB, type)
{
  using namespace std::string_view_literals;

  type.AddData<default_data::Label>("Test Base Struct B");
  type.AddData<default_data::Description>("Base struct for RTTI unit tests.");

  type.AddVariable<&TestBaseStructB::b>("b"sv);

  if (auto function = type.AddFunction<&TestBaseStructB::B>("B"sv))
  {
    function.GetNextFormalArgument();
    function.GetNextFormalArgument().SetDefaultValue(std::in_place_type<int>, 2);
  }
}

//! @brief Derived struct for RTTI unit tests.
struct TestDerivedStruct : TestBaseStructA, TestBaseStructB
{
  int b;
  bool c;

  void B(int) {}
  void B(bool const&) {}
  void C() {}
  void D(TestBaseStructA) {}
  void E(TestBaseStructA&) {}
  void F(TestBaseStructA const&) {}
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestDerivedStruct, type)
{
  using namespace std::string_view_literals;

  type.AddData<default_data::Label>("Test Derived Struct");
  type.AddData<default_data::Description>("Derived struct for RTTI unit tests.");
  type.AddData<default_data::PersistentId>("d4d04c2b-7fb7-4254-9a6d-c592eadecaae"_uuid);
  type.AddBaseClasses<TestBaseStructA, TestBaseStructB>();

  type.AddVariable<&TestDerivedStruct::b>("b"sv);
  type.AddVariable<&TestDerivedStruct::c>("c"sv);

  type.AddFunction<traits::getOverloadedFunction<int>(&TestDerivedStruct::B)>("B"sv);
  type.AddFunction<traits::getOverloadedFunction<bool const&>(&TestDerivedStruct::B)>("B"sv);
  type.AddFunction<&TestDerivedStruct::C>("C"sv);
  type.AddFunction<&TestDerivedStruct::D>("D"sv);
  type.AddFunction<&TestDerivedStruct::E>("E"sv);
  type.AddFunction<&TestDerivedStruct::F>("F"sv);
}

// Test that it's possible to add base types info for T via NativeTypeInfoExtender<T> and that
// the info can be retrieved correctly.
KM_TEST("KM/RTTI/Type/BaseTypes")
{
  System const rttiSystem;

  Type const type = queryType<TestDerivedStruct>();
  KM_TEST_REQUIRED(type.GetBaseClassesCount() == 2);
  KM_TEST_REQUIRED(type.GetBaseClass(0) == queryType<TestBaseStructA>());
  KM_TEST_REQUIRED(type.GetBaseClass(1) == queryType<TestBaseStructB>());
}

// Test that cast to base/derived works properly for types with base types info.
KM_TEST("KM/RTTI/Type/BaseDerivedCast")
{
  System const rttiSystem;

  TestDerivedStruct derived;
  KM_TEST_REQUIRED(queryType<TestDerivedStruct>().CastToBase(queryType<TestBaseStructA>(), &derived) == &static_cast<TestBaseStructA&>(derived));
  KM_TEST_REQUIRED(queryType<TestBaseStructA>().CastToDerived(queryType<TestDerivedStruct>(), &static_cast<TestBaseStructA&>(derived)) == &derived);
  KM_TEST_REQUIRED(queryType<TestDerivedStruct>().CastToBase(queryType<TestBaseStructB>(), &derived) == &static_cast<TestBaseStructB&>(derived));
  KM_TEST_REQUIRED(queryType<TestBaseStructB>().CastToDerived(queryType<TestDerivedStruct>(), &static_cast<TestBaseStructB&>(derived)) == &derived);

  // Const-ness should not make a difference.
  TestDerivedStruct const derivedConst{};
  KM_TEST_REQUIRED(queryType<TestDerivedStruct>().CastToBase(queryType<TestBaseStructA>(), &derivedConst) == &static_cast<TestBaseStructA const&>(derivedConst));
  KM_TEST_REQUIRED(queryType<TestBaseStructA>().CastToDerived(queryType<TestDerivedStruct>(), &static_cast<TestBaseStructA const&>(derivedConst)) == &derivedConst);
  KM_TEST_REQUIRED(queryType<TestDerivedStruct>().CastToBase(queryType<TestBaseStructB>(), &derivedConst) == &static_cast<TestBaseStructB const&>(derivedConst));
  KM_TEST_REQUIRED(queryType<TestBaseStructB>().CastToDerived(queryType<TestDerivedStruct>(), &static_cast<TestBaseStructB const&>(derivedConst)) == &derivedConst);
}

// Test that reflected variables can be retrieved by name using the FindVariable() method.
// By default, base classes are ignored.
KM_TEST("KM/RTTI/Type/FindVariable")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // 'double TestBaseStructA::a' is the first reflected variable.
  Variable result = queryType<TestBaseStructA>().FindVariable("a"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructA>().GetVariable(0));

  // 'float TestBaseStructB::b' is the first reflected variable.
  result = queryType<TestBaseStructB>().FindVariable("b"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructB>().GetVariable(0));

  // 'int TestDerivedStruct::b' is the first reflected function.
  result = queryType<TestDerivedStruct>().FindVariable("b"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetVariable(0));

  // 'bool TestDerivedStruct::c' is the second reflected function.
  result = queryType<TestDerivedStruct>().FindVariable("c"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetVariable(1));

  // TestDerivedStruct has no variable named 'd'.
  result = queryType<TestDerivedStruct>().FindVariable("d"sv);
  KM_TEST_REQUIRED(!result.IsValid());

  // TestDerivedStruct has no variable named 'a' (one exists in a base class but it's ignored).
  result = queryType<TestDerivedStruct>().FindVariable("a"sv);
  KM_TEST_REQUIRED(!result.IsValid());
}

// Test that reflected variables can be retrieved by name using the FindVariable() method.
// With BaseClasses, variables in the base classes will be considered.
KM_TEST("KM/RTTI/Type/FindVariableBaseClasses")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // The returned variable should be 'double TestBaseStructA::a'.
  Variable const result = queryType<TestDerivedStruct>().FindVariable("a"sv, ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructA>().GetVariable(0));
}

// Test that reflected variables can be retrieved by name using the FindVariables() method.
KM_TEST("KM/RTTI/Type/FindVariables")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // 'double TestBaseStructA::a' is the first reflected variable.
  std::vector<Variable> result = queryType<TestBaseStructA>().FindVariables("a"sv);
  KM_TEST_REQUIRED(areSpansEqual<Variable const>(ToSpan(result), ToSpan(std::array<Variable, 1>{
    queryType<TestBaseStructA>().GetVariable(0)
  })));

  // 'float TestBaseStructB::b' is the first reflected variable.
  result = queryType<TestBaseStructB>().FindVariables("b"sv);
  KM_TEST_REQUIRED(areSpansEqual<Variable const>(ToSpan(result), ToSpan(std::array<Variable, 1>{
    queryType<TestBaseStructB>().GetVariable(0)
  })));

  // 'int TestDerivedStruct::b' is the first reflected function.
  result = queryType<TestDerivedStruct>().FindVariables("b"sv);
  KM_TEST_REQUIRED(areSpansEqual<Variable const>(ToSpan(result), ToSpan(std::array<Variable, 1>{
    queryType<TestDerivedStruct>().GetVariable(0)
  })));
  // 'float TestBaseStructB::b' is not returned unless BaseClasses is used.
  result = queryType<TestDerivedStruct>().FindVariables("b"sv, ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(areSpansEqual<Variable const>(ToSpan(result), ToSpan(std::array<Variable, 2>{
    queryType<TestDerivedStruct>().GetVariable(0),
    queryType<TestBaseStructB>().GetVariable(0)
  })));

  // 'bool TestDerivedStruct::c' is the second reflected function.
  result = queryType<TestDerivedStruct>().FindVariables("c"sv);
  KM_TEST_REQUIRED(areSpansEqual<Variable const>(ToSpan(result), ToSpan(std::array<Variable, 1>{
    queryType<TestDerivedStruct>().GetVariable(1)
  })));

  // TestDerivedStruct has no variable named 'd'.
  result = queryType<TestDerivedStruct>().FindVariables("d"sv);
  KM_TEST_REQUIRED(result.empty());

  // TestDerivedStruct has no variable named 'a' (one exists in a base class but it's ignored).
  result = queryType<TestDerivedStruct>().FindVariables("a"sv);
  KM_TEST_REQUIRED(result.empty());
  // With BaseClasses we should get the variable named 'a' from the base class.
  result = queryType<TestDerivedStruct>().FindVariables("a"sv, ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(areSpansEqual<Variable const>(ToSpan(result), ToSpan(std::array<Variable, 1>{
    queryType<TestBaseStructA>().GetVariable(0)
  })));
}

// Test that reflected functions can be retrieved by name using the FindFunction() method.
// By default, base classes are ignored.
KM_TEST("KM/RTTI/Type/FindFunction")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // 'void TestBaseStructA::A(char)' is the first reflected function.
  Function result = queryType<TestBaseStructA>().FindFunction("A"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructA>().GetFunction(0));

  // 'void TestBaseStructB::B(int, int const&)' is the first reflected function.
  result = queryType<TestBaseStructB>().FindFunction("B"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructB>().GetFunction(0));

  // 'void TestDerivedStruct::B(int)' is the first reflected function.
  // 'void TestDerivedStruct::B(bool const&)' is the second reflected function,
  // which is 'hidden' by the first one due to having the same name.
  result = queryType<TestDerivedStruct>().FindFunction("B"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(0));

  // 'void TestDerivedStruct::C()' is the third reflected function.
  result = queryType<TestDerivedStruct>().FindFunction("C"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(2));

  // 'void TestDerivedStruct::D(TestDerivedStruct)' is the fourth reflected function.
  result = queryType<TestDerivedStruct>().FindFunction("D"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));

  // 'void TestDerivedStruct::E(TestDerivedStruct&)' is the fifth reflected function.
  result = queryType<TestDerivedStruct>().FindFunction("E"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(4));

  // 'void TestDerivedStruct::F(TestDerivedStruct const&)' is the sixth reflected function.
  result = queryType<TestDerivedStruct>().FindFunction("F"sv);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));

  // TestDerivedStruct has no function named 'G'.
  result = queryType<TestDerivedStruct>().FindFunction("G"sv);
  KM_TEST_REQUIRED(!result.IsValid());

  // TestDerivedStruct has no function named 'A' (one exists in a base class but it's ignored).
  result = queryType<TestDerivedStruct>().FindFunction("A"sv);
  KM_TEST_REQUIRED(!result.IsValid());
}

// Test that reflected functions can be retrieved by name using the FindFunction() method.
// With BaseClasses, functions/methods in the base classes will be considered.
KM_TEST("KM/RTTI/Type/FindFunctionBaseClasses")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // The returned function should be 'void TestBaseStructA::A(char)'.
  Function result = queryType<TestDerivedStruct>().FindFunction("A"sv, ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructA>().GetFunction(0));

  // TestBaseStructB has a function named B, but it's hidden by the homonymous functions in TestDerivedStruct.
  result = queryType<TestDerivedStruct>().FindFunction("B"sv, ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(0));
}

// Test that reflected functions can be retrieved by name and argument types using the FindFunction() method.
// When formal arguments types are provided, only functions whose signature matches exactly will be returned.
KM_TEST("KM/RTTI/Type/FindFunctionFormalArguments")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // 'void TestBaseStructA::A(char)'
  Function result = queryType<TestBaseStructA>().FindFunction("A"sv, ToSpan(makeCvrTypeArray<char>()));
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructA>().GetFunction(0));
  // BaseClasses is required in order to find the function from a derived class.
  result = queryType<TestDerivedStruct>().FindFunction("A"sv, ToSpan(makeCvrTypeArray<char>()));
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("A"sv, ToSpan(makeCvrTypeArray<char>()), ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructA>().GetFunction(0));

  // 'void TestBaseStructA::B(int, int const&)'.
  result = queryType<TestBaseStructB>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<int, int const&>()));
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructB>().GetFunction(0));
  // BaseClasses is required in order to find the function from a derived class.
  // Note that there's no B(int, int const&) in TestDerivedStruct.
  result = queryType<TestDerivedStruct>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<int, int const&>()));
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<int, int const&>()), ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructB>().GetFunction(0));

  // 'void TestDerivedStruct::B(int)'.
  result = queryType<TestDerivedStruct>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<int>()));
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(0));
  // 'void TestDerivedStruct::B(bool const&)' can be selected by supplying the correct parameter types.
  result = queryType<TestDerivedStruct>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<bool const&>()));
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(1));

  // 'void TestDerivedStruct::C()'.
  result = queryType<TestDerivedStruct>().FindFunction("C"sv, ToSpan(makeCvrTypeArray<>()));
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(2));

  // Supplying more parameters makes the search fail.
  result = queryType<TestDerivedStruct>().FindFunction("C"sv, ToSpan(makeCvrTypeArray<bool>()));
  KM_TEST_REQUIRED(!result.IsValid());

  // Also supplying less parameters makes the search fail, even in case of default arguments (they are ignored without the DefaultArguments option).
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<>()));
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestBaseStructA>().FindFunction("A"sv, ToSpan(makeCvrTypeArray<>()));
  KM_TEST_REQUIRED(!result.IsValid());

  // Mismatching cvr-qualifiers make the search fail.
  result = queryType<TestBaseStructB>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<int, int&>()));
  KM_TEST_REQUIRED(!result.IsValid());

  // Mismatching types make the search fail.
  result = queryType<TestBaseStructB>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<long int, int const&>()));
  KM_TEST_REQUIRED(!result.IsValid());
}

// Test that reflected functions can be retrieved by name and argument types using the FindFunction() method.
// When actual arguments types are provided, certain type conversions will be applied when matching function signatures.
KM_TEST("KM/RTTI/Type/FindFunctionActualArguments")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // Formal parameters by value will accept anything of the same type as the argument, ignoring cvr-qualifiers.
  Function result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA &&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(3));

  // Upcasting is not allowed in case of formal parameters passed by value.
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());

  // Formal parameters passed by reference will accept actual types that are cv-convertible to the formal type.
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(4));
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(4));
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(4));
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());

  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestBaseStructA const volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());

  // Upcasting is allowed in case of formal parameters passed by reference. The actual type must be also also cv-convertible to the formal type.
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(4));
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(4));
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(4));
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());

  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(5));
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<TestDerivedStruct const volatile&&>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());

  // Unrelated types make the search fail regardless.
  result = queryType<TestDerivedStruct>().FindFunction("D"sv, ToSpan(makeCvrTypeArray<int>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("E"sv, ToSpan(makeCvrTypeArray<int>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
  result = queryType<TestDerivedStruct>().FindFunction("F"sv, ToSpan(makeCvrTypeArray<int>()), ELookupOption::ActualArguments);
  KM_TEST_REQUIRED(!result.IsValid());
}

// Test that reflected functions can be retrieved by name and argument types using the FindFunction() method.
// With DefaultArguments it's possible to find a function by signature while omitting the type of arguments with a default value.
KM_TEST("KM/RTTI/Type/FindFunctionDefaultArguments")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // The char argument has a default value, so it can be omitted.
  Function result = queryType<TestBaseStructA>().FindFunction("A"sv, ToSpan(makeCvrTypeArray<>()), ELookupOption::DefaultArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructA>().GetFunction(0));
  // Omitting AllowDefaultArguments makes the previous call fail.
  result = queryType<TestBaseStructA>().FindFunction("A"sv, ToSpan(makeCvrTypeArray<>()));
  KM_TEST_REQUIRED(!result.IsValid());

  // The int const& argument has a default value, so it can be omitted.
  result = queryType<TestBaseStructB>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<int>()), ELookupOption::DefaultArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestBaseStructB>().GetFunction(0));
  // Omitting AllowDefaultArguments makes the previous call fail.
  result = queryType<TestBaseStructB>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<int>()));
  KM_TEST_REQUIRED(!result.IsValid());

  // There are two functions named B that accept int (the overload in the base class has a default argument).
  // Even when using BaseClasses, the function in the derived class will be selected.
  result = queryType<TestDerivedStruct>().FindFunction("B"sv, ToSpan(makeCvrTypeArray<int>()), ELookupOption::BaseClasses | ELookupOption::DefaultArguments);
  KM_TEST_REQUIRED(result.IsValid());
  KM_TEST_REQUIRED(result == queryType<TestDerivedStruct>().GetFunction(0));
}

// Test that reflected functions can be retrieved by name using the FindFunctions() method.
KM_TEST("KM/RTTI/Type/FindFunctions")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  // 'void TestBaseStructA::A(char)' is the first reflected function.
  std::vector<Function> result = queryType<TestBaseStructA>().FindFunctions("A"sv);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
    queryType<TestBaseStructA>().GetFunction(0)
  })));

  // 'void TestBaseStructB::B(int, int const&)' is the first reflected function.
  result = queryType<TestBaseStructB>().FindFunctions("B"sv);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
    queryType<TestBaseStructB>().GetFunction(0)
  })));

  // 'void TestDerivedStruct::B(int)' is the first reflected function.
  // 'void TestDerivedStruct::B(bool const&)' is the second reflected function.
  result = queryType<TestDerivedStruct>().FindFunctions("B"sv);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 2>{
    queryType<TestDerivedStruct>().GetFunction(0),
    queryType<TestDerivedStruct>().GetFunction(1)
  })));

  // With BaseClasses we also get 'void TestBaseStructB::B(int, int const&)' from the base class.
  result = queryType<TestDerivedStruct>().FindFunctions("B"sv, ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 3>{
    queryType<TestDerivedStruct>().GetFunction(0),
    queryType<TestDerivedStruct>().GetFunction(1),
    queryType<TestBaseStructB>().GetFunction(0)
  })));

  // 'void TestDerivedStruct::C()' is the third reflected function.
  result = queryType<TestDerivedStruct>().FindFunctions("C"sv);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
    queryType<TestDerivedStruct>().GetFunction(2)
  })));

  // 'void TestDerivedStruct::D(TestDerivedStruct)' is the fourth reflected function.
  result = queryType<TestDerivedStruct>().FindFunctions("D"sv);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
    queryType<TestDerivedStruct>().GetFunction(3)
  })));

  // 'void TestDerivedStruct::E(TestDerivedStruct&)' is the fifth reflected function.
  result = queryType<TestDerivedStruct>().FindFunctions("E"sv);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
    queryType<TestDerivedStruct>().GetFunction(4)
  })));

  // 'void TestDerivedStruct::F(TestDerivedStruct const&)' is the sixth reflected function.
  result = queryType<TestDerivedStruct>().FindFunctions("F"sv);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
    queryType<TestDerivedStruct>().GetFunction(5)
  })));

  // TestDerivedStruct has no function named G.
  result = queryType<TestDerivedStruct>().FindFunctions("G"sv);
  KM_TEST_REQUIRED(result.empty());

  // TestDerivedStruct has no function named A (one exists in a base class but it's ignored without BaseClasses).
  result = queryType<TestDerivedStruct>().FindFunctions("A"sv);
  KM_TEST_REQUIRED(result.empty());
  // With BaseClasses we should get the function named A from the base class.
  result = queryType<TestDerivedStruct>().FindFunctions("A"sv, ELookupOption::BaseClasses);
  KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
    queryType<TestBaseStructA>().GetFunction(0)
  })));
}

//! @brief Class with custom non-default constructors and converters for RTTI unit tests.
class TestConstructorsAndConverters
{
public:
  //! @brief Custom constructor.
  explicit TestConstructorsAndConverters(int t_a, float t_b) :
    m_a(t_a),
    m_b(t_b)
  {
  }

  //! @brief Non-converting constructor.
  explicit TestConstructorsAndConverters(int t_a) :
    m_a(t_a),
    m_b(0.f)
  {
  }

  //! @brief Converting constructor.
  TestConstructorsAndConverters(float t_b) :
    m_a(0),
    m_b(t_b)
  {
  }

  //! @brief Static member function acting as non-converting constructor.
  static TestConstructorsAndConverters StaticConstructor(float t_b)
  {
    return TestConstructorsAndConverters(t_b * .5f);
  }

  //! @brief Static member function acting as converting constructor.
  static TestConstructorsAndConverters StaticConvertingConstructor(float t_b)
  {
    return TestConstructorsAndConverters(t_b * 2.f);
  }

  int   GetA() const { return m_a; }
  float GetB() const { return m_b; }

  //! @brief Conversion operator.
  explicit operator bool() const { return (m_a != 0) || (m_b != 0.f); }

  //! @brief Conversion operator as external member function.
  static bool ExternalBoolConverter(TestConstructorsAndConverters const& t_this)
  {
    return (t_this.m_a == 1) && (t_this.m_b == 1.f);
  }

private:
  int   m_a;
  float m_b;
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestConstructorsAndConverters, type)
{
  using namespace std::string_view_literals;

  if (auto constructor = type.AddConstructor<int, float>("Constructor.Int.Float"sv))
  {
    constructor.GetNextFormalArgument("t_a"sv);
    constructor.GetNextFormalArgument("t_b"sv);
  }

  if (auto constructor = type.AddConstructor<int>("Constructor.Int"sv))
  {
    constructor.GetNextFormalArgument("t_a"sv);
  }

  if (auto constructor = type.AddConstructor<float>("Constructor.Float"sv))
  {
    constructor.MarkAsConverter();
    constructor.GetNextFormalArgument("t_b"sv);
  }

  if (auto constructor = type.AddStaticFunction<&TestConstructorsAndConverters::StaticConstructor>("StaticConstructor"sv))
  {
    constructor.GetNextFormalArgument("t_b"sv);
  }

  if (auto constructor = type.AddStaticFunction<&TestConstructorsAndConverters::StaticConvertingConstructor>("StaticConvertingConstructor"sv))
  {
    constructor.MarkAsConverter();
    constructor.GetNextFormalArgument("t_b"sv);
  }

  type.AddFunction<&TestConstructorsAndConverters::GetA>("GetA"sv);
  type.AddFunction<&TestConstructorsAndConverters::GetB>("GetB"sv);

  if (auto function = type.AddFunction<&TestConstructorsAndConverters::operator bool>("operator bool"sv))
  {
    function.MarkAsConverter();
  }

  if (auto function = type.AddFunction<&TestConstructorsAndConverters::ExternalBoolConverter>("ExternalBoolConverter"sv))
  {
    function.MarkAsConverter();
  }
}

// Test that constructor functions are reflected correctly and can be retrieved with GetConstructors().
KM_TEST("KM/RTTI/Type/Constructors")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  CvrType const cvrType = queryCvrType<TestConstructorsAndConverters>();
  std::vector<Function> const constructors = type.GetConstructors();
  KM_TEST_REQUIRED(constructors.size() == 5);

  {
    // TestConstructorsAndConverters(int, float)
    Function const constructor = constructors[0];
    KM_TEST_REQUIRED(constructor.IsValid());
    KM_TEST_REQUIRED(constructor.GetName() == "Constructor.Int.Float"sv);
    KM_TEST_REQUIRED(constructor.IsInvokable());
    KM_TEST_REQUIRED(!constructor.IsGlobal());
    KM_TEST_REQUIRED(constructor.IsMember());
    KM_TEST_REQUIRED(constructor.IsStaticMember());
    KM_TEST_REQUIRED(!constructor.IsConst());
    KM_TEST_REQUIRED(constructor.GetObjectType() == type);
    KM_TEST_REQUIRED(constructor.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetReturnType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentsCount() == 2);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(0) == "t_a"sv);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentType(0) == queryCvrType<int>());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(0).IsEmpty());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(1) == "t_b"sv);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentType(1) == queryCvrType<float>());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(1).IsEmpty());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(2).empty());
    KM_TEST_REQUIRED(!constructor.GetFormalArgumentType(2).IsValid());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(2).IsEmpty());

    // Try invoking the constructor.
    auto const arguments = makeObjectArray(67, 8.15f);
    std::optional<Object> const object = constructor.Invoke(ToSpan(arguments));
    KM_TEST_REQUIRED(object.has_value());

    TestConstructorsAndConverters const* const pObject = object->Cast<TestConstructorsAndConverters>();
    KM_TEST_REQUIRED(pObject != nullptr);
    KM_TEST_REQUIRED(pObject->GetA() == 67);
    KM_TEST_REQUIRED(pObject->GetB() == 8.15f);
  }

  {
    // TestConstructorsAndConverters(int)
    Function const constructor = constructors[1];
    KM_TEST_REQUIRED(constructor.IsValid());
    KM_TEST_REQUIRED(constructor.GetName() == "Constructor.Int"sv);
    KM_TEST_REQUIRED(constructor.IsInvokable());
    KM_TEST_REQUIRED(!constructor.IsGlobal());
    KM_TEST_REQUIRED(constructor.IsMember());
    KM_TEST_REQUIRED(constructor.IsStaticMember());
    KM_TEST_REQUIRED(!constructor.IsConst());
    KM_TEST_REQUIRED(constructor.GetObjectType() == type);
    KM_TEST_REQUIRED(constructor.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetReturnType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentsCount() == 1);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(0) == "t_a"sv);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentType(0) == queryCvrType<int>());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(0).IsEmpty());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(1).empty());
    KM_TEST_REQUIRED(!constructor.GetFormalArgumentType(1).IsValid());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(1).IsEmpty());

    // Try invoking the constructor.
    auto const arguments = makeObjectArray(20);
    std::optional<Object> const object = constructor.Invoke(ToSpan(arguments));
    KM_TEST_REQUIRED(object.has_value());

    TestConstructorsAndConverters const* const pObject = object->Cast<TestConstructorsAndConverters>();
    KM_TEST_REQUIRED(pObject != nullptr);
    KM_TEST_REQUIRED(pObject->GetA() == 20);
    KM_TEST_REQUIRED(pObject->GetB() == 0.f);
  }

  {
    // TestConstructorsAndConverters(float)
    Function const constructor = constructors[2];
    KM_TEST_REQUIRED(constructor.IsValid());
    KM_TEST_REQUIRED(constructor.GetName() == "Constructor.Float"sv);
    KM_TEST_REQUIRED(constructor.IsInvokable());
    KM_TEST_REQUIRED(!constructor.IsGlobal());
    KM_TEST_REQUIRED(constructor.IsMember());
    KM_TEST_REQUIRED(constructor.IsStaticMember());
    KM_TEST_REQUIRED(!constructor.IsConst());
    KM_TEST_REQUIRED(constructor.GetObjectType() == type);
    KM_TEST_REQUIRED(constructor.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetReturnType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentsCount() == 1);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(0) == "t_b"sv);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentType(0) == queryCvrType<float>());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(0).IsEmpty());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(1).empty());
    KM_TEST_REQUIRED(!constructor.GetFormalArgumentType(1).IsValid());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(1).IsEmpty());

    // Try invoking the constructor.
    auto const arguments = makeObjectArray(3.f);
    std::optional<Object> const object = constructor.Invoke(ToSpan(arguments));
    KM_TEST_REQUIRED(object.has_value());

    TestConstructorsAndConverters const* const pObject = object->Cast<TestConstructorsAndConverters>();
    KM_TEST_REQUIRED(pObject != nullptr);
    KM_TEST_REQUIRED(pObject->GetA() == 0);
    KM_TEST_REQUIRED(pObject->GetB() == 3.f);
  }

  {
    // static TestConstructorsAndConverters StaticConstructor(float)
    Function const constructor = constructors[3];
    KM_TEST_REQUIRED(constructor.IsValid());
    KM_TEST_REQUIRED(constructor.GetName() == "StaticConstructor"sv);
    KM_TEST_REQUIRED(constructor.IsInvokable());
    KM_TEST_REQUIRED(!constructor.IsGlobal());
    KM_TEST_REQUIRED(constructor.IsMember());
    KM_TEST_REQUIRED(constructor.IsStaticMember());
    KM_TEST_REQUIRED(!constructor.IsConst());
    KM_TEST_REQUIRED(constructor.GetObjectType() == type);
    KM_TEST_REQUIRED(constructor.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetReturnType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentsCount() == 1);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(0) == "t_b"sv);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentType(0) == queryCvrType<float>());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(0).IsEmpty());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(1).empty());
    KM_TEST_REQUIRED(!constructor.GetFormalArgumentType(1).IsValid());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(1).IsEmpty());

    // Try invoking the constructor.
    auto const arguments = makeObjectArray(88.f);
    std::optional<Object> const object = constructor.Invoke(ToSpan(arguments));
    KM_TEST_REQUIRED(object.has_value());

    TestConstructorsAndConverters const* const pObject = object->Cast<TestConstructorsAndConverters>();
    KM_TEST_REQUIRED(pObject != nullptr);
    KM_TEST_REQUIRED(pObject->GetA() == 0);
    KM_TEST_REQUIRED(pObject->GetB() == 44.f);
  }

  {
    // static TestConstructorsAndConverters StaticConvertingConstructor(float)
    Function const constructor = constructors[4];
    KM_TEST_REQUIRED(constructor.IsValid());
    KM_TEST_REQUIRED(constructor.GetName() == "StaticConvertingConstructor"sv);
    KM_TEST_REQUIRED(constructor.IsInvokable());
    KM_TEST_REQUIRED(!constructor.IsGlobal());
    KM_TEST_REQUIRED(constructor.IsMember());
    KM_TEST_REQUIRED(constructor.IsStaticMember());
    KM_TEST_REQUIRED(!constructor.IsConst());
    KM_TEST_REQUIRED(constructor.GetObjectType() == type);
    KM_TEST_REQUIRED(constructor.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetReturnType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentsCount() == 1);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(0) == "t_b"sv);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentType(0) == queryCvrType<float>());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(0).IsEmpty());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(1).empty());
    KM_TEST_REQUIRED(!constructor.GetFormalArgumentType(1).IsValid());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(1).IsEmpty());

    // Try invoking the constructor.
    auto const arguments = makeObjectArray(15.f);
    std::optional<Object> const object = constructor.Invoke(ToSpan(arguments));
    KM_TEST_REQUIRED(object.has_value());

    TestConstructorsAndConverters const* const pObject = object->Cast<TestConstructorsAndConverters>();
    KM_TEST_REQUIRED(pObject != nullptr);
    KM_TEST_REQUIRED(pObject->GetA() == 0);
    KM_TEST_REQUIRED(pObject->GetB() == 30.f);
  }
}

// Test that reflected constructor functions can be retrieved by signature using the FindConstructor() method.
KM_TEST("KM/RTTI/Type/FindConstructor")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  std::vector<Function> const constructors = type.GetConstructors();
  KM_TEST_REQUIRED(constructors.size() == 5);

  {
    // TestConstructorsAndConverters(int, float) is the first constructor function.
    auto const signature = makeCvrTypeArray<int, float>();
    Function const constructor = type.FindConstructor(ToSpan(signature));
    KM_TEST_REQUIRED(constructor == constructors[0]);
  }

  {
    // TestConstructorsAndConverters(int) is the second constructor function.
    auto const signature = makeCvrTypeArray<int>();
    Function const constructor = type.FindConstructor(ToSpan(signature));
    KM_TEST_REQUIRED(constructor == constructors[1]);
  }

  {
    // TestConstructorsAndConverters(float) is the third constructor function.
    // static TestConstructors StaticConstructor(float) is the fourth constructor function;
    // however, it's hidden by the previous one because it has the same signature.
    // static TestConstructors StaticConvertingConstructor(float) is the fifth constructor function;
    // however, it's hidden for the same reason.
    auto const signature = makeCvrTypeArray<float>();
    Function const constructor = type.FindConstructor(ToSpan(signature));
    KM_TEST_REQUIRED(constructor == constructors[2]);
  }

  {
    // There's no constructor accepting float then int.
    auto const signature = makeCvrTypeArray<float, int>();
    Function const constructor = type.FindConstructor(ToSpan(signature));
    KM_TEST_REQUIRED(!constructor.IsValid());
  }
}

// Test that reflected constructor functions can be retrieved by signature using the FindConstructors() method.
KM_TEST("KM/RTTI/Type/FindConstructors")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  std::vector<Function> const constructors = type.GetConstructors();
  KM_TEST_REQUIRED(constructors.size() == 5);

  {
    // TestConstructorsAndConverters(int, float) is the first constructor function.
    auto const signature = makeCvrTypeArray<int, float>();
    std::vector<Function> const result = type.FindConstructors(ToSpan(signature));
    KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
      constructors[0]
    })));
  }

  {
    // TestConstructorsAndConverters(int) is the second constructor function.
    auto const signature = makeCvrTypeArray<int>();
    std::vector<Function> const result = type.FindConstructors(ToSpan(signature));
    KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 1>{
      constructors[1]
    })));
  }

  {
    // TestConstructorsAndConverters(float) is the third constructor function.
    // static TestConstructorsAndConverters StaticConstructor(float) is the fourth constructor function.
    // static TestConstructors StaticConvertingConstructor(float) is the fifth constructor function.
    auto const signature = makeCvrTypeArray<float>();
    std::vector<Function> const result = type.FindConstructors(ToSpan(signature));
    KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 3>{
      constructors[2],
      constructors[3],
      constructors[4]
    })));
  }

  {
    // There's no constructor accepting float then int.
    auto const signature = makeCvrTypeArray<float, int>();
    std::vector<Function> const result = type.FindConstructors(ToSpan(signature));
    KM_TEST_REQUIRED(result.empty());
  }
}

// Test that converting constructor functions are reflected correctly and can be retrieved with GetConvertingConstructors().
KM_TEST("KM/RTTI/Type/ConvertingConstructors")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  CvrType const cvrType = queryCvrType<TestConstructorsAndConverters>();
  std::vector<Function> const constructors = type.GetConvertingConstructors();
  KM_TEST_REQUIRED(constructors.size() == 2);

  {
    // TestConstructorsAndConverters(float)
    Function const constructor = constructors[0];
    KM_TEST_REQUIRED(constructor.IsValid());
    KM_TEST_REQUIRED(constructor.GetName() == "Constructor.Float"sv);
    KM_TEST_REQUIRED(constructor.IsInvokable());
    KM_TEST_REQUIRED(!constructor.IsGlobal());
    KM_TEST_REQUIRED(constructor.IsMember());
    KM_TEST_REQUIRED(constructor.IsStaticMember());
    KM_TEST_REQUIRED(!constructor.IsConst());
    KM_TEST_REQUIRED(constructor.GetObjectType() == type);
    KM_TEST_REQUIRED(constructor.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetReturnType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentsCount() == 1);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(0) == "t_b"sv);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentType(0) == queryCvrType<float>());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(0).IsEmpty());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(1).empty());
    KM_TEST_REQUIRED(!constructor.GetFormalArgumentType(1).IsValid());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(1).IsEmpty());

    // Try invoking the constructor.
    auto const arguments = makeObjectArray(9.f);
    std::optional<Object> const object = constructor.Invoke(ToSpan(arguments));
    KM_TEST_REQUIRED(object.has_value());

    TestConstructorsAndConverters const* const pObject = object->Cast<TestConstructorsAndConverters>();
    KM_TEST_REQUIRED(pObject != nullptr);
    KM_TEST_REQUIRED(pObject->GetA() == 0);
    KM_TEST_REQUIRED(pObject->GetB() == 9.f);
  }

  {
    // static TestConstructorsAndConverters StaticConvertingConstructor(float)
    Function const constructor = constructors[1];
    KM_TEST_REQUIRED(constructor.IsValid());
    KM_TEST_REQUIRED(constructor.GetName() == "StaticConvertingConstructor"sv);
    KM_TEST_REQUIRED(constructor.IsInvokable());
    KM_TEST_REQUIRED(!constructor.IsGlobal());
    KM_TEST_REQUIRED(constructor.IsMember());
    KM_TEST_REQUIRED(constructor.IsStaticMember());
    KM_TEST_REQUIRED(!constructor.IsConst());
    KM_TEST_REQUIRED(constructor.GetObjectType() == type);
    KM_TEST_REQUIRED(constructor.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetReturnType() == cvrType);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentsCount() == 1);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(0) == "t_b"sv);
    KM_TEST_REQUIRED(constructor.GetFormalArgumentType(0) == queryCvrType<float>());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(0).IsEmpty());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentName(1).empty());
    KM_TEST_REQUIRED(!constructor.GetFormalArgumentType(1).IsValid());
    KM_TEST_REQUIRED(constructor.GetFormalArgumentDefaultValue(1).IsEmpty());

    // Try invoking the constructor.
    auto const arguments = makeObjectArray(2.f);
    std::optional<Object> const object = constructor.Invoke(ToSpan(arguments));
    KM_TEST_REQUIRED(object.has_value());

    TestConstructorsAndConverters const* const pObject = object->Cast<TestConstructorsAndConverters>();
    KM_TEST_REQUIRED(pObject != nullptr);
    KM_TEST_REQUIRED(pObject->GetA() == 0);
    KM_TEST_REQUIRED(pObject->GetB() == 4.f);
  }
}

// Test that reflected converting constructor functions can be retrieved by signature using the FindConvertingConstructor() method.
KM_TEST("KM/RTTI/Type/FindConvertingConstructor")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  std::vector<Function> const constructors = type.GetConvertingConstructors();
  KM_TEST_REQUIRED(constructors.size() == 2);

  {
    // TestConstructorsAndConverters(float) is the first converting constructor function.
    // static TestConstructors StaticConvertingConstructor(float) is the second converting constructor function;
    // however, it's hidden by the first one.
    Function const constructor = type.FindConvertingConstructor(queryType<float>());
    KM_TEST_REQUIRED(constructor == constructors[0]);
  }

  {
    // There's no converting constructor accepting int, although there's a (non-converting) constructor that does.
    Function const constructor = type.FindConvertingConstructor(queryType<int>());
    KM_TEST_REQUIRED(!constructor.IsValid());
  }
}

// Test that reflected converting constructor functions can be retrieved by signature using the FindConvertingConstructors() method.
KM_TEST("KM/RTTI/Type/FindConvertingConstructors")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  std::vector<Function> const constructors = type.GetConvertingConstructors();
  KM_TEST_REQUIRED(constructors.size() == 2);

  {
    // TestConstructorsAndConverters(float) is the first converting constructor function.
    // static TestConstructors StaticConvertingConstructor(float) is the second converting constructor function.
    auto const signature = makeCvrTypeArray<float>();
    std::vector<Function> const result = type.FindConvertingConstructors(queryType<float>());
    KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 2>{
      constructors[0],
      constructors[1]
    })));
  }

  {
    // There's no converting constructor accepting int, although there's a (non-converting) constructor that does.
    std::vector<Function> const result = type.FindConvertingConstructors(queryType<int>());
    KM_TEST_REQUIRED(result.empty());
  }
}

// Test that conversion operator functions are reflected correctly and can be retrieved with GetConversionOperators().
KM_TEST("KM/RTTI/Type/ConversionOperators")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  CvrType const cvrType = queryCvrType<TestConstructorsAndConverters const>();
  std::vector<Function> const converters = type.GetConversionOperators();
  KM_TEST_REQUIRED(converters.size() == 2);

  Object const thisObject = Object::MakeCopy(TestConstructorsAndConverters{ 1, 3.f });

  {
    // operator bool() const
    Function const converter = converters[0];
    KM_TEST_REQUIRED(converter.IsValid());
    KM_TEST_REQUIRED(converter.GetName() == "operator bool"sv);
    KM_TEST_REQUIRED(converter.IsInvokable());
    KM_TEST_REQUIRED(!converter.IsGlobal());
    KM_TEST_REQUIRED(converter.IsMember());
    KM_TEST_REQUIRED(!converter.IsStaticMember());
    KM_TEST_REQUIRED(converter.IsConst());
    KM_TEST_REQUIRED(converter.GetObjectType() == type);
    KM_TEST_REQUIRED(converter.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(converter.GetReturnType() == queryCvrType<bool>());
    KM_TEST_REQUIRED(converter.GetFormalArgumentsCount() == 0);
    KM_TEST_REQUIRED(converter.GetFormalArgumentName(0).empty());
    KM_TEST_REQUIRED(!converter.GetFormalArgumentType(0).IsValid());
    KM_TEST_REQUIRED(converter.GetFormalArgumentDefaultValue(0).IsEmpty());

    // Try invoking the conversion operator.
    std::optional<Object> const object = converter.Invoke(thisObject, {});
    KM_TEST_REQUIRED(object.has_value());
    KM_TEST_REQUIRED(object->GetCvrType() == queryCvrType<bool>());
    KM_TEST_REQUIRED(object->Cast<bool const>() != nullptr);
    KM_TEST_REQUIRED(*object->Cast<bool const>() == true);
  }

  {
    // static bool ExternalBoolConverter(TestConstructorsAndConverters const&)
    Function const converter = converters[1];
    KM_TEST_REQUIRED(converter.IsValid());
    KM_TEST_REQUIRED(converter.GetName() == "ExternalBoolConverter"sv);
    KM_TEST_REQUIRED(converter.IsInvokable());
    KM_TEST_REQUIRED(!converter.IsGlobal());
    KM_TEST_REQUIRED(converter.IsMember());
    KM_TEST_REQUIRED(!converter.IsStaticMember());
    KM_TEST_REQUIRED(converter.IsConst());
    KM_TEST_REQUIRED(converter.GetObjectType() == type);
    KM_TEST_REQUIRED(converter.GetObjectCvrType() == cvrType);
    KM_TEST_REQUIRED(converter.GetReturnType() == queryCvrType<bool>());
    KM_TEST_REQUIRED(converter.GetFormalArgumentsCount() == 0);
    KM_TEST_REQUIRED(converter.GetFormalArgumentName(0).empty());
    KM_TEST_REQUIRED(!converter.GetFormalArgumentType(0).IsValid());
    KM_TEST_REQUIRED(converter.GetFormalArgumentDefaultValue(0).IsEmpty());

    // Try invoking the conversion operator.
    std::optional<Object> const object = converter.Invoke(thisObject, {});
    KM_TEST_REQUIRED(object.has_value());
    KM_TEST_REQUIRED(object->GetCvrType() == queryCvrType<bool>());
    KM_TEST_REQUIRED(object->Cast<bool const>() != nullptr);
    KM_TEST_REQUIRED(*object->Cast<bool const>() == false);
  }
}

// Test that reflected conversion operator functions can be retrieved by signature using the FindConversionOperator() method.
KM_TEST("KM/RTTI/Type/FindConversionOperator")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  std::vector<Function> const converters = type.GetConversionOperators();
  KM_TEST_REQUIRED(converters.size() == 2);

  {
    // operator bool() const is the first conversion operator function.
    // static bool ExternalBoolConverter(TestConstructorsAndConverters const&) is the second conversion operator function;
    // however, it's hidden by the first one.
    Function const converter = type.FindConversionOperator(queryType<bool>());
    KM_TEST_REQUIRED(converter == converters[0]);
  }

  {
    // There's no conversion operator to float.
    Function const constructor = type.FindConversionOperator(queryType<float>());
    KM_TEST_REQUIRED(!constructor.IsValid());
  }
}

// Test that reflected conversion operator functions can be retrieved by signature using the FindConversionOperators() method.
KM_TEST("KM/RTTI/Type/FindConversionOperators")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Type const type = queryType<TestConstructorsAndConverters>();
  std::vector<Function> const converters = type.GetConversionOperators();
  KM_TEST_REQUIRED(converters.size() == 2);

  {
    // operator bool() const is the first conversion operator function.
    // static bool ExternalBoolConverter(TestConstructorsAndConverters const&) is the second conversion operator function.
    auto const signature = makeCvrTypeArray<float>();
    std::vector<Function> const result = type.FindConversionOperators(queryType<bool>());
    KM_TEST_REQUIRED(areSpansEqual<Function const>(ToSpan(result), ToSpan(std::array<Function, 2>{
      converters[0],
      converters[1]
    })));
  }

  {
    // There's no conversion operator to float.
    std::vector<Function> const result = type.FindConversionOperators(queryType<float>());
    KM_TEST_REQUIRED(result.empty());
  }
}

//! @brief Enum type with enumerators used in RTTI unit tests.
enum class TestEnumWithEnumerators : int16_t
{
  TestValueA = 0,
  TestValueB,
  TestValueC = 42,
  AnotherValue,
  UnregisteredValue = 127
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestEnumWithEnumerators, type)
{
  using namespace std::string_view_literals;

  type.AddData<default_data::Label>("Test Enum With Enumerators");
  type.AddData<default_data::Description>("Enum type with enumerators used in RTTI unit tests.");
  type.AddEnumerators({ {
    { TestEnumWithEnumerators::TestValueA,   "TestValueA"sv   },
    { TestEnumWithEnumerators::TestValueB,   "TestValueB"sv   },
    { TestEnumWithEnumerators::TestValueC,   "TestValueC"sv   },
    { TestEnumWithEnumerators::AnotherValue, "AnotherValue"sv }
  } });
}

template<typename TEnum>
bool CheckEnumeratorValue(Type t_type, size_t t_enumeratorIndex, TEnum t_expectedValue)
{
  Object const value = t_type.GetEnumeratorValue(t_enumeratorIndex);
  if (value.GetType() != queryType<TEnum>())
  {
    return false;
  }

  auto const pValue = value.Cast<TEnum const>();
  return (pValue && (*pValue == t_expectedValue));
}

// Test that it's possible to add enumerators to an enum type T via NativeTypeInfoExtender<T> and that
// the info about them (values and names) can be retrieved correctly.
KM_TEST("KM/RTTI/Type/Enumerators")
{
  using namespace std::string_view_literals;

  System const rttiSystem;

  Type const type = queryType<TestEnumWithEnumerators>();
  KM_TEST_REQUIRED(type.IsEnum());
  KM_TEST_REQUIRED(type.GetEnumeratorsCount() == 4);
  KM_TEST_REQUIRED(CheckEnumeratorValue(type, 0, TestEnumWithEnumerators::TestValueA));
  KM_TEST_REQUIRED(CheckEnumeratorValue(type, 1, TestEnumWithEnumerators::TestValueB));
  KM_TEST_REQUIRED(CheckEnumeratorValue(type, 2, TestEnumWithEnumerators::TestValueC));
  KM_TEST_REQUIRED(CheckEnumeratorValue(type, 3, TestEnumWithEnumerators::AnotherValue));
  KM_TEST_REQUIRED(type.GetEnumeratorName(0) == "TestValueA"sv);
  KM_TEST_REQUIRED(type.GetEnumeratorName(1) == "TestValueB"sv);
  KM_TEST_REQUIRED(type.GetEnumeratorName(2) == "TestValueC"sv);
  KM_TEST_REQUIRED(type.GetEnumeratorName(3) == "AnotherValue"sv);
}

//! @brief Test function used in RTTI unit tests for pointer types.
static bool functionPointerTest(int)
{
  return false;
}

// Test that dereferenceable pointer types can be dereferenced using the Type::Dereference() API family.
KM_TEST("KM/RTTI/Type/Dereference")
{
  System const rttiSystem;

  {
    // Pointer to non-const.
    Type const type = queryType<int*>();
    KM_TEST_REQUIRED(type.IsPointer());
    KM_TEST_REQUIRED(type.CanBeDereferenced());
    KM_TEST_REQUIRED(!type.GetPointeeType().IsConst());
    KM_TEST_REQUIRED(!type.GetPointeeType().IsVolatile());

    int value{};
    int* const pValue = &value;

    void* const pResult = type.Dereference(&pValue);
    KM_TEST_REQUIRED(pResult == &value);

    void const* const pConstResult = type.ConstDereference(&pValue);
    KM_TEST_REQUIRED(pConstResult == &value);
  }

  {
    // Pointer to const.
    Type const type = queryType<float const*>();
    KM_TEST_REQUIRED(type.IsPointer());
    KM_TEST_REQUIRED(type.CanBeDereferenced());
    KM_TEST_REQUIRED(type.GetPointeeType().IsConst());
    KM_TEST_REQUIRED(!type.GetPointeeType().IsVolatile());

    float const value{};
    float const* const pValue = &value;

    // Pointer to const cannot be dereferenced with Dereference().
    void* const pResult = type.Dereference(&pValue);
    KM_TEST_REQUIRED(pResult == nullptr);

    void const* const pConstResult = type.ConstDereference(&pValue);
    KM_TEST_REQUIRED(pConstResult == &value);
  }

  {
    // Pointers to function cannot be dereferenced.
    Type const type = queryType<bool(*)(int)>();
    KM_TEST_REQUIRED(type.IsPointer());
    KM_TEST_REQUIRED(!type.CanBeDereferenced());

    bool(* const pValue)(int) = std::addressof(functionPointerTest);

    void* const pResult = type.Dereference(&pValue);
    KM_TEST_REQUIRED(pResult == nullptr);

    void const* const pConstResult = type.ConstDereference(&pValue);
    KM_TEST_REQUIRED(pConstResult == nullptr);
  }

  {
    // void* cannot be dereferenced.
    Type const type = queryType<void*>();
    KM_TEST_REQUIRED(type.IsPointer());
    KM_TEST_REQUIRED(!type.CanBeDereferenced());

    // We need a non-nullptr pValue so that we can verify that it cannot be dereferenced.
    int value{};
    void* const pValue = &value;

    void* const pResult = type.Dereference(&pValue);
    KM_TEST_REQUIRED(pResult == nullptr);

    void const* const pConstResult = type.ConstDereference(&pValue);
    KM_TEST_REQUIRED(pConstResult == nullptr);
  }

  {
    // Dereferencing a nullptr will give nullptr.
    Type const type = queryType<int*>();
    KM_TEST_REQUIRED(type.IsPointer());
    KM_TEST_REQUIRED(type.CanBeDereferenced());
    KM_TEST_REQUIRED(!type.GetPointeeType().IsConst());
    KM_TEST_REQUIRED(!type.GetPointeeType().IsVolatile());

    int* const pValue = nullptr;

    void* const pResult = type.Dereference(&pValue);
    KM_TEST_REQUIRED(pResult == nullptr);

    void const* const pConstResult = type.ConstDereference(&pValue);
    KM_TEST_REQUIRED(pConstResult == nullptr);
  }

}

// @todo More CvrType tests.

KM_TYPED_TEST(CvrTypeNativeTypesProperties, "KM/RTTI/CvrType/NativeTypesProperties")
{
  System const rttiSystem;

  CvrType const type = queryCvrType<KM_TEST_TYPE>();

  using T = KM_TEST_TYPE;

  KM_TEST_REQUIRED(type.IsValid());
  KM_TEST_REQUIRED(type.GetUnqualifiedType() == queryType<std::remove_cv_t<std::remove_reference_t<T>>>());
  KM_TEST_REQUIRED(type.IsConst() == std::is_const_v<std::remove_reference_t<T>>);
  KM_TEST_REQUIRED(type.IsVolatile() == std::is_volatile_v<std::remove_reference_t<T>>);
  KM_TEST_REQUIRED(type.IsReference() == std::is_reference_v<T>);
  KM_TEST_REQUIRED(type.IsLValueReference() == std::is_lvalue_reference_v<T>);
  KM_TEST_REQUIRED(type.IsRValueReference() == std::is_rvalue_reference_v<T>);
}
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, void)
// Test every possible combination of cvr qualifiers.
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, float)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, const float)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, volatile float)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, const volatile float)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, float&)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, const float&)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, volatile float&)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, const volatile float&)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, float&&)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, const float&&)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, volatile float&&)
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, const volatile float&&)
}
