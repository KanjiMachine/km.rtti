//!
//! @file   UnitTests/Object.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::Object.
//!

#include "Utils.h"

// KM.RTTI
#include <KM/RTTI/ExtensionFramework.h>
#include <KM/RTTI/Object.h>
#include <KM/RTTI/System.h>
#include <KM/RTTI/Type.h>

// KM.Test
#include <KM/Test/TestFramework.h>

// C++
#include <memory>
#include <new>
#include <type_traits>

namespace km::rtti::test
{
using namespace km::test;

// Test that a default constructed Object is invalid.
// Its type must be also invalid and it must be neither const nor a reference.
KM_TEST("KM/RTTI/Object/Empty")
{
  System const rttiSystem;

  Object const object;
  KM_TEST_REQUIRED(object.IsEmpty());
  KM_TEST_REQUIRED(!object.GetType().IsValid());
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
}

//! @brief Non-default-constructible test type.
struct TestNoDefaultConstructor
{
  TestNoDefaultConstructor() = delete;
  TestNoDefaultConstructor(TestNoDefaultConstructor const&) = default;
  TestNoDefaultConstructor(TestNoDefaultConstructor&&) = default;
  ~TestNoDefaultConstructor() = default;
  TestNoDefaultConstructor& operator=(TestNoDefaultConstructor const&) = default;
  TestNoDefaultConstructor& operator=(TestNoDefaultConstructor&&) = default;
};
static_assert(!std::is_default_constructible_v<TestNoDefaultConstructor>, "TestNoDefaultConstructor must be non-default-constructible.");

//! @brief Non-copy-constructible test type.
struct TestNoCopyConstructor
{
  TestNoCopyConstructor() = default;
  TestNoCopyConstructor(TestNoCopyConstructor const&) = delete;
  TestNoCopyConstructor(TestNoCopyConstructor&&) = default;
  ~TestNoCopyConstructor() = default;
  TestNoCopyConstructor& operator=(TestNoCopyConstructor const&) = default;
  TestNoCopyConstructor& operator=(TestNoCopyConstructor&&) = default;
};
static_assert(!std::is_copy_constructible_v<TestNoCopyConstructor>, "TestNoCopyConstructor must be non-copy-constructible.");

//! @brief Non-move-constructible test type.
struct TestNoMoveConstructor
{
  TestNoMoveConstructor() = default;
  TestNoMoveConstructor(TestNoMoveConstructor const&) = default;
  TestNoMoveConstructor(TestNoMoveConstructor&&) = delete;
  ~TestNoMoveConstructor() = default;
  TestNoMoveConstructor& operator=(TestNoMoveConstructor const&) = default;
  TestNoMoveConstructor& operator=(TestNoMoveConstructor&&) = default;
};
static_assert(!std::is_move_constructible_v<TestNoMoveConstructor>, "TestNoMoveConstructor must be non-move-constructible.");

//! @brief Non-destructible test type.
//! The type has a destructor, but since it's private it cannot be destroyed from outside the class, so it will appear as non-destructible.
struct TestNoDestructor
{
  struct Deleter
  {
    void operator()(TestNoDestructor* t_pObject) const
    {
      delete t_pObject;
    }
  };

  TestNoDestructor() = default;
  TestNoDestructor(TestNoDestructor const&) = default;
  TestNoDestructor(TestNoDestructor&&) = default;
  TestNoDestructor& operator=(TestNoDestructor const&) = default;
  TestNoDestructor& operator=(TestNoDestructor&&) = default;

  static std::unique_ptr<TestNoDestructor, Deleter> Make() { return std::unique_ptr<TestNoDestructor, Deleter>(new TestNoDestructor); }

private:
  ~TestNoDestructor() = default;
};
static_assert(!std::is_destructible_v<TestNoDestructor>, "TestNoDestructor must be non-destructible.");

//! @brief Abstract types are not destructible in RTTI.
struct TestAbstract
{
  virtual ~TestAbstract() = 0;

  static std::unique_ptr<TestAbstract> Make()
  {
    // We need a concrete implementation of the abstract type.
    struct Concrete : TestAbstract {};
    return std::make_unique<Concrete>();
  }

};
static_assert(std::is_abstract_v<TestAbstract>, "TestAbstract must be abstract.");

TestAbstract::~TestAbstract()
{
}

struct TestNoCopyAssign
{
  TestNoCopyAssign() = default;
  TestNoCopyAssign(TestNoCopyAssign const&) = default;
  TestNoCopyAssign(TestNoCopyAssign&&) = default;
  ~TestNoCopyAssign() = default;

