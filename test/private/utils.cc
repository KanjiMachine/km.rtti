//!
//! @file   utils.cc
//! @author KanjiMachine
//! @brief  Utility functions for unit tests.
//!

#include "utils.h"

// KM.RTTI
#include <km/rtti/assert.h>
#include <km/rtti/default_data.h>
#include <km/rtti/extenders/native_type_info_extender.h>
#include <km/rtti/formal_argument.h>
#include <km/rtti/function.h>
#include <km/rtti/object.h>
#include <km/rtti/registry.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>
#include <km/rtti/info/type_info.h>
#include <km/rtti/variable.h>

// KM.Test
#include <KM/Test/Test.h>

// C++
#include <cstring>
#include <exception>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <type_traits>

namespace km::rtti::test
{
namespace
{
//! @brief Custom exception class thrown by the assert handler.
class AssertHandlerException : public std::runtime_error
{
public:
	AssertHandlerException() :
		std::runtime_error("KM_RTTI_ASSERT")
	{
	}
};

class AssertHandler : public IAssertHandler
{
public:
	// IAssertHandler
	virtual void AssertCallback(AssertInfo const& t_info) override
	{
		// Print the assert's details.
		log() << "An assert has been triggered inside KM.RTTI! Here are the details:";
		log() << "  File:      " << t_info.fileName;
		log() << "  Line:      " << t_info.lineNumber;
		log() << "  Condition: " << t_info.condition;
		if (!t_info.message.empty())
		{
			log() << "  Message:   " << t_info.message;
		}

		// KM.RTTI is transparent for exceptions, which means it doesn't use them, but the code is exception-safe (so they can pass through the library).
		// An uncaught exception in a test will cause the test to fail.
		throw AssertHandlerException{};
	}
	// ~IAssertHandler
};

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

ScopedAssertHandler::ScopedAssertHandler() :
	m_pPreviousHandler(installAssertHandler(new AssertHandler))
{
}

ScopedAssertHandler::~ScopedAssertHandler()
{
	delete installAssertHandler(m_pPreviousHandler);
}

bool isAssertException()
{
	std::exception_ptr const pCurrentException = std::current_exception();
	try
	{
		if (pCurrentException)
		{
			std::rethrow_exception(pCurrentException);
		}
	}
	catch (AssertHandlerException const& e_error)
	{
		return true;
	}

	// This is not the exception thrown by the assert handler.
	return false;
}

void dumpRegistry(Registry const& t_registry)
{
	// Types.
	Span<Type const> const types = t_registry.GetTypes();
	log() << "Types: " << types.size();
	{
		LogIndent const typesScope;
		for (Type const type : types)
		{
			dumpType(type);
		}
	}

	// Variables.
	Span<Variable const> const variables = t_registry.GetVariables();
	log() << "Variables: " << variables.size();
	{
		LogIndent const variablesScope;
		for (Variable const variable : variables)
		{
			dumpVariable(variable);
		}
	}

	// Functions.
	Span<Function const> const functions = t_registry.GetFunctions();
	log() << "Functions: " << functions.size();
	{
		LogIndent const functionsScope;
		for (Function const function : functions)
		{
			dumpFunction(function);
		}
	}
}

void dumpType(Type t_type)
{
	log() << getTypeName(t_type, true);

	LogIndent const typeScope;

	log() << "Name: '" << t_type.GetName() << "'";
	log() << "Is void? " << yesOrNo(t_type.IsVoid());
	log() << "Is arithmetic? " << yesOrNo(t_type.IsArithmetic());
	log() << "Is pointer? " << yesOrNo(t_type.IsPointer());
	log() << "Is enum? " << yesOrNo(t_type.IsEnum());
	log() << "Is class? " << yesOrNo(t_type.IsClass());
	log() << "Is union? " << yesOrNo(t_type.IsUnion());
	log() << "Is function? " << yesOrNo(t_type.IsFunction());
	log() << "Is member pointer? " << yesOrNo(t_type.IsMemberPointer());
	log() << "Is member object pointer? " << yesOrNo(t_type.IsMemberObjectPointer());
	log() << "Is member function pointer? " << yesOrNo(t_type.IsMemberFunctionPointer());
	log() << "Is default constructible? " << yesOrNo(t_type.IsDefaultConstructible());
	log() << "Is copy constructible? " << yesOrNo(t_type.IsCopyConstructible());
	log() << "Is move constructible? " << yesOrNo(t_type.IsMoveConstructible());
	log() << "Is destructible? " << yesOrNo(t_type.IsDestructible());
	log() << "Is copy assignable? " << yesOrNo(t_type.IsCopyAssignable());
	log() << "Is move assignable? " << yesOrNo(t_type.IsMoveAssignable());
	log() << "Size: " << t_type.GetSize();
	log() << "Alignment: " << t_type.GetAlignment();

	if (t_type.IsPointer())
	{
		log() << "Pointee type: " << getTypeName(t_type.GetPointeeType());
		log() << "Can be dereferenced? " << yesOrNo(t_type.CanBeDereferenced());
	}
	if (t_type.IsEnum())
	{
		log() << "Underlying type: " << getTypeName(t_type.GetUnderlyingType());
		log() << "Enumerators: " << getEnumerators(t_type);
	}
	if (t_type.IsClass())
	{
		log() << "Base classes: " << getBaseClasses(t_type);

		std::size_t const variablesCount = t_type.GetVariablesCount();
		if (variablesCount == 0)
		{
			log("Member variables: <None>");
		}
		else
		{
			log() << "Member variables: " << variablesCount;

			LogIndent const variablesScope;
			for (std::size_t i = 0; i < variablesCount; ++i)
			{
				dumpVariable(t_type.GetVariable(i));
			}
		}
	}
	if (t_type.IsFunction() || t_type.IsMemberFunctionPointer())
	{
		log() << "Return type: " << getTypeName(t_type.GetReturnType());
		log() << "Argument types: " << getArgumentTypes(t_type);
	}

	size_t const functionsCount = t_type.GetFunctionsCount();
	if (functionsCount == 0)
	{
		log("Member functions: <None>");
	}
	else
	{
		log() << "Member functions: " << functionsCount;

		LogIndent const functionsScope;
		for (std::size_t i = 0; i < functionsCount; ++i)
		{
			dumpFunction(t_type.GetFunction(i));
		}
	}

	dumpData(t_type);
}

void dumpVariable(Variable t_variable)
{
	if (t_variable.IsGlobal())
	{
		// Print global variables names differently.
		log() <<
			(t_variable.IsStaticMember() ? "static " : "") <<
			t_variable.GetName();
	}
	else
	{
		log() <<
			(t_variable.IsStaticMember() ? "static " : "") <<
			getTypeName(t_variable.GetType(), true) << " " <<
			t_variable.GetName();
	}

	LogIndent const dataScope;
	log() << "Name: '" << t_variable.GetName() << "'";
	log() << "Type: " << getTypeName(t_variable.GetType());
	log() << "Object type: " << getTypeName(t_variable.GetObjectType());
	log() << "Is global? " << yesOrNo(t_variable.IsGlobal());
	log() << "Is member? " << yesOrNo(t_variable.IsMember());
	log() << "Is static member? " << yesOrNo(t_variable.IsStaticMember());
	log() << "Is non-static member? " << yesOrNo(t_variable.IsNonStaticMember());
	dumpData(t_variable);
}

void dumpFunction(Function t_function)
{
	if (t_function.IsGlobal())
	{
		// Print global functions names differently.
		log() <<
			(t_function.IsStaticMember() ? "static " : "") <<
			t_function.GetName();
	}
	else
	{
		std::string argumentsTypesWithNames;
		for (std::size_t i = 0; i < t_function.GetFormalArgumentsCount(); ++i)
		{
			if (!argumentsTypesWithNames.empty())
			{
				argumentsTypesWithNames.append(", ");
			}

			FormalArgument const formalArgument = t_function.GetFormalArgument(i);
			argumentsTypesWithNames.append(getTypeName(formalArgument.GetType(), true));
			std::string_view const formalArgumentName = formalArgument.GetName();
			if (!formalArgumentName.empty())
			{
				argumentsTypesWithNames.append(" ");
				argumentsTypesWithNames.append(formalArgumentName);
			}
		}

		if (t_function.IsConstructor())
		{
			// Display constructors differently.
			log() <<
				getTypeName(t_function.GetObjectType(), true) <<
				"(" << argumentsTypesWithNames << ")";
		}
		else
		{
			log() <<
				(t_function.IsStaticMember() ? "static " : "") <<
				getTypeName(t_function.GetReturnType(), true) << " " <<
				t_function.GetName() << "(" << argumentsTypesWithNames << ")" <<
				(t_function.IsConst() ? " const" : "") <<
				(t_function.IsVolatile() ? " volatile" : "");
		}
	}

	std::string argumentsTypes;
	for (std::size_t i = 0; i < t_function.GetFormalArgumentsCount(); ++i)
	{
		if (!argumentsTypes.empty())
		{
			argumentsTypes.append(", ");
		}

		argumentsTypes.append(getTypeName(t_function.GetFormalArgument(i).GetType()));
	}
	if (argumentsTypes.empty())
	{
		argumentsTypes = ("<None>");
	}

	LogIndent const dataScope;
	log() << "Name: '" << t_function.GetName() << "'";
	log() << "Return type: " << getTypeName(t_function.GetReturnType());
	log() << "Argument types: " << argumentsTypes;
	log() << "Object type: " << getTypeName(t_function.GetObjectType());
	log() << "Object cv-type: " << getTypeName(t_function.GetObjectCvType());
	log() << "Is global? " << yesOrNo(t_function.IsGlobal());
	log() << "Is member? " << yesOrNo(t_function.IsMember());
	log() << "Is static member? " << yesOrNo(t_function.IsStaticMember());
	log() << "Is non-static member? " << yesOrNo(t_function.IsNonStaticMember());
	log() << "Is const? " << yesOrNo(t_function.IsConst());
	log() << "Is volatile? " << yesOrNo(t_function.IsVolatile());
	log() << "Is invokable? " << yesOrNo(t_function.IsInvokable());
	log() << "Is constructor? " << yesOrNo(t_function.IsConstructor());
	log() << "Is converting constructor? " << yesOrNo(t_function.IsConvertingConstructor());
	log() << "Is conversion operator? " << yesOrNo(t_function.IsConversionOperator());
	dumpData(t_function);
}
}
