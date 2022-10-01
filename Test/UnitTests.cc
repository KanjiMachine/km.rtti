//!
//! @file   UnitTests.cc
//! @author KanjiMachine
//! @brief  Unit tests for KM.RTTI.
//!

#include "Utils.h"

// KM.Common
#include <KM/Traits.h>

// KM.RTTI
#include <KM/RTTI/Extenders/FormalArgumentInfoExtender.h>
#include <KM/RTTI/Extenders/FunctionInfoExtender.h>
#include <KM/RTTI/Extenders/NativeTypeInfoExtender.h>
#include <KM/RTTI/Extenders/VariableInfoExtender.h>
#include <KM/RTTI/Function.h>
#include <KM/RTTI/Object.h>
#include <KM/RTTI/Registry.h>
#include <KM/RTTI/System.h>
#include <KM/RTTI/Type.h>
#include <KM/RTTI/Info/TypeInfo.h>
#include <KM/RTTI/Variable.h>

// KM.Test
#include <KM/Test/Test.h>

// C++
#include <memory>
#include <new>
#include <type_traits>

// @todo Split the tests into multiple files. Each sub-category should have its own file.

namespace km::rtti::test
{
using namespace km::test;

////! @brief Struct used in RTTI unit tests for base types.
//struct TestDerivedStructB : TestStruct, TestBaseStructB
//{
//  bool yes = true;
//  const short no = 0;
//  inline static int myStatic = 42;
//
//  int MyFunc(bool t_yeah) const
//  {
//    return t_yeah ? 42 : -3;
//  }
//};
//
//KM_RTTI_EXTEND_NATIVE_TYPE(TestDerivedStructB, extender)
//{
//  using namespace std::string_view_literals;
//
//  extender.AddData<default_data::Label>("Test Derived Struct B");
//  extender.AddData<default_data::Description>("Struct used in RTTI unit tests for base types and other reflected properties.");
//  extender.AddData<default_data::PersistentId>("d4d04c2b-7fb7-4254-9a6d-c592eadecaae"_uuid);
//  extender.AddBaseClasses<TestStruct, TestBaseStructB>();
//  extender.AddCustomData("8799bc70-81bb-4892-ae9e-cae1fb70e9b0"_uuid, Object::MakeCopy(int(42)));
//
//  if (auto variable = extender.AddVariable<&TestDerivedStructB::yes>("yes"sv))
//  {
//    variable.AddData<default_data::Label>("Yes");
//    variable.AddData<default_data::Description>("Test reflected variable.");
//    variable.AddData<default_data::PersistentId>("145162bd-9906-45f0-958a-d5b0ed1736a8"_uuid);
//  }
//  if (auto variable = extender.AddVariable<&TestDerivedStructB::no>("no"sv))
//  {
//    variable.AddData<default_data::Label>("No");
//    variable.AddData<default_data::Description>("Another test reflected variable.");
//    variable.AddData<default_data::PersistentId>("68d5f7f5-0fb2-461a-b35c-154e9e2d79ef"_uuid);
//  }
//  if (auto variable = extender.AddVariable<&TestDerivedStructB::myStatic>("myStatic"sv))
//  {
//    variable.AddData<default_data::Label>("My Static");
//    variable.AddData<default_data::Description>("Test reflected static variable.");
//    variable.AddData<default_data::PersistentId>("343b7e93-d245-4073-99b5-91e9b95eff9c"_uuid);
//  }
//
//  if (auto function = extender.AddFunction<&TestDerivedStructB::MyFunc>("MyFunc"sv))
//  {
//    function.AddData<default_data::Label>("My Func");
//    function.AddData<default_data::Description>("Test reflected non-static const function.");
//  }
//}

// Test that a System can be created that IsReady() returns true only when there's a System.
KM_TEST("KM/RTTI/SystemReady")
{
  KM_TEST_REQUIRED(!isSystemReady());

  {
    System rttiSystem;
    KM_TEST_REQUIRED(isSystemReady());
  }

  KM_TEST_REQUIRED(!isSystemReady());
}

// Test that a System can be re-created after the previous one has been destroyed.
KM_TEST("KM/RTTI/MultipleSystems")
{
  KM_TEST_REQUIRED(!isSystemReady());

  {
    System rttiSystem;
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
KM_TEST("KM/RTTI/MultipleSystemsAtSameTime")
{
  KM_TEST_REQUIRED(!isSystemReady());

  {
    System rttiSystem;
    const Registry& globalRegistry = global_registry::get();

    KM_TEST_REQUIRED(isSystemReady());

    {
      System anotherRttiSystem;
      KM_TEST_REQUIRED(isSystemReady());

      const Registry& globalRegistry2 = global_registry::get();
      KM_TEST_REQUIRED(&globalRegistry == &globalRegistry2);
    }

    KM_TEST_REQUIRED(isSystemReady());

    const Registry& globalRegistry3 = global_registry::get();
    KM_TEST_REQUIRED(&globalRegistry == &globalRegistry3);
  }

  KM_TEST_REQUIRED(!isSystemReady());
}

// Test if TypeInfo objects created on the stack after the System object are successfully registered in the global registry.
// Also check that, when the TypeInfo object is destroyed, it is correctly removed from the global registry.
KM_TEST("KM/RTTI/TypeInfoOnStack")
{
  System rttiSystem;
  const size_t typesCount = global_registry::getTypes().size();

  Type type;

  {
    info::TypeInfo typeInfo(info::TypeInfo::ECategory::Void);
    type = Type(&typeInfo);

    {
      Span<Type const> const span = global_registry::getTypes();
      // There should be one more type.
      KM_TEST_REQUIRED(span.size() == (typesCount + 1));
      // The type must be somewhere in the global registry.
      KM_TEST_REQUIRED(std::find(span.cbegin(), span.cend(), type) != span.cend());
    }
  }

  // type's pointer is now stale, but we can still use it as long as it's never dereferenced.
  // Comparing two Type objects for equality doesn't dereference the pointer.

  {
    Span<Type const> const span = global_registry::getTypes();
    // The type should be gone now.
    KM_TEST_REQUIRED(span.size() == typesCount);
    KM_TEST_REQUIRED(std::find(span.cbegin(), span.cend(), type) == span.cend());
  }
}

// Same as TypeInfoOnStack, but the TypeInfo object is created on the heap instead.
KM_TEST("KM/RTTI/TypeInfoOnHeap")
{
  System rttiSystem;
  const size_t typesCount = global_registry::getTypes().size();

  auto pTypeInfo = std::make_unique<info::TypeInfo>(info::TypeInfo::ECategory::Void);
  const Type type(pTypeInfo.get());

  {
    Span<Type const> const span = global_registry::getTypes();
    // There should be one more type.
    KM_TEST_REQUIRED(span.size() == (typesCount + 1));
    // The type must be somewhere in the global registry.
    KM_TEST_REQUIRED(std::find(span.cbegin(), span.cend(), type) != span.cend());
  }

  pTypeInfo.reset();
  // type's pointer is now stale, but we can still use it as long as it's never dereferenced.
  // Comparing two Type objects for equality doesn't dereference the pointer.

  {
    Span<Type const> const span = global_registry::getTypes();
    // The type should be gone now.
    KM_TEST_REQUIRED(span.size() == typesCount);
    KM_TEST_REQUIRED(std::find(span.cbegin(), span.cend(), type) == span.cend());
  }
}

// Test the IsValid() and Invalid() methods of Type.
KM_TEST("KM/RTTI/Type/Invalid")
{
  System rttiSystem;

  Type invalidType;
  Type invalidType2 = Type::Invalid();
  KM_TEST_REQUIRED(!invalidType.IsValid());
  KM_TEST_REQUIRED(!invalidType2.IsValid());
  KM_TEST_REQUIRED(invalidType == invalidType2);
}

// Test that the Type object returned by queryType() is valid.
// Also check that the type is in the global registry.
KM_TEST("KM/RTTI/Type/QueryType")
{
  System rttiSystem;

  const Type voidType = queryType<void>();
  KM_TEST_REQUIRED(voidType.IsValid());
  KM_TEST_REQUIRED(voidType != Type::Invalid());

  Span<Type const> const span = global_registry::getTypes();
  KM_TEST_REQUIRED(std::find(span.cbegin(), span.cend(), voidType) != span.cend());
}

// Test that multiple calls to queryType() with the same type return equivalent Type objects.
KM_TEST("KM/RTTI/Type/QuerySame")
{
  System rttiSystem;

  const Type intType1 = queryType<int>();
  const Type intType2 = queryType<int>();
  KM_TEST_REQUIRED(intType1.IsValid());
  KM_TEST_REQUIRED(intType2.IsValid());
  KM_TEST_REQUIRED(intType1 == intType2);
}

//! @brief Test enum used in RTTI unit tests.
enum class TestEnum : uint16_t {};

//! @brief Test struct used in RTTI unit tests.
struct TestStruct {};

// Test that multiple calls to queryType() with different types return different Type objects.
KM_TEST("KM/RTTI/Type/QueryDifferent")
{
  System rttiSystem;

  const Type voidType = queryType<void>();
  const Type charType = queryType<char>();
  const Type charPointerType = queryType<char*>();
  const Type floatType = queryType<float>();
  const Type testEnumType = queryType<TestEnum>();
  const Type testStructType = queryType<TestStruct>();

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
  System rttiSystem;

  const Type intType = queryType<int>();
  const Type intConstType = queryType<int const>();
  const Type intVolatileType = queryType<int volatile>();
  const Type intConstVolatileType = queryType<int const volatile>();

  const Type intLReferenceType = queryType<int&>();
  const Type intConstLReferenceType = queryType<int const&>();
  const Type intVolatileLReferenceType = queryType<int volatile&>();
  const Type intConstVolatileLReferenceType = queryType<int const volatile&>();

  const Type intRReferenceType = queryType<int&&>();
  const Type intConstRReferenceType = queryType<int const&&>();
  const Type intVolatileRReferenceType = queryType<int volatile&&>();
  const Type intConstVolatileRReferenceType = queryType<int const volatile&&>();

  const Type intPointerType = queryType<int*>();
  const Type intArrayUnboundType = queryType<int[]>();
  const Type intArray4Type = queryType<int[4]>();

  const Type intConstPointerType = queryType<int const*>();
  const Type intConstArrayUnboundType = queryType<int const []>();
  const Type intConstArray7Type = queryType<int const [7]>();

  const Type intVolatilePointerType = queryType<int volatile*>();
  const Type intVolatileArrayUnboundType = queryType<int volatile[]>();
  const Type intVolatileArray3Type = queryType<int volatile[3]>();

  const Type intConstVolatilePointerType = queryType<int const volatile*>();
  const Type intConstVolatileArrayUnboundType = queryType<int const volatile[]>();
  const Type intConstVolatileArray2Type = queryType<int const volatile[2]>();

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

// Test that the info provided by queryType<T>() is correct for various native C++ types.
KM_TYPED_TEST(NativeTypesProperties, "KM/RTTI/Type/NativeTypesProperties")
{
  System rttiSystem;

  const Type type = queryType<THIS_TYPE>();

  using T = std::remove_cv_t<std::remove_reference_t<THIS_TYPE>>;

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
  KM_TEST_REQUIRED(type.IsDestructible() == std::is_destructible_v<T>);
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
  KM_TEST_REQUIRED(areSpansEqual<const CvrType>(type.GetArgumentTypes(), expectedArgumentTypes));
}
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
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, void*)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, bool(int))
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, TestEnum)
KM_TYPED_TEST_INSTANCE(NativeTypesProperties, TestStruct)

struct TestBaseStructA
{
  double a;
};

struct TestBaseStructB
{
  float b;
};

struct TestDerivedStruct : TestBaseStructA, TestBaseStructB
{
  bool c;
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestDerivedStruct, type)
{
  type.AddData<default_data::Label>("Test Derived Struct");
  type.AddData<default_data::Description>("Struct used in RTTI unit tests for base types.");
  type.AddData<default_data::PersistentId>("d4d04c2b-7fb7-4254-9a6d-c592eadecaae"_uuid);
  type.AddBaseClasses<TestBaseStructA, TestBaseStructB>();
}

// Test that it's possible to add base types info for T via NativeTypeInfoExtender<T> and that
// the info can be retrieved correctly.
KM_TEST("KM/RTTI/Type/BaseTypes")
{
  System rttiSystem;

  const Type type = queryType<TestDerivedStruct>();
  KM_TEST_REQUIRED(type.GetBaseClassesCount() == 2);
  KM_TEST_REQUIRED(type.GetBaseClass(0) == queryType<TestBaseStructA>());
  KM_TEST_REQUIRED(type.GetBaseClass(1) == queryType<TestBaseStructB>());
}

// Test that cast to base/derived works properly for types with base types info.
KM_TEST("KM/RTTI/Type/BaseDerivedCast")
{
  System rttiSystem;

  TestDerivedStruct derived;
  KM_TEST_REQUIRED(queryType<TestDerivedStruct>().CastToBase(queryType<TestBaseStructA>(), &derived) == &static_cast<TestBaseStructA&>(derived));
  KM_TEST_REQUIRED(queryType<TestBaseStructA>().CastToDerived(queryType<TestDerivedStruct>(), &static_cast<TestBaseStructA&>(derived)) == &derived);
  KM_TEST_REQUIRED(queryType<TestDerivedStruct>().CastToBase(queryType<TestBaseStructB>(), &derived) == &static_cast<TestBaseStructB&>(derived));
  KM_TEST_REQUIRED(queryType<TestBaseStructB>().CastToDerived(queryType<TestDerivedStruct>(), &static_cast<TestBaseStructB&>(derived)) == &derived);
}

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