  TestNoCopyAssign& operator=(TestNoCopyAssign const&) = delete;
  TestNoCopyAssign& operator=(TestNoCopyAssign&&) = default;
};
static_assert(!std::is_copy_assignable_v<TestNoCopyAssign>, "TestNoCopyAssign must be non-copy-assignable.");

struct TestNoMoveAssign
{
  TestNoMoveAssign() = default;
  TestNoMoveAssign(TestNoMoveAssign const&) = default;
  TestNoMoveAssign(TestNoMoveAssign&&) = default;
  ~TestNoMoveAssign() = default;

  TestNoMoveAssign& operator=(TestNoMoveAssign const&) = default;
  TestNoMoveAssign& operator=(TestNoMoveAssign&&) = delete;
};
static_assert(!std::is_move_assignable_v<TestNoMoveAssign>, "TestNoMoveAssign must be non-move-assignable.");

// Test that an object created with default initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
KM_TEST("KM/RTTI/Object/DefaultConstruct")
{
  System const rttiSystem;

  {
    Object object = Object::MakeDefault<int>();
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<int>());
    KM_TEST_REQUIRED(!object.IsConst());
    KM_TEST_REQUIRED(!object.IsReference());
    KM_TEST_REQUIRED(object.Cast<int>() != nullptr);
    KM_TEST_REQUIRED(object.Cast<int const>() != nullptr);
  }

  // These cases should fail.
  // - Invalid type.
  KM_TEST_REQUIRED(!Object().Create(kDefaultConstruct, Type()));
  // - Non default-constructible type.
  KM_TEST_REQUIRED(!Object().Create(kDefaultConstruct, queryType<TestNoDefaultConstructor>()));
  // - Non destructible type.
  KM_TEST_REQUIRED(!Object().Create(kDefaultConstruct, queryType<TestNoDestructor>()));
  // - Abstract type (which is non-destructible in RTTI).
  KM_TEST_REQUIRED(!Object().Create(kDefaultConstruct, queryType<TestAbstract>()));
  // - Already created.
  KM_TEST_REQUIRED(!Object::MakeDefault<float>().Create(kDefaultConstruct, queryType<int>()));
}

// Test that an object created with value initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to a value-initialized object of that type.
KM_TEST("KM/RTTI/Object/ValueConstruct")
{
  System const rttiSystem;

  {
    Object object = Object::MakeValue<int>();
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<int>());
    KM_TEST_REQUIRED(!object.IsConst());
    KM_TEST_REQUIRED(!object.IsReference());
    KM_TEST_REQUIRED(object.Cast<int>() != nullptr);
    KM_TEST_REQUIRED(object.Cast<int const>() != nullptr);
    // Value initialization check.
    KM_TEST_REQUIRED(*object.Cast<int const>() == int{});
  }

  // These cases should fail.
  // - Invalid type.
  KM_TEST_REQUIRED(!Object().Create(kValueConstruct, Type()));
  // - Non default-constructible type.
  KM_TEST_REQUIRED(!Object().Create(kValueConstruct, queryType<TestNoDefaultConstructor>()));
  // - Non destructible type.
  KM_TEST_REQUIRED(!Object().Create(kValueConstruct, queryType<TestNoDestructor>()));
  // - Abstract type (which is non-destructible in RTTI).
  KM_TEST_REQUIRED(!Object().Create(kValueConstruct, queryType<TestAbstract>()));
  // - Already created.
  KM_TEST_REQUIRED(!Object::MakeDefault<float>().Create(kValueConstruct, queryType<int>()));
}

// Test that an object created with copy initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to the reference object's value.
KM_TEST("KM/RTTI/Object/CopyConstruct")
{
  System const rttiSystem;

  float source = 42.f;
  {
    Object object = Object::MakeCopy(source);
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<decltype(source)>());
    KM_TEST_REQUIRED(!object.IsConst());
    KM_TEST_REQUIRED(!object.IsReference());
    KM_TEST_REQUIRED(object.Cast<decltype(source)>() != nullptr);
    KM_TEST_REQUIRED(object.Cast<decltype(source) const>() != nullptr);
    // Copy initialization check.
    KM_TEST_REQUIRED(*object.Cast<decltype(source) const>() == source);
  }

  // These cases should fail.
  // - Invalid type.
  KM_TEST_REQUIRED(!Object().Create(kCopyConstruct, Type(), &source));
  // - Invalid pointer.
  KM_TEST_REQUIRED(!Object().Create(kCopyConstruct, queryType<int>(), nullptr));
  // - Non copy-constructible type.
  KM_TEST_REQUIRED(!Object().Create(kCopyConstruct, queryType<TestNoCopyConstructor>(), &source));
  // - Non destructible type.
  {
    auto const pNonDestructible = TestNoDestructor::Make();
    KM_TEST_REQUIRED(!Object().Create(kCopyConstruct, queryType<TestNoDestructor>(), pNonDestructible.get()));
  }
  // - Abstract type (which is non-destructible in RTTI).
  {
    auto const pAbstract = TestAbstract::Make();
    KM_TEST_REQUIRED(!Object().Create(kCopyConstruct, queryType<TestAbstract>(), pAbstract.get()));
  }
  // - Already created.
  KM_TEST_REQUIRED(!Object::MakeDefault<float>().Create(kCopyConstruct, source));
}

