//!
//! @file   Utils.cc
//! @author KanjiMachine
//! @brief  Utility functions for unit tests.
//!

#include "Utils.h"

// KM.RTTI
#include <KM/RTTI/DefaultData.h>
#include <KM/RTTI/Extenders/NativeTypeInfoExtender.h>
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
#include <iomanip>
#include <memory>
#include <type_traits>

namespace km::rtti::test
{
namespace
{
//! Extract the type's name.
//! @param t_type The type from which to extract the name.
//! @param t_inline If true then surrounding quotes are omitted.
//! @return The type's name.
std::string getTypeName(Type t_type, bool t_inline = false)
{
  if (!t_type.IsValid())
  {
    return "<Invalid>";
  }

  std::string name;
  if (!t_inline)
  {
    name.append("'");
  }
  name.append(t_type.GetName());
  if (!t_inline)
  {
    name.append("'");
  }
  return name;
}

//! Extract the type's name, including its cvr (const/volatile/reference) qualifiers.
//! @param t_type The type from which to extract the name.
//! @param t_inline If true then surrounding quotes are omitted.
//! @return The cvr-qualified type's name.
std::string getTypeName(CvrType t_type, bool t_inline = false)
{
  if (!t_type.IsValid())
  {
    return "<Invalid>";
  }

  std::string name;
  if (!t_inline)
  {
    name.append("'");
  }
  name.append(t_type.GetUnqualifiedType().GetName());
  if (t_type.IsConst())
  {
    name.append(" const");
  }
  if (t_type.IsVolatile())
  {
    name.append(" volatile");
  }
  if (t_type.IsRValueReference())
  {
    name.append("&&");
  }
  else if (t_type.IsReference())
  {
    name.append("&");
  }
  if (!t_inline)
  {
    name.append("'");
  }
  return name;
}

//! @brief Display a boolean value as YES/NO.
//! @param t_value The boolean value to display.
//! @return Either the string "YES" or "NO", depending on t_value.
char const* yesOrNo(bool t_value)
{
  return t_value ? "YES" : "NO";
}

//! @return A string with the list of enumerators for t_type.
std::string getEnumerators(Type t_type)
{
  std::size_t const count = t_type.GetEnumeratorsCount();
  if (count == 0)
  {
    return "<Empty>";
  }

  std::string list;
  for (std::size_t i = 0; i < count; ++i)
  {
    if (!list.empty())
    {
      list.append(", ");
    }
    list.append(t_type.GetEnumeratorName(i));
  }
  return list;
}

//! @return A string with the list of base types for t_type.
std::string getBaseClasses(Type t_type)
{
  std::size_t const count = t_type.GetBaseClassesCount();
  if (count == 0)
  {
    return "<None>";
  }

  std::string list;
  for (size_t i = 0; i < count; ++i)
  {
    if (!list.empty())
    {
      list.append(", ");
    }
    list.append(getTypeName(t_type.GetBaseClass(i)));
  }
  return list;
}

//! Extract the list of argument types as a single string.
//! @param t_type The type from which to extract the argument types as string.
//! @param t_inline If true then surrounding quotes are omitted and an empty string is returned if the argument types list is empty.
//! @return A string with the list of argument types for t_type.
std::string getArgumentTypes(Type t_type, bool t_inline = false)
{
  Span<CvrType const> const argumentTypes = t_type.GetArgumentTypes();
  if (argumentTypes.empty())
  {
    return t_inline ? "" : "<None>";
  }

  std::string list;
  for (CvrType argumentType : argumentTypes)
  {
    if (!list.empty())
    {
      list.append(", ");
    }
    list.append(getTypeName(argumentType, t_inline));
  }
  return list;
}
}

void dumpRegistry(Logger& t_logger, const Registry& t_registry)
{
  // Types.
  Span<Type const> const types = t_registry.GetTypes();
  t_logger.Log() << "Types: " << types.size();
  {
    Logger::IndentScope const typesScope(t_logger);
    for (Type const type : types)
    {
      dumpType(t_logger, type);
    }
  }

  // Variables.
  Span<Variable const> const variables = t_registry.GetVariables();
  t_logger.Log() << "Variables: " << variables.size();
  {
    Logger::IndentScope const variablesScope(t_logger);
    for (Variable const variable : variables)
    {
      dumpVariable(t_logger, variable);
    }
  }

  // Functions.
  Span<Function const> const functions = t_registry.GetFunctions();
  t_logger.Log() << "Functions: " << functions.size();
  {
    Logger::IndentScope const functionsScope(t_logger);
    for (Function const function : functions)
    {
      dumpFunction(t_logger, function);
    }
  }
}

void dumpType(Logger& t_logger, Type t_type)
{
  t_logger.Log() << getTypeName(t_type, true);

  Logger::IndentScope const typeScope(t_logger);

  t_logger.Log() << "Is void? " << yesOrNo(t_type.IsVoid());
  t_logger.Log() << "Is arithmetic? " << yesOrNo(t_type.IsArithmetic());
  t_logger.Log() << "Is pointer? " << yesOrNo(t_type.IsPointer());
  t_logger.Log() << "Is enum? " << yesOrNo(t_type.IsEnum());
  t_logger.Log() << "Is class? " << yesOrNo(t_type.IsClass());
  t_logger.Log() << "Is union? " << yesOrNo(t_type.IsUnion());
  t_logger.Log() << "Is function? " << yesOrNo(t_type.IsFunction());
  t_logger.Log() << "Is member pointer? " << yesOrNo(t_type.IsMemberPointer());
  t_logger.Log() << "Is member object pointer? " << yesOrNo(t_type.IsMemberObjectPointer());
  t_logger.Log() << "Is member function pointer? " << yesOrNo(t_type.IsMemberFunctionPointer());
  t_logger.Log() << "Is default constructible? " << yesOrNo(t_type.IsDefaultConstructible());
  t_logger.Log() << "Is copy constructible? " << yesOrNo(t_type.IsCopyConstructible());
  t_logger.Log() << "Is move constructible? " << yesOrNo(t_type.IsMoveConstructible());
  t_logger.Log() << "Is destructible? " << yesOrNo(t_type.IsDestructible());
  t_logger.Log() << "Is copy assignable? " << yesOrNo(t_type.IsCopyAssignable());
  t_logger.Log() << "Is move assignable? " << yesOrNo(t_type.IsMoveAssignable());
  t_logger.Log() << "Size: " << t_type.GetSize();
  t_logger.Log() << "Alignment: " << t_type.GetAlignment();

  if (t_type.IsPointer())
  {
    t_logger.Log() << "Pointee type: " << getTypeName(t_type.GetPointeeType());
  }
  if (t_type.IsEnum())
  {
    t_logger.Log() << "Underlying type: " << getTypeName(t_type.GetUnderlyingType());
    t_logger.Log() << "Enumerators: " << getEnumerators(t_type);
  }
  if (t_type.IsClass())
  {
    t_logger.Log() << "Base classes: " << getBaseClasses(t_type);

    std::size_t const variablesCount = t_type.GetVariablesCount();
    if (variablesCount == 0)
    {
      t_logger.Log("Member variables: <None>");
    }
    else
    {
      t_logger.Log() << "Member variables: " << variablesCount;

      Logger::IndentScope const variablesScope(t_logger);
      for (std::size_t i = 0; i < variablesCount; ++i)
      {
        dumpVariable(t_logger, t_type.GetVariable(i));
      }
    }

    size_t const functionsCount = t_type.GetFunctionsCount();
    if (functionsCount == 0)
    {
      t_logger.Log("Member functions: <None>");
    }
    else
    {
      t_logger.Log() << "Member functions: " << functionsCount;

      Logger::IndentScope const variablesScope(t_logger);
      for (std::size_t i = 0; i < functionsCount; ++i)
      {
        dumpFunction(t_logger, t_type.GetFunction(i));
      }
    }
  }
  if (t_type.IsFunction() || t_type.IsMemberFunctionPointer())
  {
    t_logger.Log() << "Return type: " << getTypeName(t_type.GetReturnType());
    t_logger.Log() << "Argument types: " << getArgumentTypes(t_type);
  }

  dumpData(t_logger, t_type);
}

void dumpVariable(Logger& t_logger, Variable t_variable)
{
  if (t_variable.IsGlobal())
  {
    // Print global variables names differently.
    t_logger.Log() <<
      (t_variable.IsStaticMember() ? "static " : "") <<
      t_variable.GetName();
  }
  else
  {
    t_logger.Log() <<
      (t_variable.IsStaticMember() ? "static " : "") <<
      getTypeName(t_variable.GetType(), true) << " " <<
      t_variable.GetName();
  }

  Logger::IndentScope const dataScope(t_logger);
  t_logger.Log() << "Name: '" << t_variable.GetName() << "'";
  t_logger.Log() << "Type: " << getTypeName(t_variable.GetType());
  t_logger.Log() << "Object type: " << getTypeName(t_variable.GetObjectType());
  t_logger.Log() << "Is global? " << yesOrNo(t_variable.IsGlobal());
  t_logger.Log() << "Is member? " << yesOrNo(t_variable.IsMember());
  t_logger.Log() << "Is static member? " << yesOrNo(t_variable.IsStaticMember());
  t_logger.Log() << "Is non-static member? " << yesOrNo(t_variable.IsNonStaticMember());
  dumpData(t_logger, t_variable);
}

void dumpFunction(Logger& t_logger, Function t_function)
{
  Type const functionType = t_function.GetType();

  if (t_function.IsGlobal())
  {
    // Print global functions names differently.
    t_logger.Log() <<
      (t_function.IsStaticMember() ? "static " : "") <<
      t_function.GetName();
  }
  else
  {
    t_logger.Log() <<
      (t_function.IsStaticMember() ? "static " : "") <<
      getTypeName(functionType.GetReturnType(), true) << " " <<
      t_function.GetName() << "(" <<
      getArgumentTypes(functionType, true) << ")" <<
      (t_function.IsConst() ? " const" : "");
  }

  Logger::IndentScope const dataScope(t_logger);
  t_logger.Log() << "Name: '" << t_function.GetName() << "'";
  t_logger.Log() << "Type: " << getTypeName(t_function.GetType());
  t_logger.Log() << "Object type: " << getTypeName(t_function.GetObjectType());
  t_logger.Log() << "Object cvr-type: " << getTypeName(t_function.GetObjectCvrType());
  t_logger.Log() << "Is global? " << yesOrNo(t_function.IsGlobal());
  t_logger.Log() << "Is member? " << yesOrNo(t_function.IsMember());
  t_logger.Log() << "Is static member? " << yesOrNo(t_function.IsStaticMember());
  t_logger.Log() << "Is non-static member? " << yesOrNo(t_function.IsNonStaticMember());
  t_logger.Log() << "Is const? " << yesOrNo(t_function.IsConst());
  t_logger.Log() << "Is invokable? " << yesOrNo(t_function.IsInvokable());
  dumpData(t_logger, t_function);
}
}