  type.AddData<default_data::Label>("Test Enum B");
  type.AddData<default_data::Description>("Enum used in RTTI unit tests for enumerators.");
  type.AddEnumerators({ {
    { TestEnumWithEnumerators::TestValueA,   "TestValueA"sv   },
    { TestEnumWithEnumerators::TestValueB,   "TestValueB"sv   },
    { TestEnumWithEnumerators::TestValueC,   "TestValueC"sv   },
    { TestEnumWithEnumerators::AnotherValue, "AnotherValue"sv }
  } });
}

template<typename EnumType>
bool CheckEnumeratorValue(Type t_type, size_t t_enumeratorIndex, EnumType t_expectedValue)
{
  const Object value = t_type.GetEnumeratorValue(t_enumeratorIndex);
  if (value.GetType() != queryType<EnumType>())
  {
    return false;
  }

  const EnumType* const pValue = value.Cast<EnumType>();
  return (pValue && (*pValue == t_expectedValue));
}

// Test that it's possible to add enumerators to an enum type T via NativeTypeInfoExtender<T> and that
// the info about them (values and names) can be retrieved correctly.
KM_TEST("KM/RTTI/Type/Enumerators")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  const Type type = queryType<TestEnumWithEnumerators>();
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

// @todo CvrType tests.

