//!
//! @file   UnitTests/Variable.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::Variable.
//!

// KM.RTTI
#include <KM/RTTI/DefaultData.h>
#include <KM/RTTI/ExtensionFramework.h>
#include <KM/RTTI/Object.h>
#include <KM/RTTI/System.h>
#include <KM/RTTI/Type.h>
#include <KM/RTTI/Variable.h>

// KM.Test
#include <KM/Test/TestFramework.h>

// C++
#include <memory>
#include <type_traits>

namespace km::rtti::test
{
using namespace km::test;

// Test the IsValid() and Invalid() methods of Variable.
KM_TEST("KM/RTTI/Variable/Invalid")
{
  System const rttiSystem;

  Variable const invalidVariable;
  Variable const invalidVariable2 = Variable::Invalid();
  KM_TEST_REQUIRED(!invalidVariable.IsValid());
  KM_TEST_REQUIRED(!invalidVariable2.IsValid());
  KM_TEST_REQUIRED(invalidVariable == invalidVariable2);
}

//! @brief Global non-const variable for unit tests.
int g_globalVariable = 1;

//! @brief Global const variable for unit tests.
int const g_globalConstVariable = 2;

KM_RTTI_EXTEND_NATIVE_VARIABLE(g_globalVariable, variable)
{
  variable.AddData<default_data::Label>("Global variable");
  variable.AddData<default_data::Description>("Global variable for RTTI unit tests.");
}

KM_RTTI_EXTEND_NATIVE_VARIABLE(g_globalConstVariable, variable)
{
  variable.AddData<default_data::Label>("Global const variable");
  variable.AddData<default_data::Description>("Global const variable for RTTI unit tests.");
}

// Test that reflected global variables can be accessed correctly.
KM_TEST("KM/RTTI/Variable/Global")
{
  System const rttiSystem;

  // Non-const global variable.
  Variable const globalVariable = queryVariable<std::addressof(g_globalVariable)>();
  KM_TEST_REQUIRED(globalVariable.IsValid());
  // The name of global variables is implementation-defined.
  KM_TEST_REQUIRED(globalVariable.GetType() == queryCvrType<decltype(g_globalVariable)>());
  KM_TEST_REQUIRED(!globalVariable.GetObjectType().IsValid());
  KM_TEST_REQUIRED(globalVariable.IsGlobal());
  KM_TEST_REQUIRED(!globalVariable.IsMember());
  KM_TEST_REQUIRED(!globalVariable.IsStaticMember());

  // Const global variable.
  Variable const globalConstVariable = queryVariable<std::addressof(g_globalConstVariable)>();
  KM_TEST_REQUIRED(globalConstVariable.IsValid());
  KM_TEST_REQUIRED(globalConstVariable.GetType() == queryCvrType<decltype(g_globalConstVariable)>());
  KM_TEST_REQUIRED(!globalConstVariable.GetObjectType().IsValid());
  KM_TEST_REQUIRED(globalConstVariable.IsGlobal());
  KM_TEST_REQUIRED(!globalConstVariable.IsMember());
  KM_TEST_REQUIRED(!globalConstVariable.IsStaticMember());

  // All the variables must be different.
  KM_TEST_REQUIRED(globalConstVariable != globalVariable);
}

//! @brief Struct type with member variables for RTTI unit tests.
struct TestVariable
{
  int                      nonStaticMember      = 17;
  float const              nonStaticConstMember = 3.14;
  inline static bool       s_staticMember       = true;
  inline static char const s_staticConstMember  = 'x';
};

KM_RTTI_EXTEND_NATIVE_TYPE(TestVariable, type)
{
  using namespace std::string_view_literals;

  type.AddData<default_data::Label>("Variable Test");
  type.AddData<default_data::Description>("Struct type with member variables for RTTI unit tests.");

  if (auto variable = type.AddVariable<&TestVariable::nonStaticMember>("nonStaticMember"sv))
  {
    variable.AddData<default_data::Label>("Non-static non-const member");
  }

  if (auto variable = type.AddVariable<&TestVariable::nonStaticConstMember>("nonStaticConstMember"sv))
  {
    variable.AddData<default_data::Label>("Non-static const member");
  }

  if (auto variable = type.AddVariable<&TestVariable::s_staticMember>("s_staticMember"sv))
  {
    variable.AddData<default_data::Label>("Static non-const member");
  }

  if (auto variable = type.AddVariable<&TestVariable::s_staticConstMember>("s_staticConstMember"sv))
  {
    variable.AddData<default_data::Label>("Static const member");
  }
}

// Test that member variables are reflected correctly.
KM_TEST("KM/RTTI/Variable/Member")
{
  using namespace std::string_view_literals;

  System const rttiSystem;

  Type const type = queryType<TestVariable>();
  KM_TEST_REQUIRED(type.GetVariablesCount() == 4);

  // Non-static non-const member.
  Variable const nonStaticMember = type.GetVariable(0);
  KM_TEST_REQUIRED(nonStaticMember.IsValid());
  KM_TEST_REQUIRED(nonStaticMember.GetName() == "nonStaticMember"sv);
  KM_TEST_REQUIRED(nonStaticMember.GetType() == queryCvrType<decltype(TestVariable::nonStaticMember)>());
  KM_TEST_REQUIRED(nonStaticMember.GetObjectType() == queryType<TestVariable>());
  KM_TEST_REQUIRED(!nonStaticMember.IsGlobal());
  KM_TEST_REQUIRED(nonStaticMember.IsMember());
  KM_TEST_REQUIRED(!nonStaticMember.IsStaticMember());

  // Non-static const member.
  Variable const nonStaticConstMember = type.GetVariable(1);
  KM_TEST_REQUIRED(nonStaticConstMember.IsValid());
  KM_TEST_REQUIRED(nonStaticConstMember.GetName() == "nonStaticConstMember"sv);
  KM_TEST_REQUIRED(nonStaticConstMember.GetType() == queryCvrType<decltype(TestVariable::nonStaticConstMember)>());
  KM_TEST_REQUIRED(nonStaticConstMember.GetObjectType() == queryType<TestVariable>());
  KM_TEST_REQUIRED(!nonStaticConstMember.IsGlobal());
  KM_TEST_REQUIRED(nonStaticConstMember.IsMember());
  KM_TEST_REQUIRED(!nonStaticConstMember.IsStaticMember());

  // Static non-const member.
  Variable const staticMember = type.GetVariable(2);
  KM_TEST_REQUIRED(staticMember.IsValid());
  KM_TEST_REQUIRED(staticMember.GetName() == "s_staticMember"sv);
  KM_TEST_REQUIRED(staticMember.GetType() == queryType<decltype(TestVariable::s_staticMember)>());
  KM_TEST_REQUIRED(staticMember.GetObjectType() == queryType<TestVariable>());
  KM_TEST_REQUIRED(!staticMember.IsGlobal());
  KM_TEST_REQUIRED(staticMember.IsMember());
  KM_TEST_REQUIRED(staticMember.IsStaticMember());

  // Static const member.
  Variable const staticConstMember = type.GetVariable(3);
  KM_TEST_REQUIRED(staticConstMember.IsValid());
  KM_TEST_REQUIRED(staticConstMember.GetName() == "s_staticConstMember"sv);
  KM_TEST_REQUIRED(staticConstMember.GetType() == queryType<decltype(TestVariable::s_staticConstMember)>());
  KM_TEST_REQUIRED(staticConstMember.GetObjectType() == queryType<TestVariable>());
  KM_TEST_REQUIRED(!staticConstMember.IsGlobal());
  KM_TEST_REQUIRED(staticConstMember.IsMember());
  KM_TEST_REQUIRED(staticConstMember.IsStaticMember());

  // No other variables.
  KM_TEST_REQUIRED(!type.GetVariable(4).IsValid());

  // All the variables must be different.
  KM_TEST_REQUIRED(nonStaticConstMember != nonStaticMember);
  KM_TEST_REQUIRED(staticMember         != nonStaticMember);
  KM_TEST_REQUIRED(staticMember         != nonStaticConstMember);
  KM_TEST_REQUIRED(staticConstMember    != nonStaticMember);
  KM_TEST_REQUIRED(staticConstMember    != nonStaticConstMember);
  KM_TEST_REQUIRED(staticConstMember    != staticMember);
}

// Test that reflected variables can be accessed correctly.
KM_TEST("KM/RTTI/Variable/Access")
{
  using namespace std::string_view_literals;

  System const rttiSystem;

  // Global variables.
  {
    // Non-const global variable.
    Variable const globalVariable = queryVariable<std::addressof(g_globalVariable)>();

    // Access to a non-const global variable must yield a non-const reference to the variable.
    Object const object = globalVariable.Access();
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<decltype(g_globalVariable)>());
    KM_TEST_REQUIRED(!object.IsConst());
    KM_TEST_REQUIRED(object.IsReference());
    KM_TEST_REQUIRED(object.Cast<decltype(g_globalVariable)>() == std::addressof(g_globalVariable));
  }