// Test that an object created with move initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
// The object's value must also be equal to the reference object's value before the move.
KM_TEST("KM/RTTI/Object/MoveConstruct")
{
  System const rttiSystem;

  char source = 'Z';
  {
    decltype(source) const checkValue = source;
    Object object = Object::MakeMove(std::move(source));
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<decltype(source)>());
    KM_TEST_REQUIRED(!object.IsConst());
    KM_TEST_REQUIRED(!object.IsReference());
    KM_TEST_REQUIRED(object.Cast<decltype(source)>() != nullptr);
    KM_TEST_REQUIRED(object.Cast<decltype(source) const>() != nullptr);
    // Move initialization check.
    KM_TEST_REQUIRED(*object.Cast<decltype(source) const>() == checkValue);
  }

  // These cases should fail.
  char anotherSource = 'N';
  // - Invalid type.
  KM_TEST_REQUIRED(!Object().Create(kMoveConstruct, Type(), &anotherSource));
  // - Invalid pointer.
  KM_TEST_REQUIRED(!Object().Create(kMoveConstruct, queryType<int>(), nullptr));
  // - Non move-constructible type.
  KM_TEST_REQUIRED(!Object().Create(kMoveConstruct, queryType<TestNoMoveConstructor>(), &anotherSource));
  // - Non destructible type.
  {
    auto const pNonDestructible = TestNoDestructor::Make();
    KM_TEST_REQUIRED(!Object().Create(kMoveConstruct, queryType<TestNoDestructor>(), pNonDestructible.get()));
  }
  // - Abstract type (which is non-destructible in RTTI).
  {
    auto const pAbstract = TestAbstract::Make();
    KM_TEST_REQUIRED(!Object().Create(kMoveConstruct, queryType<TestAbstract>(), pAbstract.get()));
  }
  // - Already created.
  KM_TEST_REQUIRED(!Object::MakeDefault<float>().Create(kMoveConstruct, std::move(anotherSource)));
}

// @todo Tests for CustomConstruct.

// Test that an object created as a reference to an existing value of
// type T holds a reference of type T to that value, with the same constness
// as the passed reference.
KM_TEST("KM/RTTI/Object/Reference")
{
  System const rttiSystem;

  bool source = true;
  {
    // Reference to non-const object is non-const.
    Object object = Object::MakeReference(source);
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<decltype(source)>());
    KM_TEST_REQUIRED(!object.IsConst());
    KM_TEST_REQUIRED(object.IsReference());
    KM_TEST_REQUIRED(object.Cast<decltype(source)>() == &source);
    KM_TEST_REQUIRED(object.Cast<decltype(source) const>() == &source);
  }

  double const constSource = 3.14;
  {
    // Reference to const object is const.
    Object constObject = Object::MakeReference(constSource);
    KM_TEST_REQUIRED(!constObject.IsEmpty());
    KM_TEST_REQUIRED(constObject.GetType() == queryType<decltype(constSource)>());
    KM_TEST_REQUIRED(constObject.IsConst());
    KM_TEST_REQUIRED(constObject.IsReference());
    KM_TEST_REQUIRED(constObject.Cast<std::remove_const_t<decltype(constSource)>>() == nullptr);
    KM_TEST_REQUIRED(constObject.Cast<decltype(constSource)>() == &constSource);
  }

  // Reference to non-destructible type is allowed.
  {
    auto const pNonDestructible = TestNoDestructor::Make();
    Object nonDestructibleObject;
    KM_TEST_REQUIRED(nonDestructibleObject.Create(kReferenceConstruct, queryType<TestNoDestructor>(), pNonDestructible.get()));
    KM_TEST_REQUIRED(!nonDestructibleObject.IsEmpty());
    KM_TEST_REQUIRED(nonDestructibleObject.GetType() == queryType<TestNoDestructor>());
    KM_TEST_REQUIRED(!nonDestructibleObject.IsConst());
    KM_TEST_REQUIRED(nonDestructibleObject.IsReference());
    KM_TEST_REQUIRED(nonDestructibleObject.Cast<TestNoDestructor>() == pNonDestructible.get());
  }

  // Reference to abstract type (which is non-destructible in RTTI) is allowed.
  {
    auto const pAbstract = TestAbstract::Make();
    Object abstractObject;
    KM_TEST_REQUIRED(abstractObject.Create(kReferenceConstruct, queryType<TestAbstract>(), pAbstract.get()));
    KM_TEST_REQUIRED(!abstractObject.IsEmpty());
    KM_TEST_REQUIRED(abstractObject.GetType() == queryType<TestAbstract>());
    KM_TEST_REQUIRED(!abstractObject.IsConst());
    KM_TEST_REQUIRED(abstractObject.IsReference());
    KM_TEST_REQUIRED(abstractObject.Cast<TestAbstract>() == pAbstract.get());
  }

  // These cases should fail.
  // - Invalid type.
  KM_TEST_REQUIRED(!Object().Create(kReferenceConstruct, Type(), &source));
  // - Invalid pointer.
  KM_TEST_REQUIRED(!Object().Create(kReferenceConstruct, queryType<int>(), nullptr));
  // - Already created.
  KM_TEST_REQUIRED(!Object::MakeDefault<float>().Create(kReferenceConstruct, source));
}