KM_TYPED_TEST(CvrTypeNativeTypesProperties, "KM/RTTI/CvrType/NativeTypesProperties")
{
  System rttiSystem;

  const CvrType type = queryCvrType<THIS_TYPE>();

  using T = THIS_TYPE;

  KM_TEST_REQUIRED(type.IsValid());
  KM_TEST_REQUIRED(type.GetUnqualifiedType() == queryType<std::remove_cv_t<std::remove_reference_t<T>>>());
  KM_TEST_REQUIRED(type.IsConst() == std::is_const_v<std::remove_reference_t<T>>);
  KM_TEST_REQUIRED(type.IsVolatile() == std::is_volatile_v<std::remove_reference_t<T>>);
  KM_TEST_REQUIRED(type.IsReference() == std::is_reference_v<T>);
  KM_TEST_REQUIRED(type.IsLValueReference() == std::is_lvalue_reference_v<T>);
  KM_TEST_REQUIRED(type.IsRValueReference() == std::is_rvalue_reference_v<T>);
}
KM_TYPED_TEST_INSTANCE(CvrTypeNativeTypesProperties, void)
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

// Test that a default constructed Object is invalid.
// Its type must be also invalid and it must be neither const nor a reference.
KM_TEST("KM/RTTI/Object/Empty")
{
  System rttiSystem;

  const Object object;
  KM_TEST_REQUIRED(object.IsEmpty());
  KM_TEST_REQUIRED(!object.GetType().IsValid());
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
}

//! @brief Non-default-constructible test type.
struct TestNoDefaultConstructor
{
  TestNoDefaultConstructor() = delete;
  TestNoDefaultConstructor(const TestNoDefaultConstructor&) = default;
  TestNoDefaultConstructor(TestNoDefaultConstructor&&) = default;
  ~TestNoDefaultConstructor() = default;
  TestNoDefaultConstructor& operator=(const TestNoDefaultConstructor&) = default;
  TestNoDefaultConstructor& operator=(TestNoDefaultConstructor&&) = default;
};

//! @brief Non-copy-constructible test type.
struct TestNoCopyConstructor
{
  TestNoCopyConstructor() = default;
  TestNoCopyConstructor(const TestNoCopyConstructor&) = delete;
  TestNoCopyConstructor(TestNoCopyConstructor&&) = default;
  ~TestNoCopyConstructor() = default;
  TestNoCopyConstructor& operator=(const TestNoCopyConstructor&) = default;
  TestNoCopyConstructor& operator=(TestNoCopyConstructor&&) = default;
};

//! @brief Non-move-constructible test type.
struct TestNoMoveConstructor
{
  TestNoMoveConstructor() = default;
  TestNoMoveConstructor(const TestNoMoveConstructor&) = default;
  TestNoMoveConstructor(TestNoMoveConstructor&&) = delete;
  ~TestNoMoveConstructor() = default;
  TestNoMoveConstructor& operator=(const TestNoMoveConstructor&) = default;
  TestNoMoveConstructor& operator=(TestNoMoveConstructor&&) = default;
};

//! @brief Non-destructible test type.
struct TestNoDestructor
{
  TestNoDestructor() = default;
  TestNoDestructor(const TestNoDestructor&) = default;
  TestNoDestructor(TestNoDestructor&&) = default;
  ~TestNoDestructor() = delete;
  TestNoDestructor& operator=(const TestNoDestructor&) = default;
  TestNoDestructor& operator=(TestNoDestructor&&) = default;
};

struct TestNoCopyAssign
{
  TestNoCopyAssign() = default;
  TestNoCopyAssign(const TestNoCopyAssign&) = default;
  TestNoCopyAssign(TestNoCopyAssign&&) = default;
  ~TestNoCopyAssign() = default;

  TestNoCopyAssign& operator=(const TestNoCopyAssign&) = delete;
  TestNoCopyAssign& operator=(TestNoCopyAssign&&) = default;
};

struct TestNoMoveAssign
{
  TestNoMoveAssign() = default;
  TestNoMoveAssign(const TestNoMoveAssign&) = default;
  TestNoMoveAssign(TestNoMoveAssign&&) = default;
  ~TestNoMoveAssign() = default;

  TestNoMoveAssign& operator=(const TestNoMoveAssign&) = default;
  TestNoMoveAssign& operator=(TestNoMoveAssign&&) = delete;
};

// Test that an object created with default initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
KM_TEST("KM/RTTI/Object/DefaultConstruct")
{
  System rttiSystem;

  Object object = Object::MakeDefault<int>();
  KM_TEST_REQUIRED(!object.IsEmpty());
  KM_TEST_REQUIRED(object.GetType() == queryType<int>());
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<int>() != nullptr);
  KM_TEST_REQUIRED(object.Cast<const int>() != nullptr);

  // These cases should fail.
  Object anotherObject;
  // - Invalid type.
  KM_TEST_REQUIRED(!anotherObject.Create(kDefaultConstruct, Type()));
  // - Non default-constructible type.
  KM_TEST_REQUIRED(!anotherObject.Create(kDefaultConstruct, queryType<TestNoDefaultConstructor>()));
  // - Non destructible type.
  KM_TEST_REQUIRED(!anotherObject.Create(kDefaultConstruct, queryType<TestNoDestructor>()));
  // - Already created.
  KM_TEST_REQUIRED(!object.Create(kDefaultConstruct, queryType<int>()));
}

// Test that an object created with value initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to a value-initialized object of that type.
KM_TEST("KM/RTTI/Object/ValueConstruct")
{
  System rttiSystem;

  Object object = Object::MakeValue<int>();
  KM_TEST_REQUIRED(!object.IsEmpty());
  KM_TEST_REQUIRED(object.GetType() == queryType<int>());
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<int>() != nullptr);
  KM_TEST_REQUIRED(object.Cast<const int>() != nullptr);
  // Value initialization check.
  KM_TEST_REQUIRED(*object.Cast<const int>() == int{});

  // These cases should fail.
  Object anotherObject;
  // - Invalid type.
  KM_TEST_REQUIRED(!anotherObject.Create(kValueConstruct, Type()));
  // - Non default-constructible type.
  KM_TEST_REQUIRED(!anotherObject.Create(kValueConstruct, queryType<TestNoDefaultConstructor>()));
  // - Non destructible type.
  KM_TEST_REQUIRED(!anotherObject.Create(kValueConstruct, queryType<TestNoDestructor>()));
  // - Already created.
  KM_TEST_REQUIRED(!object.Create(kValueConstruct, queryType<int>()));
}

// Test that an object created with copy initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to the reference object's value.
KM_TEST("KM/RTTI/Object/CopyConstruct")
{
  System rttiSystem;

  float source = 42.f;
  Object object = Object::MakeCopy(source);
  KM_TEST_REQUIRED(!object.IsEmpty());
  KM_TEST_REQUIRED(object.GetType() == queryType<decltype(source)>());
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<decltype(source)>() != nullptr);
  KM_TEST_REQUIRED(object.Cast<const decltype(source)>() != nullptr);
  // Copy initialization check.
  KM_TEST_REQUIRED(*object.Cast<const decltype(source)>() == source);

  // These cases should fail.
  Object anotherObject;
  // - Invalid type.
  KM_TEST_REQUIRED(!anotherObject.Create(kCopyConstruct, Type(), &source));
  // - Invalid pointer.
  KM_TEST_REQUIRED(!anotherObject.Create(kCopyConstruct, queryType<int>(), nullptr));
  // - Non copy-constructible type.
  KM_TEST_REQUIRED(!anotherObject.Create(kCopyConstruct, queryType<TestNoCopyConstructor>(), &source));
  // - Non destructible type.
  KM_TEST_REQUIRED(!anotherObject.Create(kCopyConstruct, queryType<TestNoDestructor>(), &source));
  // - Already created.
  KM_TEST_REQUIRED(!object.Create(kCopyConstruct, source));
}