  {
    // Const global variable.
    Variable const globalConstVariable = queryVariable<std::addressof(g_globalConstVariable)>();

    // Access to a const global variable must yield a const reference to the variable.
    Object const object = globalConstVariable.Access();
    KM_TEST_REQUIRED(!object.IsEmpty());
    KM_TEST_REQUIRED(object.GetType() == queryType<decltype(g_globalConstVariable)>());
    KM_TEST_REQUIRED(object.IsConst());
    KM_TEST_REQUIRED(object.IsReference());
    KM_TEST_REQUIRED(object.Cast<decltype(g_globalConstVariable)>() == std::addressof(g_globalConstVariable));
  }

  // Member variables.
  Type const type = queryType<TestVariable>();
  TestVariable value;

  Object const object = Object::MakeReference(value);
  KM_TEST_REQUIRED(object.Cast<TestVariable>() == &value);

  Object const constObject = Object::MakeConstReference(value);
  KM_TEST_REQUIRED(constObject.Cast<TestVariable const>() == &value);

  Object memberObject;

  {
    // Non-static non-const member.
    static_assert(!std::is_const_v<decltype(TestVariable::nonStaticMember)>, "TestVariable::nonStaticMember must be non-const.");
    Variable const nonStaticMember = type.FindVariable("nonStaticMember"sv);

    // Access the non-const member variable of a non-const object must yield a non-const reference to the member.
    memberObject = nonStaticMember.Access(object);
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::nonStaticMember)>());
    KM_TEST_REQUIRED(!memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::nonStaticMember)>() == std::addressof(value.nonStaticMember));

    // Access the non-const member variable of a const object must yield a const reference to the member.
    memberObject = nonStaticMember.Access(constObject);
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::nonStaticMember)>());
    KM_TEST_REQUIRED(memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::nonStaticMember) const>() == std::addressof(value.nonStaticMember));
  }

  {
    // Non-static const member.
    static_assert(std::is_const_v<decltype(TestVariable::nonStaticConstMember)>, "TestVariable::nonStaticConstMember must be const.");
    Variable const nonStaticConstMember = type.FindVariable("nonStaticConstMember"sv);

    // Access the const member variable of a non-const object must yield a const reference to the member.
    memberObject = nonStaticConstMember.Access(object);
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::nonStaticConstMember)>());
    KM_TEST_REQUIRED(memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::nonStaticConstMember)>() == std::addressof(value.nonStaticConstMember));

    // Access the const member variable of a const object must yield a const reference to the member.
    memberObject = nonStaticConstMember.Access(constObject);
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::nonStaticConstMember)>());
    KM_TEST_REQUIRED(memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::nonStaticConstMember)>() == std::addressof(value.nonStaticConstMember));
  }

  {
    // Static non-const member.
    static_assert(!std::is_const_v<decltype(TestVariable::s_staticMember)>, "TestVariable::s_staticMember must be non-const.");
    Variable const staticMember = type.FindVariable("s_staticMember"sv);

    // Access the non-const static member variable must yield a non-const reference to the member, regardless of the object.
    memberObject = staticMember.Access();
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::s_staticMember)>());
    KM_TEST_REQUIRED(!memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::s_staticMember)>() == std::addressof(TestVariable::s_staticMember));

    memberObject = staticMember.Access(object);
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::s_staticMember)>());
    KM_TEST_REQUIRED(!memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::s_staticMember)>() == std::addressof(TestVariable::s_staticMember));

    memberObject = staticMember.Access(constObject);
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::s_staticMember)>());
    KM_TEST_REQUIRED(!memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::s_staticMember)>() == std::addressof(TestVariable::s_staticMember));
  }

  {
    // Static const member.
    static_assert(std::is_const_v<decltype(TestVariable::s_staticConstMember)>, "TestVariable::s_staticConstMember must be const.");
    Variable const staticConstMember = type.FindVariable("s_staticConstMember"sv);

    // Access the const static member variable must yield a const reference to the member, regardless of the object.
    memberObject = staticConstMember.Access();
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::s_staticConstMember)>());
    KM_TEST_REQUIRED(memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::s_staticConstMember)>() == std::addressof(TestVariable::s_staticConstMember));

    memberObject = staticConstMember.Access(object);
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::s_staticConstMember)>());
    KM_TEST_REQUIRED(memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::s_staticConstMember)>() == std::addressof(TestVariable::s_staticConstMember));

    memberObject = staticConstMember.Access(constObject);
    KM_TEST_REQUIRED(!memberObject.IsEmpty());
    KM_TEST_REQUIRED(memberObject.GetType() == queryType<decltype(TestVariable::s_staticConstMember)>());
    KM_TEST_REQUIRED(memberObject.IsConst());
    KM_TEST_REQUIRED(memberObject.IsReference());
    KM_TEST_REQUIRED(memberObject.Cast<decltype(TestVariable::s_staticConstMember)>() == std::addressof(TestVariable::s_staticConstMember));
  }
}
}
