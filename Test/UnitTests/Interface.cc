//!
//! @file   UnitTests/Interface.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::Interface.
//!

#include "Utils.h"

// KM.RTTI
#include <KM/RTTI/ExtensionFramework.h>
#include <KM/RTTI/Interface.h>
#include <KM/RTTI/Object.h>
#include <KM/RTTI/System.h>

// KM.Test
#include <KM/Test/TestFramework.h>

namespace km::rtti::test
{
using namespace km::test;

//! @brief A simple struct.
struct SimpleStruct
{
  int a = 0;
};

//! @brief Another struct that is unrelated to SimpleStruct.
struct AnotherStruct
{
};

// Test that a default constructed Interface is "empty".
KM_TEST("KM/RTTI/Interface/Empty")
{
  System const rttiSystem;

  Interface<SimpleStruct> const interface;
  KM_TEST_REQUIRED(!interface.IsValid());
  KM_TEST_REQUIRED(!interface);
  KM_TEST_REQUIRED(!interface.GetType().IsValid());
  KM_TEST_REQUIRED(!interface.GetCvrType().IsValid());
  KM_TEST_REQUIRED(interface.GetPointer() == nullptr);
  KM_TEST_REQUIRED(interface.operator->() == nullptr);
  KM_TEST_REQUIRED(interface.GetObject().IsEmpty());
}

// Test that an interface of a certain class type can be created from an object of the same type.
KM_TEST("KM/RTTI/Interface/SameClass")
{
  System const rttiSystem;

  Interface<SimpleStruct> const interface{ Object::MakeDefault<SimpleStruct>() };
  KM_TEST_REQUIRED(interface.IsValid());
  KM_TEST_REQUIRED(interface);
  KM_TEST_REQUIRED(interface.GetType() == queryType<SimpleStruct>());
  KM_TEST_REQUIRED(interface.GetCvrType() == queryCvrType<SimpleStruct>());
  KM_TEST_REQUIRED(interface.GetPointer() != nullptr);
  KM_TEST_REQUIRED(interface.operator->() == interface.GetPointer());
  KM_TEST_REQUIRED(&interface.GetValue() == interface.GetPointer());
  KM_TEST_REQUIRED(&interface.operator*() == interface.GetPointer());
  KM_TEST_REQUIRED(interface.GetObject().GetType() == interface.GetType());
  KM_TEST_REQUIRED(interface.GetObject().Cast(interface.GetType()) == interface.GetPointer());
  KM_TEST_REQUIRED(interface->a == 0);
}

// Test that an interface of a certain class type initialized with an object of an unrelated type produces an invalid interface,
// although the object itself is still non-empty.
KM_TEST("KM/RTTI/Interface/UnrelatedTypes")
{
  System const rttiSystem;

  Interface<SimpleStruct> const interface{ Object::MakeDefault<AnotherStruct>() };
  KM_TEST_REQUIRED(!interface.IsValid());
  KM_TEST_REQUIRED(!interface);
  KM_TEST_REQUIRED(!interface.GetType().IsValid());
  KM_TEST_REQUIRED(!interface.GetCvrType().IsValid());
  KM_TEST_REQUIRED(interface.GetPointer() == nullptr);
  KM_TEST_REQUIRED(interface.operator->() == nullptr);
  KM_TEST_REQUIRED(interface.GetObject().GetType() == queryType<AnotherStruct>());
  KM_TEST_REQUIRED(interface.GetObject().Cast(interface.GetType()) == nullptr);
  KM_TEST_REQUIRED(interface.GetObject().Cast(interface.GetObject().GetType()) != nullptr);
}

struct ITestInterface
{
  ~ITestInterface() {}