// Test that an object created with move initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to the reference object's value before the move.
KM_TEST("KM/RTTI/Object/MoveConstruct")
{
  System rttiSystem;

  char source = 'Z';
  const decltype(source) referenceValue = source;
  Object object = Object::MakeMove(std::move(source));
  KM_TEST_REQUIRED(!object.IsEmpty());
  KM_TEST_REQUIRED(object.GetType() == queryType<decltype(source)>());
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<decltype(source)>() != nullptr);
  KM_TEST_REQUIRED(object.Cast<const decltype(source)>() != nullptr);
  // Move initialization check.
  KM_TEST_REQUIRED(*object.Cast<const decltype(source)>() == referenceValue);

  // These cases should fail.
  Object anotherObject;
  char anotherSource = 'N';
  // - Invalid type.
  KM_TEST_REQUIRED(!anotherObject.Create(kMoveConstruct, Type(), &anotherSource));
  // - Invalid pointer.
  KM_TEST_REQUIRED(!anotherObject.Create(kMoveConstruct, queryType<int>(), nullptr));
  // - Non move-constructible type.
  KM_TEST_REQUIRED(!anotherObject.Create(kMoveConstruct, queryType<TestNoMoveConstructor>(), &anotherSource));
  // - Non destructible type.
  KM_TEST_REQUIRED(!anotherObject.Create(kMoveConstruct, queryType<TestNoDestructor>(), &anotherSource));
  // - Already created.
  KM_TEST_REQUIRED(!object.Create(kMoveConstruct, std::move(anotherSource)));
}

// Test that an object created as a reference to an existing value of
// type T holds a reference of type T to that value, with the same constness
// as the passed reference.
KM_TEST("KM/RTTI/Object/Reference")
{
  System rttiSystem;

  // Reference to non-const object is non-const.
  bool source = true;
  Object object = Object::MakeReference(source);
  KM_TEST_REQUIRED(!object.IsEmpty());
  KM_TEST_REQUIRED(object.GetType() == queryType<decltype(source)>());
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(object.IsReference());
  KM_TEST_REQUIRED(object.Cast<decltype(source)>() == &source);
  KM_TEST_REQUIRED(object.Cast<const decltype(source)>() == &source);

  // Reference to const object is const.
  const double constSource = 3.14;
  Object constObject = Object::MakeReference(constSource);
  KM_TEST_REQUIRED(!constObject.IsEmpty());
  KM_TEST_REQUIRED(constObject.GetType() == queryType<decltype(constSource)>());
  KM_TEST_REQUIRED(constObject.IsConst());
  KM_TEST_REQUIRED(constObject.IsReference());
  KM_TEST_REQUIRED(constObject.Cast<std::remove_const_t<decltype(constSource)>>() == nullptr);
  KM_TEST_REQUIRED(constObject.Cast<const decltype(constSource)>() == &constSource);

  // Reference to non-destructible type is allowed.
  Object nonDestructibleObject;
  // The pointer being passed here has the wrong type, but it's not an issue as long
  // as it's not dereferenced; we can still compare the value of the pointer itself.
  KM_TEST_REQUIRED(nonDestructibleObject.Create(kReferenceConstruct, queryType<TestNoDestructor>(), &source));
  KM_TEST_REQUIRED(nonDestructibleObject.Cast<TestNoDestructor>() == reinterpret_cast<TestNoDestructor*>(&source));
  KM_TEST_REQUIRED(nonDestructibleObject.Destroy());

  // These cases should fail.
  Object anotherObject;
  // - Invalid type.
  KM_TEST_REQUIRED(!anotherObject.Create(kReferenceConstruct, Type(), &source));
  // - Invalid pointer.
  KM_TEST_REQUIRED(!anotherObject.Create(kReferenceConstruct, queryType<int>(), nullptr));
  // - Already created.
  KM_TEST_REQUIRED(!object.Create(kReferenceConstruct, source));
}

// Test that an object created as a const reference to an existing value of
// type T holds a const reference of type T to that value.
KM_TEST("KM/RTTI/Object/ConstReference")
{
  System rttiSystem;

  // Const reference to object is const.
  TestEnum source{};
  Object object = Object::MakeConstReference(source);
  KM_TEST_REQUIRED(!object.IsEmpty());
  KM_TEST_REQUIRED(object.GetType() == queryType<decltype(source)>());
  KM_TEST_REQUIRED(object.IsConst());
  KM_TEST_REQUIRED(object.IsReference());
  KM_TEST_REQUIRED(object.Cast<decltype(source)>() == nullptr);
  KM_TEST_REQUIRED(object.Cast<const decltype(source)>() == &source);

  // Const reference to non-destructible type is allowed.
  Object nonDestructibleObject;
  KM_TEST_REQUIRED(nonDestructibleObject.Create(kConstReferenceConstruct, queryType<TestNoDestructor>(), &source));
  KM_TEST_REQUIRED(nonDestructibleObject.Cast<const TestNoDestructor>() == reinterpret_cast<const TestNoDestructor*>(&source));
  KM_TEST_REQUIRED(nonDestructibleObject.Destroy());

  // These cases should fail.
  Object anotherObject;
  // - Invalid type.
  KM_TEST_REQUIRED(!anotherObject.Create(kConstReferenceConstruct, Type(), &source));
  // - Invalid pointer.
  KM_TEST_REQUIRED(!anotherObject.Create(kConstReferenceConstruct, queryType<int>(), nullptr));
  // - Already created.
  KM_TEST_REQUIRED(!object.Create(kConstReferenceConstruct, source));
}

// Test that an object created with no initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
KM_TEST("KM/RTTI/Object/UninitializedConstruct")
{
  System rttiSystem;

  Object object;
  KM_TEST_REQUIRED(object.Create(kUninitializedConstruct, queryType<double>()));
  KM_TEST_REQUIRED(!object.IsEmpty());
  KM_TEST_REQUIRED(object.GetType() == queryType<double>());
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<double>() != nullptr);
  KM_TEST_REQUIRED(object.Cast<const double>() != nullptr);

  // These cases should fail.
  Object anotherObject;
  // - Invalid type.
  KM_TEST_REQUIRED(!anotherObject.Create(kUninitializedConstruct, Type()));
  // - Already created.
  KM_TEST_REQUIRED(!object.Create(kUninitializedConstruct, queryType<int>()));
}

//! @brief Test type with custom default/copy/move constructor, destructor and copy/move assignment operator.
struct TestCustomOperations
{
  inline static bool s_defaultConstructorInvoked     = false;
  inline static bool s_copyConstructorInvoked        = false;
  inline static bool s_moveConstructorInvoked        = false;
  inline static bool s_destructorInvoked             = false;
  inline static bool s_copyAssignmentOperatorInvoked = false;
  inline static bool s_moveAssignmentOperatorInvoked = false;

  TestCustomOperations()
  {
    s_defaultConstructorInvoked = true;
  }

  TestCustomOperations(const TestCustomOperations&)
  {
    s_copyConstructorInvoked = true;
  }

  TestCustomOperations(TestCustomOperations&&)
  {
    s_moveConstructorInvoked = true;
  }

  ~TestCustomOperations()
  {
    s_destructorInvoked = true;
  }

  TestCustomOperations& operator=(const TestCustomOperations&)
  {
    s_copyAssignmentOperatorInvoked = true;
    return *this;
  }

  TestCustomOperations& operator=(TestCustomOperations&&)
  {
    s_moveAssignmentOperatorInvoked = true;
    return *this;
  }
};