// Test that an object created as a const reference to an existing value of
// type T holds a const reference of type T to that value.
KM_TEST("KM/RTTI/Object/ConstReference")
{
  System const rttiSystem;

  float source{};
  {
    // Const reference to object is const.
    Object object = Object::MakeConstReference(source);
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<decltype(source)>());
    KM_TEST_REQUIRED(object.IsConst());
    KM_TEST_REQUIRED(object.IsReference());
    KM_TEST_REQUIRED(object.Cast<decltype(source)>() == nullptr);
    KM_TEST_REQUIRED(object.Cast<decltype(source) const>() == &source);
  }

  // Const reference to non-destructible type is allowed.
  {
    auto const pNonDestructible = TestNoDestructor::Make();
    Object nonDestructibleObject;
    KM_TEST_REQUIRED(nonDestructibleObject.Create(kConstReferenceConstruct, queryType<TestNoDestructor>(), pNonDestructible.get()));
    KM_TEST_REQUIRED(!nonDestructibleObject.IsEmpty());
    KM_TEST_REQUIRED(nonDestructibleObject.GetType() == queryType<TestNoDestructor>());
    KM_TEST_REQUIRED(nonDestructibleObject.IsConst());
    KM_TEST_REQUIRED(nonDestructibleObject.IsReference());
    KM_TEST_REQUIRED(nonDestructibleObject.Cast<TestNoDestructor>() == nullptr);
    KM_TEST_REQUIRED(nonDestructibleObject.Cast<TestNoDestructor const>() == pNonDestructible.get());
  }

  // Const reference to abstract type (which is non-destructible in RTTI) is allowed.
  {
    auto const pAbstract = TestAbstract::Make();
    Object abstractObject;
    KM_TEST_REQUIRED(abstractObject.Create(kConstReferenceConstruct, queryType<TestAbstract>(), pAbstract.get()));
    KM_TEST_REQUIRED(!abstractObject.IsEmpty());
    KM_TEST_REQUIRED(abstractObject.GetType() == queryType<TestAbstract>());
    KM_TEST_REQUIRED(abstractObject.IsConst());
    KM_TEST_REQUIRED(abstractObject.IsReference());
    KM_TEST_REQUIRED(abstractObject.Cast<TestAbstract>() == nullptr);
    KM_TEST_REQUIRED(abstractObject.Cast<TestAbstract const>() == pAbstract.get());
  }

  // These cases should fail.
  // - Invalid type.
  KM_TEST_REQUIRED(!Object().Create(kConstReferenceConstruct, Type(), &source));
  // - Invalid pointer.
  KM_TEST_REQUIRED(!Object().Create(kConstReferenceConstruct, queryType<int>(), nullptr));
  // - Already created.
  KM_TEST_REQUIRED(!Object::MakeDefault<float>().Create(kConstReferenceConstruct, source));
}

// Test that an object created with no initialization of type T holds
// a value of such type, and that the object is neither const nor a reference.
KM_TEST("KM/RTTI/Object/UninitializedConstruct")
{
  System const rttiSystem;

  {
    Object object;
    KM_TEST_REQUIRED(object.Create(kUninitializedConstruct, queryType<double>()));
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<double>());
    KM_TEST_REQUIRED(!object.IsConst());
    KM_TEST_REQUIRED(!object.IsReference());
    KM_TEST_REQUIRED(object.Cast<double>() != nullptr);
    KM_TEST_REQUIRED(object.Cast<double const>() != nullptr);
  }

  // These cases should fail.
  // - Invalid type.
  KM_TEST_REQUIRED(!Object().Create(kUninitializedConstruct, Type()));
  // - Non destructible type.
  KM_TEST_REQUIRED(!Object().Create(kUninitializedConstruct, queryType<TestNoDestructor>()));
  // - Abstract type (which is non-destructible in RTTI).
  KM_TEST_REQUIRED(!Object().Create(kUninitializedConstruct, queryType<TestAbstract>()));
  // - Already created.
  KM_TEST_REQUIRED(!Object::MakeDefault<float>().Create(kUninitializedConstruct, queryType<int>()));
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

  TestCustomOperations(TestCustomOperations&&) noexcept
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

  TestCustomOperations& operator=(TestCustomOperations&&) noexcept
  {
    s_moveAssignmentOperatorInvoked = true;
    return *this;
  }
};

