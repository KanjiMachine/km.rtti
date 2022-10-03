//!
//! @file   UnitTests.cc
//! @author KanjiMachine
//! @brief  Unit tests for KM.RTTI.
//!

#include "Utils.h"

// KM.Common
#include <KM/Span.h>
#include <KM/SpanUtils.h>
#include <KM/Traits.h>

// KM.RTTI
#include <KM/RTTI/DefaultData.h>
#include <KM/RTTI/Extenders/NativeTypeInfoExtender.h>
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
};

//! @brief Struct used as base class for RTTI unit tests.
struct TestBaseStructB
{
  float b;
};

//! @brief Derived struct for RTTI unit tests.
struct TestDerivedStruct : TestBaseStructA, TestBaseStructB
{
  bool c;
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestDerivedStruct, type)
{
  type.AddData<default_data::Label>("Test Derived Struct");
  type.AddData<default_data::Description>("Derived struct for RTTI unit tests.");
  type.AddData<default_data::PersistentId>("d4d04c2b-7fb7-4254-9a6d-c592eadecaae"_uuid);
  type.AddBaseClasses<TestBaseStructA, TestBaseStructB>();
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

// @todo Test for Type::FindVariable().
// @todo Test for Type::FindFunction().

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