// Test that if a type defines custom constructors, then constructing an object
// of that type invokes the corresponding custom constructor.
KM_TEST("KM/RTTI/Object/CustomConstructors")
{
  System rttiSystem;

  Object object;
  TestCustomOperations value;

  // Both default and value initialization must invoke the custom default constructor.
  TestCustomOperations::s_defaultConstructorInvoked = false;
  KM_TEST_REQUIRED(object.Create<TestCustomOperations>(kDefaultConstruct));
  KM_TEST_REQUIRED(TestCustomOperations::s_defaultConstructorInvoked);
  KM_TEST_REQUIRED(object.Destroy());

  TestCustomOperations::s_defaultConstructorInvoked = false;
  KM_TEST_REQUIRED(object.Create<TestCustomOperations>(kValueConstruct));
  KM_TEST_REQUIRED(TestCustomOperations::s_defaultConstructorInvoked);
  KM_TEST_REQUIRED(object.Destroy());

  TestCustomOperations::s_copyConstructorInvoked = false;
  KM_TEST_REQUIRED(object.Create(kCopyConstruct, value));
  KM_TEST_REQUIRED(TestCustomOperations::s_copyConstructorInvoked);
  KM_TEST_REQUIRED(object.Destroy());

  TestCustomOperations::s_moveConstructorInvoked = false;
  KM_TEST_REQUIRED(object.Create(kMoveConstruct, std::move(value)));
  KM_TEST_REQUIRED(TestCustomOperations::s_moveConstructorInvoked);
  KM_TEST_REQUIRED(object.Destroy());
}

// Test that if a fully initialized object of type T that has a custom destructor
// is destroyed, then its custom destructor is invoked.
KM_TEST("KM/RTTI/Object/CustomDestroyInitialized")
{
  System rttiSystem;

  // Fully initialized with kDefaultConstruct.
  TestCustomOperations::s_destructorInvoked = false;
  {
    Object object;
    object.Create<TestCustomOperations>(kDefaultConstruct);
  }
  KM_TEST_REQUIRED(TestCustomOperations::s_destructorInvoked);

  // Fully initialized with kValueConstruct.
  TestCustomOperations::s_destructorInvoked = false;
  {
    Object object;
    object.Create<TestCustomOperations>(kValueConstruct);
  }
  KM_TEST_REQUIRED(TestCustomOperations::s_destructorInvoked);

  // Fully initialized with kCopyConstruct.
  TestCustomOperations::s_destructorInvoked = false;
  {
    Object object;
    TestCustomOperations value;
    object.Create(kCopyConstruct, value);
  }
  KM_TEST_REQUIRED(TestCustomOperations::s_destructorInvoked);

  // Fully initialized with kMoveConstruct.
  TestCustomOperations::s_destructorInvoked = false;
  {
    Object object;
    TestCustomOperations value;
    object.Create(kMoveConstruct, std::move(value));
  }
  KM_TEST_REQUIRED(TestCustomOperations::s_destructorInvoked);

  // Fully initialize with kUninitializedConstruct + SetInitialized().
  TestCustomOperations::s_destructorInvoked = false;
  {
    Object object;
    object.Create(kUninitializedConstruct, queryType<TestCustomOperations>());

    // Initialize the object by manually invoking its default constructor.
    void* const pObject = object.Cast<TestCustomOperations>();
    KM_TEST_REQUIRED(pObject);
    ::new (pObject) TestCustomOperations;

    object.SetInitialized();
  }
  KM_TEST_REQUIRED(TestCustomOperations::s_destructorInvoked);
}

// Test that if a non-fully initialized object of type T that has a custom destructor
// is destroyed, then its custom destructor is not invoked.
KM_TEST("KM/RTTI/Object/CustomDestroyUninitialized")
{
  System rttiSystem;

  TestCustomOperations::s_destructorInvoked = false;
  {
    Object object;
    object.Create(kUninitializedConstruct, queryType<TestCustomOperations>());
  }
  KM_TEST_REQUIRED(!TestCustomOperations::s_destructorInvoked);
}

// Test that Object::SetConst() marks the object as const.
KM_TEST("KM/RTTI/Object/SetConst")
{
  System rttiSystem;

  Object object = Object::MakeDefault<int>();
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<int>() != nullptr);
  KM_TEST_REQUIRED(object.Cast<const int>() != nullptr);

  object.SetConst();
  KM_TEST_REQUIRED(object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<int>() == nullptr);
  KM_TEST_REQUIRED(object.Cast<const int>() != nullptr);

  // Calling SetConst() twice should have no effect.
  object.SetConst();
  KM_TEST_REQUIRED(object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<int>() == nullptr);
  KM_TEST_REQUIRED(object.Cast<const int>() != nullptr);
}

template<typename T>
static bool CheckObjectValue(const Object& t_object, const T& t_value)
{
  // Type must match exactly.
  if (t_object.GetType() != queryType<T>())
  {
    return false;
  }

  const T* const pValue = t_object.Cast<const T>();
  if (pValue == nullptr)
  {
    return false;
  }

  // Value must be equal.
  return (*pValue == t_value);
}

//! @brief Test struct used in RTTI unit tests for object copy assignment.
struct TestCopyAssign
{
  int value;

  TestCopyAssign(int t_value = 3) :
    value(t_value)
  {
  }

  TestCopyAssign(const TestCopyAssign&) = default;
  TestCopyAssign(TestCopyAssign&&) = delete;
  ~TestCopyAssign() = default;

  TestCopyAssign& operator=(const TestCopyAssign&) = default;
  TestCopyAssign& operator=(TestCopyAssign&&) = delete;

  bool operator==(const TestCopyAssign& t_other) const
  {
    return (value == t_other.value);
  }
};

//! @brief Test struct used in RTTI unit tests for object move assignment.
struct TestMoveAssign
{
  float value;

  static constexpr float kValueAfterMove = 0.f;

  TestMoveAssign(float t_value = 1) :
    value(t_value)
  {
  }

  TestMoveAssign(const TestMoveAssign&) = delete;
  TestMoveAssign(TestMoveAssign&& t_other) noexcept
  {
    value = std::exchange(t_other.value, kValueAfterMove);
  }

  ~TestMoveAssign() = default;

  TestMoveAssign& operator=(const TestMoveAssign&) = delete;
  TestMoveAssign& operator=(TestMoveAssign&& t_other) noexcept
  {
    if (this != &t_other)
    {
      value = std::exchange(t_other.value, kValueAfterMove);
    }

    return *this;
  }

  bool operator==(const TestMoveAssign& t_other) const
  {
    return (value == t_other.value);
  }
};

// Test that a object holding a non-const value of copy-assignable type can be copy-assigned from another (maybe const) object holding a value of the same type.
// In all the other cases the assignment should fail and hold no effect.
KM_TEST("KM/RTTI/Object/CopyAssign")
{
  System rttiSystem;

  KM_TEST_REQUIRED(queryType<TestCopyAssign>().IsCopyAssignable());

  const Object object = Object::MakeDefault<TestCopyAssign>();
  KM_TEST_REQUIRED(CheckObjectValue(object, TestCopyAssign()));

  const Object anotherObject = Object::MakeCopy(TestCopyAssign(42));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject, TestCopyAssign(42)));

  KM_TEST_REQUIRED(object.Assign(kCopyConstruct, anotherObject));
  KM_TEST_REQUIRED(CheckObjectValue(object, TestCopyAssign(42)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject, TestCopyAssign(42)));

  Object anotherConstObject = Object::MakeCopy(TestCopyAssign(7));
  anotherConstObject.SetConst();
  KM_TEST_REQUIRED(CheckObjectValue(anotherConstObject, TestCopyAssign(7)));

  KM_TEST_REQUIRED(object.Assign(kCopyConstruct, anotherConstObject));
  KM_TEST_REQUIRED(CheckObjectValue(object, TestCopyAssign(7)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherConstObject, TestCopyAssign(7)));

  // Assignment to object with const value should not be possible.
  Object constObject = Object::MakeCopy(TestCopyAssign(2));
  constObject.SetConst();
  KM_TEST_REQUIRED(CheckObjectValue(constObject, TestCopyAssign(2)));

  KM_TEST_REQUIRED(!constObject.Assign(kCopyConstruct, anotherObject));
  KM_TEST_REQUIRED(CheckObjectValue(constObject, TestCopyAssign(2)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject, TestCopyAssign(42)));

  KM_TEST_REQUIRED(!constObject.Assign(kCopyConstruct, anotherConstObject));
  KM_TEST_REQUIRED(CheckObjectValue(constObject, TestCopyAssign(2)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherConstObject, TestCopyAssign(7)));

  // Assignment from object with value of different type should not be possible.
  const Object objectWithDifferentType = Object::MakeCopy(int(3));
  KM_TEST_REQUIRED(CheckObjectValue(objectWithDifferentType, int(3)));

  KM_TEST_REQUIRED(!object.Assign(kCopyConstruct, objectWithDifferentType));
  KM_TEST_REQUIRED(CheckObjectValue(object, TestCopyAssign(7)));
  KM_TEST_REQUIRED(CheckObjectValue(objectWithDifferentType, int(3)));

  // Assignment for objects with non-copy-assignable types should fail.
  KM_TEST_REQUIRED(!queryType<TestNoCopyAssign>().IsCopyAssignable());
  const Object nonCopyAssignableObject = Object::MakeDefault<TestNoCopyAssign>();
  const Object otherNonCopyAssignableObject = Object::MakeDefault<TestNoCopyAssign>();
  KM_TEST_REQUIRED(nonCopyAssignableObject.GetType() == queryType<TestNoCopyAssign>());
  KM_TEST_REQUIRED(otherNonCopyAssignableObject.GetType() == queryType<TestNoCopyAssign>());
  KM_TEST_REQUIRED(!nonCopyAssignableObject.Assign(kCopyConstruct, otherNonCopyAssignableObject));
}