// Test that if a type defines custom constructors, then constructing an object
// of that type invokes the corresponding custom constructor.
KM_TEST("KM/RTTI/Object/CustomConstructors")
{
  System const rttiSystem;

  {
    Object object;
    // Default initialization must invoke the custom default constructor.
    TestCustomOperations::s_defaultConstructorInvoked = false;
    KM_TEST_REQUIRED(object.Create<TestCustomOperations>(kDefaultConstruct));
    KM_TEST_REQUIRED(TestCustomOperations::s_defaultConstructorInvoked);
  }

  {
    Object object;
    // Value initialization must invoke the custom default constructor.
    TestCustomOperations::s_defaultConstructorInvoked = false;
    KM_TEST_REQUIRED(object.Create<TestCustomOperations>(kValueConstruct));
    KM_TEST_REQUIRED(TestCustomOperations::s_defaultConstructorInvoked);
  }

  {
    Object object;
    // Copy initialization must invoke the custom copy constructor.
    TestCustomOperations::s_copyConstructorInvoked = false;
    KM_TEST_REQUIRED(object.Create(kCopyConstruct, TestCustomOperations{}));
    KM_TEST_REQUIRED(TestCustomOperations::s_copyConstructorInvoked);
  }

  {
    Object object;
    // Move initialization must invoke the custom move constructor.
    TestCustomOperations::s_moveConstructorInvoked = false;
    KM_TEST_REQUIRED(object.Create(kMoveConstruct, TestCustomOperations{}));
    KM_TEST_REQUIRED(TestCustomOperations::s_moveConstructorInvoked);
  }
}

// Test that if a fully initialized object of type T that has a custom destructor
// is destroyed, then its custom destructor is invoked.
KM_TEST("KM/RTTI/Object/CustomDestroyInitialized")
{
  System const rttiSystem;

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
    ::new (pObject) TestCustomOperations{};

    object.SetInitialized();
  }
  KM_TEST_REQUIRED(TestCustomOperations::s_destructorInvoked);
}

// Test that if a non-fully initialized object of type T that has a custom destructor
// is destroyed, then its custom destructor is not invoked.
KM_TEST("KM/RTTI/Object/CustomDestroyUninitialized")
{
  System const rttiSystem;

  TestCustomOperations::s_destructorInvoked = false;
  {
    Object object;
    object.Create(kUninitializedConstruct, queryType<TestCustomOperations>());
  }
  KM_TEST_REQUIRED(!TestCustomOperations::s_destructorInvoked);
}

// @todo Tests for Convert and Dereference.

// Test that Object::SetConst() marks the object as const.
KM_TEST("KM/RTTI/Object/SetConst")
{
  System const rttiSystem;

  Object object = Object::MakeDefault<int>();
  KM_TEST_REQUIRED(!object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<int>() != nullptr);
  KM_TEST_REQUIRED(object.Cast<int const>() != nullptr);

  object.SetConst();
  KM_TEST_REQUIRED(object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<int>() == nullptr);
  KM_TEST_REQUIRED(object.Cast<int const>() != nullptr);

  // Calling SetConst() twice should have no effect.
  object.SetConst();
  KM_TEST_REQUIRED(object.IsConst());
  KM_TEST_REQUIRED(!object.IsReference());
  KM_TEST_REQUIRED(object.Cast<int>() == nullptr);
  KM_TEST_REQUIRED(object.Cast<int const>() != nullptr);
}

template<typename T>
static bool CheckObjectValue(Object const& t_object, T const& t_value)
{
  // Type must match exactly.
  if (t_object.GetType() != queryType<T>())
  {
    return false;
  }

  auto const pValue = t_object.Cast<T const>();
  if (pValue == nullptr)
  {
    return false;
  }

  // Value must be equal.
  return (*pValue == t_value);
}

//! @brief Copy-assignable struct type for RTTI unit tests.
struct TestCopyAssign
{
  int value;

  TestCopyAssign(int t_value = 3) :
    value(t_value)
  {
  }