  virtual float Function(float t_a, float t_b) = 0;
};

class CTestInterfaceImplementationA : public ITestInterface
{
public:
  virtual float Function(float t_a, float t_b) override
  {
    return t_a + t_b;
  }
};

class CTestInterfaceImplementationB : public ITestInterface
{
public:
  virtual float Function(float t_a, float t_b) override
  {
    return t_a * t_b;
  }
};

KM_RTTI_EXTEND_NATIVE_TYPE(CTestInterfaceImplementationA, type)
{
  type.AddBaseClasses<ITestInterface>();
}

KM_RTTI_EXTEND_NATIVE_TYPE(CTestInterfaceImplementationB, type)
{
  type.AddBaseClasses<ITestInterface>();
}

// Test that an interface of a certain class type can be created from an object of a type that derives from the first type.
KM_TEST("KM/RTTI/Object/DerivedClass")
{
  System const rttiSystem;

  {
    Interface<ITestInterface> const interface{ Object::MakeDefault<CTestInterfaceImplementationA>() };
    KM_TEST_REQUIRED(interface.IsValid());
    KM_TEST_REQUIRED(interface);
    KM_TEST_REQUIRED(interface.GetType() == queryType<CTestInterfaceImplementationA>());
    KM_TEST_REQUIRED(interface.GetCvrType() == queryCvrType<CTestInterfaceImplementationA>());
    KM_TEST_REQUIRED(interface.GetPointer() != nullptr);
    KM_TEST_REQUIRED(interface.operator->() == interface.GetPointer());
    KM_TEST_REQUIRED(&interface.GetValue() == interface.GetPointer());
    KM_TEST_REQUIRED(&interface.operator*() == interface.GetPointer());
    KM_TEST_REQUIRED(interface.GetObject().GetType() == interface.GetType());
    KM_TEST_REQUIRED(interface.GetObject().Cast(interface.GetType()) == interface.GetPointer());
    KM_TEST_REQUIRED(interface->Function(51.f, 4.f) == CTestInterfaceImplementationA{}.Function(51.f, 4.f));
  }

  {
    Interface<ITestInterface> const interface{ Object::MakeDefault<CTestInterfaceImplementationB>() };
    KM_TEST_REQUIRED(interface.IsValid());
    KM_TEST_REQUIRED(interface);
    KM_TEST_REQUIRED(interface.GetType() == queryType<CTestInterfaceImplementationB>());
    KM_TEST_REQUIRED(interface.GetCvrType() == queryCvrType<CTestInterfaceImplementationB>());
    KM_TEST_REQUIRED(interface.GetPointer() != nullptr);
    KM_TEST_REQUIRED(interface.operator->() == interface.GetPointer());
    KM_TEST_REQUIRED(&interface.GetValue() == interface.GetPointer());
    KM_TEST_REQUIRED(&interface.operator*() == interface.GetPointer());
    KM_TEST_REQUIRED(interface.GetObject().GetType() == interface.GetType());
    KM_TEST_REQUIRED(interface.GetObject().Cast(interface.GetType()) == interface.GetPointer());
    KM_TEST_REQUIRED(interface->Function(77.f, 3.f) == CTestInterfaceImplementationB{}.Function(77.f, 3.f));
  }
}

// Test that Interface::Reset() without arguments moves the object owned by Interface out of it.
// Also test that Interface::Reset() with an Object argument assigns the new object to the interface and releases the old one.
KM_TEST("KM/RTTI/Interface/Reset")
{
  System const rttiSystem;

  {
    // Calling Reset() should give us the object that was owned by the interface.
    Interface<SimpleStruct> interface { Object::MakeCopy<SimpleStruct>({ 68 }) };
    KM_TEST_REQUIRED(interface);

    Object const oldObject = interface.Reset();
    KM_TEST_REQUIRED(!interface);
    KM_TEST_REQUIRED(interface.GetObject().IsEmpty());
    KM_TEST_REQUIRED(oldObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(oldObject.Cast<SimpleStruct const>()->a == 68);
  }

  {
    // Calling Reset(Object const&) should replace the object owned by the interface with the new one.
    Interface<SimpleStruct> interface { Object::MakeCopy<SimpleStruct>({ 33 }) };
    KM_TEST_REQUIRED(interface);

    Object const newObject = Object::MakeCopy<SimpleStruct>({ 50 });
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>()->a == 50);

    Object const oldObject = interface.Reset(newObject);
    KM_TEST_REQUIRED(interface);
    KM_TEST_REQUIRED(interface->a == 50);
    KM_TEST_REQUIRED(oldObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(oldObject.Cast<SimpleStruct const>()->a == 33);
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>()->a == 50);
  }

  {
    // Calling Reset(Object&&) should replace the object owned by the interface with the new one.
    Interface<SimpleStruct> interface { Object::MakeCopy<SimpleStruct>({ 326 }) };
    KM_TEST_REQUIRED(interface);

    Object newObject = Object::MakeCopy<SimpleStruct>({ 9 });
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>()->a == 9);

    Object const oldObject = interface.Reset(std::move(newObject));
    KM_TEST_REQUIRED(interface);
    KM_TEST_REQUIRED(interface->a == 9);
    KM_TEST_REQUIRED(oldObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(oldObject.Cast<SimpleStruct const>()->a == 326);
    KM_TEST_REQUIRED(newObject.IsEmpty());
  }
}

// Test that assigment operators behave like Reset().
KM_TEST("KM/RTTI/Interface/AssignmentOperator")
{
  System const rttiSystem;

  {
    // operator=(Object const&).
    Interface<SimpleStruct> interface{ Object::MakeCopy<SimpleStruct>({ 24 }) };
    KM_TEST_REQUIRED(interface);
    KM_TEST_REQUIRED(interface->a == 24);

    Object const newObject = Object::MakeCopy<SimpleStruct>({ 90 });
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>()->a == 90);

    interface = newObject;
    KM_TEST_REQUIRED(interface);
    KM_TEST_REQUIRED(interface->a == 90);
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>()->a == 90);
  }

  {
    // operator=(Object&&).
    Interface<SimpleStruct> interface{ Object::MakeCopy<SimpleStruct>({ 70 }) };
    KM_TEST_REQUIRED(interface);
    KM_TEST_REQUIRED(interface->a == 70);

    Object newObject = Object::MakeCopy<SimpleStruct>({ -1 });
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>() != nullptr);
    KM_TEST_REQUIRED(newObject.Cast<SimpleStruct const>()->a == -1);

    interface = std::move(newObject);
    KM_TEST_REQUIRED(interface);
    KM_TEST_REQUIRED(interface->a == -1);
    KM_TEST_REQUIRED(newObject.IsEmpty());
  }

  {
    // operator=(Interface const&).
    Interface<SimpleStruct> interfaceA{ Object::MakeCopy<SimpleStruct>({ 22 }) };
    KM_TEST_REQUIRED(interfaceA);
    KM_TEST_REQUIRED(interfaceA->a == 22);

    Interface<SimpleStruct> interfaceB{ Object::MakeCopy<SimpleStruct>({ 21 }) };
    KM_TEST_REQUIRED(interfaceB);
    KM_TEST_REQUIRED(interfaceB->a == 21);

    interfaceA = interfaceB;
    KM_TEST_REQUIRED(interfaceA);
    KM_TEST_REQUIRED(interfaceA->a == 21);
    KM_TEST_REQUIRED(interfaceB);
    KM_TEST_REQUIRED(interfaceB->a == 21);
  }

  {
    // operator=(Interface&&).
    Interface<SimpleStruct> interfaceA{ Object::MakeCopy<SimpleStruct>({ 7 }) };
    KM_TEST_REQUIRED(interfaceA);
    KM_TEST_REQUIRED(interfaceA->a == 7);

    Interface<SimpleStruct> interfaceB{ Object::MakeCopy<SimpleStruct>({ 1001 }) };
    KM_TEST_REQUIRED(interfaceB);
    KM_TEST_REQUIRED(interfaceB->a == 1001);

    interfaceA = std::move(interfaceB);
    KM_TEST_REQUIRED(interfaceA);
    KM_TEST_REQUIRED(interfaceA->a == 1001);
    KM_TEST_REQUIRED(!interfaceB);
    KM_TEST_REQUIRED(interfaceB.GetObject().IsEmpty());
  }
}
}