// Test that a object holding a non-const value of move-assignable type can be move-assigned from another non-const object holding a value of the same type.
// In all the other cases the assignment should fail and hold no effect.
KM_TEST("KM/RTTI/Object/MoveAssign")
{
  System rttiSystem;

  KM_TEST_REQUIRED(queryType<TestMoveAssign>().IsMoveAssignable());

  const Object object = Object::MakeDefault<TestMoveAssign>();
  KM_TEST_REQUIRED(CheckObjectValue(object, TestMoveAssign()));

  const Object anotherObject = Object::MakeMove(TestMoveAssign(42.f));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject, TestMoveAssign(42.f)));

  KM_TEST_REQUIRED(object.Assign(kMoveConstruct, anotherObject));
  KM_TEST_REQUIRED(CheckObjectValue(object, TestMoveAssign(42.f)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject, TestMoveAssign(TestMoveAssign::kValueAfterMove)));

  // Assignment from object with const value should not be possible.
  Object anotherConstObject = Object::MakeMove(TestMoveAssign(7.f));
  anotherConstObject.SetConst();
  KM_TEST_REQUIRED(CheckObjectValue(anotherConstObject, TestMoveAssign(7.f)));

  KM_TEST_REQUIRED(!object.Assign(kMoveConstruct, anotherConstObject));
  KM_TEST_REQUIRED(CheckObjectValue(object, TestMoveAssign(42.f)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherConstObject, TestMoveAssign(7.f)));

  // Assignment to object with const value should not be possible.
  Object constObject = Object::MakeMove(TestMoveAssign(5.f));
  constObject.SetConst();
  KM_TEST_REQUIRED(CheckObjectValue(constObject, TestMoveAssign(5.f)));

  const Object anotherObject2 = Object::MakeMove(TestMoveAssign(77.f));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject2, TestMoveAssign(77.f)));

  KM_TEST_REQUIRED(!constObject.Assign(kMoveConstruct, anotherObject2));
  KM_TEST_REQUIRED(CheckObjectValue(constObject, TestMoveAssign(5.f)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject2, TestMoveAssign(77.f)));

  KM_TEST_REQUIRED(!constObject.Assign(kMoveConstruct, anotherConstObject));
  KM_TEST_REQUIRED(CheckObjectValue(constObject, TestMoveAssign(5.f)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherConstObject, TestMoveAssign(7.f)));

  // Assignment from object with value of different type should not be possible.
  const Object objectWithDifferentType = Object::MakeMove(char('c'));
  KM_TEST_REQUIRED(CheckObjectValue(objectWithDifferentType, char('c')));

  KM_TEST_REQUIRED(!object.Assign(kMoveConstruct, objectWithDifferentType));
  KM_TEST_REQUIRED(CheckObjectValue(object, TestMoveAssign(42.f)));
  KM_TEST_REQUIRED(CheckObjectValue(objectWithDifferentType, char('c')));

  // Assignment for objects with non-move-assignable types should fail.
  KM_TEST_REQUIRED(!queryType<TestNoMoveAssign>().IsMoveAssignable());
  const Object nonMoveAssignableObject = Object::MakeDefault<TestNoMoveAssign>();
  const Object otherNonMoveAssignableObject = Object::MakeDefault<TestNoMoveAssign>();
  KM_TEST_REQUIRED(nonMoveAssignableObject.GetType() == queryType<TestNoMoveAssign>());
  KM_TEST_REQUIRED(otherNonMoveAssignableObject.GetType() == queryType<TestNoMoveAssign>());
  KM_TEST_REQUIRED(!nonMoveAssignableObject.Assign(kMoveConstruct, otherNonMoveAssignableObject));
}

// Test the IsValid() and Invalid() methods of Variable.
KM_TEST("KM/RTTI/Variable/Invalid")
{
  System rttiSystem;

  KM_TEST_REQUIRED(!Variable::Invalid().IsValid());
  KM_TEST_REQUIRED(Variable::Invalid() == Variable());
}

//! @brief Global non-const variable for unit tests.
int g_globalVariable = 1;

//! @brief Global const variable for unit tests.
int const g_globalConstVariable = 2;

// Test that reflected global variables can be accessed correctly.
KM_TEST("KM/RTTI/Variable/Global")
{
  System rttiSystem;

  // Non-const global variable.
  Variable const globalVariable = queryVariable<std::addressof(g_globalVariable)>();
  KM_TEST_REQUIRED(globalVariable.IsValid());
  // The name of global variables is implementation-defined.
  KM_TEST_REQUIRED(globalVariable.GetType() == queryCvrType<decltype(g_globalVariable)>());
  KM_TEST_REQUIRED(!globalVariable.GetObjectType().IsValid());
  KM_TEST_REQUIRED(globalVariable.IsGlobal());
  KM_TEST_REQUIRED(!globalVariable.IsMember());
  KM_TEST_REQUIRED(!globalVariable.IsStaticMember());
  // Access to non-const global variables must yield a non-const reference to the actual global variable.
  // @todo Access test could be moved to its own test, where we verify it for both global and member variables.
  Object const globalVariableObject = globalVariable.Access();
  KM_TEST_REQUIRED(!globalVariableObject.IsEmpty());
  KM_TEST_REQUIRED(globalVariableObject.GetType() == globalVariable.GetType().GetUnqualifiedType());
  KM_TEST_REQUIRED(!globalVariableObject.IsConst());
  KM_TEST_REQUIRED(globalVariableObject.IsReference());
  KM_TEST_REQUIRED(globalVariableObject.Cast<decltype(g_globalVariable)>() == std::addressof(g_globalVariable));
  // The syntax that accepts an instance object must yield the same results.
  Object const globalVariableObject2 = globalVariable.Access({});
  KM_TEST_REQUIRED(!globalVariableObject2.IsEmpty());
  KM_TEST_REQUIRED(globalVariableObject2.GetType() == globalVariable.GetType().GetUnqualifiedType());
  KM_TEST_REQUIRED(!globalVariableObject2.IsConst());
  KM_TEST_REQUIRED(globalVariableObject2.IsReference());
  KM_TEST_REQUIRED(globalVariableObject2.Cast<decltype(g_globalVariable)>() == std::addressof(g_globalVariable));

  // Const global variable.
  Variable const globalConstVariable = queryVariable<std::addressof(g_globalConstVariable)>();
  KM_TEST_REQUIRED(globalConstVariable.IsValid());
  KM_TEST_REQUIRED(globalConstVariable.GetType() == queryCvrType<decltype(g_globalConstVariable)>());
  KM_TEST_REQUIRED(!globalConstVariable.GetObjectType().IsValid());
  KM_TEST_REQUIRED(globalConstVariable.IsGlobal());
  KM_TEST_REQUIRED(!globalConstVariable.IsMember());
  KM_TEST_REQUIRED(!globalConstVariable.IsStaticMember());
  // Access to const global variables must yield a const reference to the actual global variable.
  Object const globalConstVariableObject = globalConstVariable.Access();
  KM_TEST_REQUIRED(!globalConstVariableObject.IsEmpty());
  KM_TEST_REQUIRED(globalConstVariableObject.GetType() == globalConstVariable.GetType().GetUnqualifiedType());
  KM_TEST_REQUIRED(globalConstVariableObject.IsConst());
  KM_TEST_REQUIRED(globalConstVariableObject.IsReference());
  KM_TEST_REQUIRED(globalConstVariableObject.Cast<decltype(g_globalConstVariable)>() == std::addressof(g_globalConstVariable));
  // The syntax that accepts an instance object must yield the same results.
  Object const globalConstVariableObject2 = globalConstVariable.Access({});
  KM_TEST_REQUIRED(!globalConstVariableObject2.IsEmpty());
  KM_TEST_REQUIRED(globalConstVariableObject2.GetType() == globalConstVariable.GetType().GetUnqualifiedType());
  KM_TEST_REQUIRED(globalConstVariableObject2.IsConst());
  KM_TEST_REQUIRED(globalConstVariableObject2.IsReference());
  KM_TEST_REQUIRED(globalConstVariableObject2.Cast<decltype(g_globalConstVariable)>() == std::addressof(g_globalConstVariable));
}