  TestCopyAssign(TestCopyAssign const&) = default;
  TestCopyAssign(TestCopyAssign&&) = delete;
  ~TestCopyAssign() = default;

  TestCopyAssign& operator=(TestCopyAssign const&) = default;
  TestCopyAssign& operator=(TestCopyAssign&&) = delete;

  bool operator==(TestCopyAssign const& t_other) const
  {
    return (value == t_other.value);
  }
};
static_assert(std::is_copy_assignable_v<TestCopyAssign>, "TestCopyAssign must be copy-assignable.");

//! @brief Move-assignable struct type for RTTI unit tests.
struct TestMoveAssign
{
  float value;

  static constexpr float kValueAfterMove = 0.f;

  TestMoveAssign(float t_value = 1) :
    value(t_value)
  {
  }

  TestMoveAssign(TestMoveAssign const&) = delete;
  TestMoveAssign(TestMoveAssign&& t_other) noexcept
  {
    value = std::exchange(t_other.value, kValueAfterMove);
  }

  ~TestMoveAssign() = default;

  TestMoveAssign& operator=(TestMoveAssign const&) = delete;
  TestMoveAssign& operator=(TestMoveAssign&& t_other) noexcept
  {
    if (this != &t_other)
    {
      value = std::exchange(t_other.value, kValueAfterMove);
    }

    return *this;
  }

  bool operator==(TestMoveAssign const& t_other) const
  {
    return (value == t_other.value);
  }
};
static_assert(std::is_move_assignable_v<TestMoveAssign>, "TestMoveAssign must be copy-assignable.");

// Test that a object holding a non-const value of copy-assignable type can be copy-assigned from another (maybe const) object holding a value of the same type.
// In all the other cases the assignment should fail and hold no effect.
KM_TEST("KM/RTTI/Object/CopyAssign")
{
  System const rttiSystem;

  KM_TEST_REQUIRED(queryType<TestCopyAssign>().IsCopyAssignable());

  Object const object = Object::MakeDefault<TestCopyAssign>();
  KM_TEST_REQUIRED(CheckObjectValue(object, TestCopyAssign()));

  Object const anotherObject = Object::MakeCopy(TestCopyAssign(42));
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
  Object const objectWithDifferentType = Object::MakeCopy(int(3));
  KM_TEST_REQUIRED(CheckObjectValue(objectWithDifferentType, int(3)));

  KM_TEST_REQUIRED(!object.Assign(kCopyConstruct, objectWithDifferentType));
  KM_TEST_REQUIRED(CheckObjectValue(object, TestCopyAssign(7)));
  KM_TEST_REQUIRED(CheckObjectValue(objectWithDifferentType, int(3)));

  // Assignment for objects with non-copy-assignable types should fail.
  KM_TEST_REQUIRED(!queryType<TestNoCopyAssign>().IsCopyAssignable());
  Object const nonCopyAssignableObject = Object::MakeDefault<TestNoCopyAssign>();
  Object const otherNonCopyAssignableObject = Object::MakeDefault<TestNoCopyAssign>();
  KM_TEST_REQUIRED(nonCopyAssignableObject.GetType() == queryType<TestNoCopyAssign>());
  KM_TEST_REQUIRED(otherNonCopyAssignableObject.GetType() == queryType<TestNoCopyAssign>());
  KM_TEST_REQUIRED(!nonCopyAssignableObject.Assign(kCopyConstruct, otherNonCopyAssignableObject));
}

// Test that a object holding a non-const value of move-assignable type can be move-assigned from another non-const object holding a value of the same type.
// In all the other cases the assignment should fail and hold no effect.
KM_TEST("KM/RTTI/Object/MoveAssign")
{
  System const rttiSystem;

  KM_TEST_REQUIRED(queryType<TestMoveAssign>().IsMoveAssignable());

  Object const object = Object::MakeDefault<TestMoveAssign>();
  KM_TEST_REQUIRED(CheckObjectValue(object, TestMoveAssign()));

  Object const anotherObject = Object::MakeMove(TestMoveAssign(42.f));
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

  Object const anotherObject2 = Object::MakeMove(TestMoveAssign(77.f));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject2, TestMoveAssign(77.f)));

  KM_TEST_REQUIRED(!constObject.Assign(kMoveConstruct, anotherObject2));
  KM_TEST_REQUIRED(CheckObjectValue(constObject, TestMoveAssign(5.f)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherObject2, TestMoveAssign(77.f)));

  KM_TEST_REQUIRED(!constObject.Assign(kMoveConstruct, anotherConstObject));
  KM_TEST_REQUIRED(CheckObjectValue(constObject, TestMoveAssign(5.f)));
  KM_TEST_REQUIRED(CheckObjectValue(anotherConstObject, TestMoveAssign(7.f)));

  // Assignment from object with value of different type should not be possible.
  Object const objectWithDifferentType = Object::MakeMove(char('c'));
  KM_TEST_REQUIRED(CheckObjectValue(objectWithDifferentType, char('c')));

  KM_TEST_REQUIRED(!object.Assign(kMoveConstruct, objectWithDifferentType));
  KM_TEST_REQUIRED(CheckObjectValue(object, TestMoveAssign(42.f)));
  KM_TEST_REQUIRED(CheckObjectValue(objectWithDifferentType, char('c')));

  // Assignment for objects with non-move-assignable types should fail.
  KM_TEST_REQUIRED(!queryType<TestNoMoveAssign>().IsMoveAssignable());
  Object const nonMoveAssignableObject = Object::MakeDefault<TestNoMoveAssign>();
  Object const otherNonMoveAssignableObject = Object::MakeDefault<TestNoMoveAssign>();
  KM_TEST_REQUIRED(nonMoveAssignableObject.GetType() == queryType<TestNoMoveAssign>());
  KM_TEST_REQUIRED(otherNonMoveAssignableObject.GetType() == queryType<TestNoMoveAssign>());
  KM_TEST_REQUIRED(!nonMoveAssignableObject.Assign(kMoveConstruct, otherNonMoveAssignableObject));
}