struct TestVariable
{
  int reflected = 17;
  inline static bool s_reflected = true;
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestVariable, type)
{
  using namespace std::string_view_literals;

  type.AddData<default_data::Label>("Variable Test");
  type.AddData<default_data::Description>("Test struct for RTTI Variable unit tests.");

  if (auto variable = type.AddVariable<&TestVariable::reflected>("reflected"sv))
  {
    variable.AddData<default_data::Label>("Non-static reflected Member");
    variable.AddData<default_data::Description>("Non-static reflected member variable for Variable unit tests.");
  }

  if (auto variable = type.AddVariable<&TestVariable::s_reflected>("s_reflected"sv))
  {
    variable.AddData<default_data::Label>("Static reflected Member");
    variable.AddData<default_data::Description>("Static reflected member variable for Variable unit tests.");
  }
}

// Test that member variables are reflected correctly.
KM_TEST("KM/RTTI/Variable/Member")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  const Type type = queryType<TestVariable>();
  KM_TEST_REQUIRED(type.IsValid());
  KM_TEST_REQUIRED(type.GetVariablesCount() == 2);

  const Variable firstVariable = type.GetVariable(0);
  KM_TEST_REQUIRED(firstVariable.IsValid());
  KM_TEST_REQUIRED(firstVariable.GetName() == "reflected"sv);
  KM_TEST_REQUIRED(firstVariable.GetType() == queryType<decltype(TestVariable::reflected)>());
  KM_TEST_REQUIRED(firstVariable.GetObjectType() == queryType<TestVariable>());
  KM_TEST_REQUIRED(!firstVariable.IsGlobal());
  KM_TEST_REQUIRED(firstVariable.IsMember());
  KM_TEST_REQUIRED(!firstVariable.IsStaticMember());

  const Variable secondVariable = type.GetVariable(1);
  KM_TEST_REQUIRED(secondVariable.IsValid());
  KM_TEST_REQUIRED(secondVariable.GetName() == "s_reflected"sv);
  KM_TEST_REQUIRED(secondVariable.GetType() == queryType<decltype(TestVariable::s_reflected)>());
  KM_TEST_REQUIRED(secondVariable.GetObjectType() == queryType<TestVariable>());
  KM_TEST_REQUIRED(!secondVariable.IsGlobal());
  KM_TEST_REQUIRED(secondVariable.IsMember());
  KM_TEST_REQUIRED(secondVariable.IsStaticMember());

  KM_TEST_REQUIRED(!type.GetVariable(2).IsValid());

  KM_TEST_REQUIRED(firstVariable != secondVariable);
}

// Test that reflected non-static member variables can be accessed correctly.
KM_TEST("KM/RTTI/Variable/MemberNonStatic")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  const Type type = queryType<TestVariable>();
  const Variable nonStaticMemberVariable = type.FindVariable("reflected"sv);
  KM_TEST_REQUIRED(nonStaticMemberVariable.IsValid());
  KM_TEST_REQUIRED(nonStaticMemberVariable == type.GetVariable(0));

  TestVariable value;
  Object object = Object::MakeReference(value);
  KM_TEST_REQUIRED(object.Cast<TestVariable>() == &value);

  // Verify that we can access the member variable, and that the result Object is a non-const reference to it.
  using MemberType = decltype(TestVariable::reflected);
  Object memberObject = nonStaticMemberVariable.Access(object);
  KM_TEST_REQUIRED(!memberObject.IsEmpty());
  KM_TEST_REQUIRED(memberObject.GetType() == queryType<MemberType>());
  KM_TEST_REQUIRED(!memberObject.IsConst());
  KM_TEST_REQUIRED(memberObject.IsReference());
  KM_TEST_REQUIRED(memberObject.Cast<MemberType>() == &value.reflected);

  // Same, but accessing a const value's member should yield a const reference.
  object.SetConst();
  memberObject = nonStaticMemberVariable.Access(object);
  KM_TEST_REQUIRED(!memberObject.IsEmpty());
  KM_TEST_REQUIRED(memberObject.GetType() == queryType<MemberType>());
  KM_TEST_REQUIRED(memberObject.IsConst());
  KM_TEST_REQUIRED(memberObject.IsReference());
  KM_TEST_REQUIRED(memberObject.Cast<const MemberType>() == &value.reflected);
}

// Test that reflected static member variables can be accessed correctly.
KM_TEST("KM/RTTI/Variable/MemberStatic")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  const Type type = queryType<TestVariable>();
  const Variable nonStaticMemberVariable = type.FindVariable("s_reflected"sv);
  KM_TEST_REQUIRED(nonStaticMemberVariable.IsValid());
  KM_TEST_REQUIRED(nonStaticMemberVariable == type.GetVariable(1));

  // Verify that we can access the static member variable without the "this" object.
  using MemberType = decltype(TestVariable::s_reflected);
  Object memberObject = nonStaticMemberVariable.Access();
  KM_TEST_REQUIRED(!memberObject.IsEmpty());
  KM_TEST_REQUIRED(memberObject.GetType() == queryType<MemberType>());
  KM_TEST_REQUIRED(!memberObject.IsConst());
  KM_TEST_REQUIRED(memberObject.IsReference());
  KM_TEST_REQUIRED(memberObject.Cast<MemberType>() == &TestVariable::s_reflected);

  // The static variable should be accessible even if we pass an object.
  TestVariable value;
  Object object = Object::MakeReference(value);
  KM_TEST_REQUIRED(object.Cast<TestVariable>() == &value);

  memberObject = nonStaticMemberVariable.Access(object);
  KM_TEST_REQUIRED(!memberObject.IsEmpty());
  KM_TEST_REQUIRED(memberObject.GetType() == queryType<MemberType>());
  KM_TEST_REQUIRED(!memberObject.IsConst());
  KM_TEST_REQUIRED(memberObject.IsReference());
  KM_TEST_REQUIRED(memberObject.Cast<MemberType>() == &TestVariable::s_reflected);

  // The static variable should be non-const even if the object is const, as the object itself doesn't matter.
  object.SetConst();

  memberObject = nonStaticMemberVariable.Access(object);
  KM_TEST_REQUIRED(!memberObject.IsEmpty());
  KM_TEST_REQUIRED(memberObject.GetType() == queryType<MemberType>());
  KM_TEST_REQUIRED(!memberObject.IsConst());
  KM_TEST_REQUIRED(memberObject.IsReference());
  KM_TEST_REQUIRED(memberObject.Cast<MemberType>() == &TestVariable::s_reflected);
}

// Test the IsValid() and Invalid() methods of Function.
KM_TEST("KM/RTTI/Function/Invalid")
{
  System rttiSystem;

  KM_TEST_REQUIRED(!Function::Invalid().IsValid());
  KM_TEST_REQUIRED(Function::Invalid() == Function());
}

//! @brief Test global function with void return type and parameters with different types and cvr qualifiers.
void testGlobalMethod(int /*t_myIntParam*/, float& /*t_myFloatReferenceParam*/, char const& /*t_myCharConstReferenceParam*/)
{
}

//! @brief Test global function with non-void return type and no parameters.
//! The use of static should not make any difference.
static bool testGlobalFunction()
{
  return true;
}

// Test that reflected global functions can be accessed correctly.
KM_TEST("KM/RTTI/Function/Global")
{
  System rttiSystem;

  const Function globalMethod = queryFunction<std::addressof(testGlobalMethod)>();
  KM_TEST_REQUIRED(globalMethod.IsValid());
  // The name of global functions is implementation-defined.
  KM_TEST_REQUIRED(globalMethod.GetType() == queryType<void(int, float&, char const&)>());
  KM_TEST_REQUIRED(!globalMethod.GetObjectType().IsValid());
  KM_TEST_REQUIRED(!globalMethod.GetObjectCvrType().IsValid());
  KM_TEST_REQUIRED(globalMethod.IsGlobal());
  KM_TEST_REQUIRED(globalMethod.IsInvokable());
  KM_TEST_REQUIRED(!globalMethod.IsMember());
  KM_TEST_REQUIRED(!globalMethod.IsStaticMember());
  KM_TEST_REQUIRED(!globalMethod.IsConst());

  const Function globalFunction = queryFunction<std::addressof(testGlobalFunction)>();
  KM_TEST_REQUIRED(globalFunction.IsValid());
  // The name of global functions is implementation-defined.
  KM_TEST_REQUIRED(globalFunction.GetType() == queryType<bool()>());
  KM_TEST_REQUIRED(!globalFunction.GetObjectType().IsValid());
  KM_TEST_REQUIRED(!globalFunction.GetObjectCvrType().IsValid());
  KM_TEST_REQUIRED(globalFunction.IsGlobal());
  KM_TEST_REQUIRED(globalFunction.IsInvokable());
  KM_TEST_REQUIRED(!globalFunction.IsMember());
  KM_TEST_REQUIRED(!globalFunction.IsStaticMember());
  KM_TEST_REQUIRED(!globalFunction.IsConst());
}

struct TestFunction
{
  int value = 33;

  void SetValue(int t_value) { value = t_value; }

  const int& GetValue() const
  {
    return value;
  }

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
    function.AddData<default_data::Description>("Reflected non-static non-const member method."sv);
    if (auto argument = function.AddFormalArgument("t_value"sv))
    {
      argument.AddData<default_data::Label>("Value"sv);
      argument.AddData<default_data::Description>("The new value."sv);
    }
  }

  if (auto function = type.AddFunction<&TestFunction::GetValue>("GetValue"sv))
  {
    function.AddData<default_data::Label>("Get Value"sv);
    function.AddData<default_data::Description>("Reflected non-static const member method."sv);
  }

  if (auto function = type.AddFunction<&TestFunction::Random>("Random"sv))
  {
    function.AddData<default_data::Label>("Random"sv);
    function.AddData<default_data::Description>("Reflected static member method."sv);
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

  System rttiSystem;

  using Traits_SetValue = traits::MemberFunctionPointerTraits<decltype(&TestFunction::SetValue)>;
  using Traits_GetValue = traits::MemberFunctionPointerTraits<decltype(&TestFunction::GetValue)>;
  using Traits_Random = traits::FunctionTraits<decltype(&TestFunction::Random)>;

  const Type type = queryType<TestFunction>();
  KM_TEST_REQUIRED(type.IsValid());
  KM_TEST_REQUIRED(type.GetFunctionsCount() == 3);

  const Function firstFunction = type.GetFunction(0);
  KM_TEST_REQUIRED(firstFunction.IsValid());
  KM_TEST_REQUIRED(firstFunction.GetName() == "SetValue"sv);
  KM_TEST_REQUIRED(firstFunction.GetType() == queryType<typename Traits_SetValue::FunctionType>());
  KM_TEST_REQUIRED(firstFunction.GetObjectType() == queryType<typename Traits_SetValue::ObjectType>());
  KM_TEST_REQUIRED(firstFunction.GetObjectCvrType() == queryCvrType<typename Traits_SetValue::ObjectCvrType>());
  KM_TEST_REQUIRED(!firstFunction.IsGlobal());
  KM_TEST_REQUIRED(firstFunction.IsMember());
  KM_TEST_REQUIRED(!firstFunction.IsStaticMember());
  KM_TEST_REQUIRED(!firstFunction.IsConst());

  const Function secondFunction = type.GetFunction(1);
  KM_TEST_REQUIRED(secondFunction.IsValid());
  KM_TEST_REQUIRED(secondFunction.GetName() == "GetValue"sv);
  KM_TEST_REQUIRED(secondFunction.GetType() == queryType<typename Traits_GetValue::FunctionType>());
  KM_TEST_REQUIRED(secondFunction.GetObjectType() == queryType<typename Traits_GetValue::ObjectType>());
  KM_TEST_REQUIRED(secondFunction.GetObjectCvrType() == queryType<typename Traits_GetValue::ObjectCvrType>());
  KM_TEST_REQUIRED(!secondFunction.IsGlobal());
  KM_TEST_REQUIRED(secondFunction.IsMember());
  KM_TEST_REQUIRED(!secondFunction.IsStaticMember());
  KM_TEST_REQUIRED(secondFunction.IsConst());

  const Function thirdFunction = type.GetFunction(2);
  KM_TEST_REQUIRED(thirdFunction.IsValid());
  KM_TEST_REQUIRED(thirdFunction.GetName() == "Random"sv);
  KM_TEST_REQUIRED(thirdFunction.GetType() == queryType<typename Traits_Random::FunctionType>());
  KM_TEST_REQUIRED(thirdFunction.GetObjectType() == queryType<TestFunction>());
  KM_TEST_REQUIRED(thirdFunction.GetObjectCvrType() == queryCvrType<TestFunction>());
  KM_TEST_REQUIRED(!thirdFunction.IsGlobal());
  KM_TEST_REQUIRED(thirdFunction.IsMember());
  KM_TEST_REQUIRED(thirdFunction.IsStaticMember());
  KM_TEST_REQUIRED(!thirdFunction.IsConst());

  KM_TEST_REQUIRED(!type.GetFunction(3).IsValid());

  KM_TEST_REQUIRED(firstFunction != secondFunction);
  KM_TEST_REQUIRED(secondFunction != thirdFunction);
}

int g_myGlobalVariable;

int myGlobalFunction(bool)
{
  return 42;
}

// Not a real test. It just dumps the content of the global registry with all the types used with at least one query(Cvr)Type() call.
KM_TEST("KM/RTTI/DumpGlobalRegistry")
{
  System rttiSystem;

  dumpRegistry(*this, global_registry::get());
}
}