struct TestAccessInvokeBase
{
  int i = 123;

  int Function(int t_a, int t_b = 42) const
  {
    return t_a + t_b + i;
  }

  void Set(int t_value)
  {
    i = t_value;
  }
};

struct TestAccessInvoke : TestAccessInvokeBase
{
  bool b = true;
  char const c = 'x';

  int Function(int t_a, int t_b) const
  {
    return t_a + t_b + (i * 2);
  }

  void Reset()
  {
    b = false;
  }
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestAccessInvokeBase, type)
{
  using namespace std::string_view_literals;

  type.AddVariable<&TestAccessInvokeBase::i>("i"sv);

  if (auto function = type.AddFunction<&TestAccessInvokeBase::Function>("Function"sv))
  {
    function.GetNextFormalArgument();
    function.GetNextFormalArgument().SetDefaultValue(std::in_place_type<int>, 42);
  }

  type.AddFunction<&TestAccessInvokeBase::Set>("Set"sv);
}

KM_RTTI_EXTEND_NATIVE_TYPE(TestAccessInvoke, type)
{
  using namespace std::string_view_literals;

  type.AddBaseClasses<TestAccessInvokeBase>();

  type.AddVariable<&TestAccessInvoke::b>("b"sv);
  type.AddVariable<&TestAccessInvoke::c>("c"sv);

  type.AddFunction<&TestAccessInvoke::Function>("Function"sv);
  type.AddFunction<&TestAccessInvoke::Reset>("Reset"sv);
}

// Test that reflected member variables of an object's value type can be accessed with Object::Access().
KM_TEST("KM/RTTI/Object/Access")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Object object = Object::MakeDefault<TestAccessInvoke>();
  TestAccessInvoke* const pObject = object.Cast<TestAccessInvoke>();
  KM_TEST_REQUIRED(pObject != nullptr);

  // Access member variable 'b'.
  Object member = object.Access("b"sv);
  KM_TEST_REQUIRED(!member.IsEmpty());
  KM_TEST_REQUIRED(member.IsReference());
  KM_TEST_REQUIRED(!member.IsConst());
  KM_TEST_REQUIRED(member.Cast<bool>() == &pObject->b);

  // Access const member variable 'c'.
  member = object.Access("c"sv);
  KM_TEST_REQUIRED(!member.IsEmpty());
  KM_TEST_REQUIRED(member.IsReference());
  KM_TEST_REQUIRED(member.IsConst());
  KM_TEST_REQUIRED(member.Cast<char const>() == &pObject->c);

  // Access base member variable 'i'.
  member = object.Access("i"sv);
  KM_TEST_REQUIRED(!member.IsEmpty());
  KM_TEST_REQUIRED(member.IsReference());
  KM_TEST_REQUIRED(!member.IsConst());
  KM_TEST_REQUIRED(member.Cast<int>() == &pObject->i);

  // No member variable named 'm'.
  member = object.Access("m"sv);
  KM_TEST_REQUIRED(member.IsEmpty());

  object.SetConst();

  // Access member variable 'b' on const object should give a const reference.
  member = object.Access("b"sv);
  KM_TEST_REQUIRED(!member.IsEmpty());
  KM_TEST_REQUIRED(member.IsReference());
  KM_TEST_REQUIRED(member.IsConst());
  KM_TEST_REQUIRED(member.Cast<bool const>() == &pObject->b);

  // Access const member variable 'c' on const object should still give a const reference.
  member = object.Access("c"sv);
  KM_TEST_REQUIRED(!member.IsEmpty());
  KM_TEST_REQUIRED(member.IsReference());
  KM_TEST_REQUIRED(member.IsConst());
  KM_TEST_REQUIRED(member.Cast<char const>() == &pObject->c);

  // Access base member variable 'i' on const object should give a const reference.
  member = object.Access("i"sv);
  KM_TEST_REQUIRED(!member.IsEmpty());
  KM_TEST_REQUIRED(member.IsReference());
  KM_TEST_REQUIRED(member.IsConst());
  KM_TEST_REQUIRED(member.Cast<int const>() == &pObject->i);
}

// Test that reflected member functions of an object's value type can be invoked with Object::Invoke().
KM_TEST("KM/RTTI/Object/Invoke")
{
  using namespace std::string_view_literals;

  System rttiSystem;

  Object object = Object::MakeDefault<TestAccessInvoke>();
  TestAccessInvoke* const pObject = object.Cast<TestAccessInvoke>();
  KM_TEST_REQUIRED(pObject != nullptr);

  {
    // Invoke member method 'void TestAccessInvoke::Reset()'.
    pObject->b = true;
    std::optional<Object> const result = object.Invoke("Reset"sv, {});
    KM_TEST_REQUIRED(result.has_value());
    KM_TEST_REQUIRED(result.value().IsEmpty());
    KM_TEST_REQUIRED(!pObject->b);
  }

  {
    // Invoke member function 'int TestAccessInvoke::Function(int, int)'.
    int const args[] = { 55, 321 };
    std::optional<Object> const result = object.Invoke("Function"sv, ToSpan(copyIntoObjectArray(args)));
    KM_TEST_REQUIRED(result.has_value());
    KM_TEST_REQUIRED(result.value().Cast<int const>() != nullptr);
    KM_TEST_REQUIRED(*result.value().Cast<int const>() == pObject->Function(args[0], args[1]));
  }

  {
    // Invoke member function 'void TestAccessInvokeBase::Set(int)' in the base class.
    int const args[] = { 3 };
    pObject->i = 0;
    std::optional<Object> const result = object.Invoke("Set"sv, ToSpan(copyIntoObjectArray(args)));
    KM_TEST_REQUIRED(result.has_value());
    KM_TEST_REQUIRED(result.value().IsEmpty());
    KM_TEST_REQUIRED(pObject->i == args[0]);
  }

  {
    // Invoke member function 'int TestAccessInvokeBase::Function(int, int)' in the base class by exploiting the default argument of the function.
    int const args[] = { 25 };
    std::optional<Object> const result = object.Invoke("Function"sv, ToSpan(copyIntoObjectArray(args)));
    KM_TEST_REQUIRED(result.has_value());
    KM_TEST_REQUIRED(result.value().Cast<int const>() != nullptr);
    KM_TEST_REQUIRED(*result.value().Cast<int const>() == pObject->TestAccessInvokeBase::Function(args[0]));
  }

  // Try to invoke functions/methods on a const object.
  object.SetConst();

  {
    // Member method 'void TestAccessInvoke::Reset()' is not const and cannot be invoked.
    std::optional<Object> const result = object.Invoke("Reset"sv, {});
    KM_TEST_REQUIRED(!result.has_value());
  }

  {
    // Member function 'int TestAccessInvoke::Function(int, int)' is const and can be invoked.
    int const args[] = { 88, 77 };
    std::optional<Object> const result = object.Invoke("Function"sv, ToSpan(copyIntoObjectArray(args)));
    KM_TEST_REQUIRED(result.has_value());
    KM_TEST_REQUIRED(result.value().Cast<int const>() != nullptr);
    KM_TEST_REQUIRED(*result.value().Cast<int const>() == pObject->Function(args[0], args[1]));
  }

  {
    // Member function 'void TestAccessInvokeBase::Set(int)' in the base class is not const and cannot be invoked.
    int const args[] = { 7 };
    std::optional<Object> const result = object.Invoke("Set"sv, ToSpan(copyIntoObjectArray(args)));
    KM_TEST_REQUIRED(!result.has_value());
  }

  {
    // Member function 'int TestAccessInvokeBase::Function(int, int)' in the base class is const and can be invoked by exploiting the default argument.
    int const args[] = { 99 };
    std::optional<Object> const result = object.Invoke("Function"sv, ToSpan(copyIntoObjectArray(args)));
    KM_TEST_REQUIRED(result.has_value());
    KM_TEST_REQUIRED(result.value().Cast<int const>() != nullptr);
    KM_TEST_REQUIRED(*result.value().Cast<int const>() == pObject->TestAccessInvokeBase::Function(args[0]));
  }
}
}
