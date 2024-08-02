//!
//! \file   utils/common.cc
//! \author KanjiMachine
//! \brief  Generic utility functions for unit tests.
//!

#include "utils/common.h"

// C++
#include <cstring>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <type_traits>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/default_data.h>
#include <km/rtti/formal_argument.h>
#include <km/rtti/function.h>
#include <km/rtti/object.h>
#include <km/rtti/registry.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>
#include <km/rtti/info/type_info.h>
#include <km/rtti/variable.h>

namespace km::rtti::test
{

namespace
{

//! \brief Custom exception class thrown by the assert handler.
class assert_handler_exception : public std::runtime_error
{
public:
	assert_handler_exception() :
		std::runtime_error{ "KM_RTTI_ASSERT" }
	{
	}
};

void _assert_handler(assert_info const& t_info)
{
	// Print the assert's details.
	log() << "An assert has been triggered inside km.rtti! Here are the details:";
	log() << "  File:      " << t_info.file_name;
	log() << "  Line:      " << t_info.line_number;
	log() << "  Condition: " << t_info.condition;
	if (!t_info.message.empty())
	{
		log() << "  Message:   " << t_info.message;
	}

	// km.rtti is transparent for exceptions, which means it doesn't use them, but the code is exception-safe (so they can pass through the library).
	// An uncaught exception in a test will cause the test to fail.
	throw assert_handler_exception{};
}

//! Extract the type's name.
//! \param t_type The type from which to extract the name.
//! \param t_inline If true then surrounding quotes are omitted.
//! \return The type's name.
std::string get_type_name(type t_type, bool t_inline = false)
{
	if (!t_type.is_valid())
	{
		return "<invalid>";
	}

	std::string name;
	if (!t_inline)
	{
		name.append("'");
	}
	const_string_view const name_view = t_type.get_name();
	name.append(name_view.get_data(), name_view.get_length());
	if (!t_inline)
	{
		name.append("'");
	}
	return name;
}

//! Extract the type's name, including its cvr (const/volatile/reference) qualifiers.
//! \param t_type The type from which to extract the name.
//! \param t_inline If true then surrounding quotes are omitted.
//! \return The cvr-qualified type's name.
std::string get_type_name(cvr_type t_type, bool t_inline = false)
{
	if (!t_type.is_valid())
	{
		return "<invalid>";
	}

	std::string name;
	if (!t_inline)
	{
		name.append("'");
	}
	const_string_view const name_view = t_type.get_unqualified_type().get_name();
	name.append(name_view.get_data(), name_view.get_length());
	if (t_type.is_const())
	{
		name.append(" const");
	}
	if (t_type.is_volatile())
	{
		name.append(" volatile");
	}
	if (t_type.is_rvalue_reference())
	{
		name.append("&&");
	}
	else if (t_type.is_reference())
	{
		name.append("&");
	}
	if (!t_inline)
	{
		name.append("'");
	}
	return name;
}

//! \brief Display a boolean value as YES/NO.
//! \param t_value The boolean value to display.
//! \return Either the string "YES" or "NO", depending on t_value.
char const* yes_or_no(bool t_value)
{
	return t_value ? "YES" : "NO";
}

//! \return A string with the list of enumerators for t_type.
std::string get_enumerators(type t_type)
{
	std::size_t const count = t_type.get_enumerators_count();
	if (count == 0)
	{
		return "<empty>";
	}

	std::string list;
	for (std::size_t i = 0; i < count; ++i)
	{
		if (!list.empty())
		{
			list.append(", ");
		}
		const_string_view const enumerator_name_view = t_type.get_enumerator_name(i);
		list.append(enumerator_name_view.get_data(), enumerator_name_view.get_length());
	}
	return list;
}

//! \return A string with the list of base types for t_type.
std::string get_base_classes(type t_type)
{
	std::size_t const count = t_type.get_base_classes_count();
	if (count == 0)
	{
		return "<none>";
	}

	std::string list;
	for (size_t i = 0; i < count; ++i)
	{
		if (!list.empty())
		{
			list.append(", ");
		}
		list.append(get_type_name(t_type.get_base_class(i)));
	}
	return list;
}

//! \brief Extract the list of argument types as a single string.
//! \param t_type The type from which to extract the argument types as string.
//! \param t_inline If true then surrounding quotes are omitted and an empty string is returned if the argument types list is empty.
//! \return A string with the list of argument types for t_type.
std::string get_arguments_types(type t_type, bool t_inline = false)
{
	span<cvr_type const> const argumentTypes = t_type.get_arguments_types();
	if (argumentTypes.is_empty())
	{
		return t_inline ? "" : "<none>";
	}

	std::string list;
	for (cvr_type argumentType : argumentTypes)
	{
		if (!list.empty())
		{
			list.append(", ");
		}
		list.append(get_type_name(argumentType, t_inline));
	}
	return list;
}

}

scoped_assert_handler::scoped_assert_handler() :
	m_previous_handler{ install_assert_handler(&_assert_handler) }
{
}

scoped_assert_handler::~scoped_assert_handler()
{
	install_assert_handler(std::move(m_previous_handler));
}

bool is_assert_exception()
{
	std::exception_ptr const current_exception = std::current_exception();
	try
	{
		if (current_exception)
		{
			std::rethrow_exception(current_exception);
		}
	}
	catch (assert_handler_exception const& e_error)
	{
		return true;
	}

	// This is not the exception thrown by the assert handler.
	return false;
}

void dump_registry(registry const& t_registry)
{
	// Types.
	span<type const> const types = t_registry.get_types();
	log() << "Types: " << types.get_size();
	{
		log_indent const types_scope;
		for (type const type : types)
		{
			dump_type(type);
		}
	}

	// Variables.
	span<variable const> const variables = t_registry.get_variables();
	log() << "Variables: " << variables.get_size();
	{
		log_indent const variables_scope;
		for (variable const variable : variables)
		{
			dump_variable(variable);
		}
	}

	// Functions.
	span<function const> const functions = t_registry.get_functions();
	log() << "Functions: " << functions.get_size();
	{
		log_indent const functions_scope;
		for (function const function : functions)
		{
			dump_function(function);
		}
	}
}

void dump_type(type t_type)
{
	log() << get_type_name(t_type, true);

	log_indent const type_scope;

	log() << "Name: '" << t_type.get_name() << "'";
	log() << "Is void? " << yes_or_no(t_type.is_void());
	log() << "Is arithmetic? " << yes_or_no(t_type.is_arithmetic());
	log() << "Is pointer? " << yes_or_no(t_type.is_pointer());
	log() << "Is object pointer? " << yes_or_no(t_type.is_object_pointer());
	log() << "Is function pointer? " << yes_or_no(t_type.is_function_pointer());
	log() << "Is enum? " << yes_or_no(t_type.is_enum());
	log() << "Is class? " << yes_or_no(t_type.is_class());
	log() << "Is union? " << yes_or_no(t_type.is_union());
	log() << "Is function? " << yes_or_no(t_type.is_function());
	log() << "Is array? " << yes_or_no(t_type.is_array());
	log() << "Is bounded array? " << yes_or_no(t_type.is_bounded_array());
	log() << "Is unbounded array? " << yes_or_no(t_type.is_unbounded_array());
	log() << "Is member pointer? " << yes_or_no(t_type.is_member_pointer());
	log() << "Is member object pointer? " << yes_or_no(t_type.is_member_object_pointer());
	log() << "Is member function pointer? " << yes_or_no(t_type.is_member_function_pointer());
	log() << "Is object? " << yes_or_no(t_type.is_object());
	log() << "Is aligned? " << yes_or_no(t_type.is_aligned());
	log() << "Is default constructible? " << yes_or_no(t_type.is_default_constructible());
	log() << "Is copy constructible? " << yes_or_no(t_type.is_copy_constructible());
	log() << "Is move constructible? " << yes_or_no(t_type.is_move_constructible());
	log() << "Is destructible? " << yes_or_no(t_type.is_destructible());
	log() << "Is copy assignable? " << yes_or_no(t_type.is_copy_assignable());
	log() << "Is move assignable? " << yes_or_no(t_type.is_move_assignable());
	log() << "Size: " << t_type.get_size();
	log() << "Alignment: " << t_type.get_alignment();

	if (t_type.is_pointer())
	{
		log() << "Pointee type: " << get_type_name(t_type.get_pointee_type());
		log() << "Can be dereferenced? " << yes_or_no(t_type.can_be_dereferenced());
	}
	if (t_type.is_enum())
	{
		log() << "Underlying type: " << get_type_name(t_type.get_underlying_type());
		log() << "Enumerators: " << get_enumerators(t_type);
	}
	if (t_type.is_class())
	{
		log() << "Base classes: " << get_base_classes(t_type);

		std::size_t const variables_count = t_type.get_variables_count();
		if (variables_count == 0)
		{
			log("Member variables: <none>");
		}
		else
		{
			log() << "Member variables: " << variables_count;

			log_indent const variables_scope;
			for (std::size_t i = 0; i < variables_count; ++i)
			{
				dump_variable(t_type.get_variable(i));
			}
		}
	}
	if (t_type.is_function() || t_type.is_member_function_pointer())
	{
		log() << "Return type: " << get_type_name(t_type.get_return_type());
		log() << "Argument types: " << get_arguments_types(t_type);
	}
	if (t_type.is_array())
	{
		log() << "Element type: " << get_type_name(t_type.get_array_element_type());
		log() << "Can access elements? " << yes_or_no(t_type.can_access_elements());
		log() << "Extent: " << t_type.get_array_extent();
		log() << "Rank: " << t_type.get_array_rank();
	}

	size_t const functions_count = t_type.get_functions_count();
	if (functions_count == 0)
	{
		log("Member functions: <none>");
	}
	else
	{
		log() << "Member functions: " << functions_count;

		log_indent const functions_scope;
		for (std::size_t i = 0; i < functions_count; ++i)
		{
			dump_function(t_type.get_function(i));
		}
	}

	dump_data(t_type);
}

void dump_variable(variable t_variable)
{
	if (t_variable.is_global())
	{
		// Print global variables names differently.
		log() <<
			(t_variable.is_static_member() ? "static " : "") <<
			t_variable.get_name();
	}
	else
	{
		log() <<
			(t_variable.is_static_member() ? "static " : "") <<
			get_type_name(t_variable.get_type(), true) << " " <<
			t_variable.get_name();
	}

	log_indent const variable_scope;
	log() << "Name: '" << t_variable.get_name() << "'";
	log() << "Type: " << get_type_name(t_variable.get_type());
	log() << "Object type: " << get_type_name(t_variable.get_object_type());
	log() << "Is global? " << yes_or_no(t_variable.is_global());
	log() << "Is member? " << yes_or_no(t_variable.is_member());
	log() << "Is static member? " << yes_or_no(t_variable.is_static_member());
	log() << "Is non-static member? " << yes_or_no(t_variable.is_non_static_member());
	dump_data(t_variable);
}

void dump_function(function t_function)
{
	if (t_function.is_global())
	{
		// Print global functions names differently.
		log() <<
			(t_function.is_static_member() ? "static " : "") <<
			t_function.get_name() <<
			(t_function.is_noexcept() ? " noexcept" : "");
	}
	else
	{
		std::string arguments_types_with_names;
		for (std::size_t i = 0; i < t_function.get_formal_arguments_count(); ++i)
		{
			if (!arguments_types_with_names.empty())
			{
				arguments_types_with_names.append(", ");
			}

			formal_argument const argument = t_function.get_formal_argument(i);
			arguments_types_with_names.append(get_type_name(argument.get_type(), true));
			const_string_view const argument_name = argument.get_name();
			if (!argument_name.empty())
			{
				arguments_types_with_names.append(" ");
				arguments_types_with_names.append(argument_name.get_data(), argument_name.get_length());
			}
		}

		if (t_function.is_constructor())
		{
			// Display constructors differently.
			log() <<
				get_type_name(t_function.get_object_type(), true) <<
				"(" << arguments_types_with_names << ")" <<
				(t_function.is_noexcept() ? " noexcept" : "");
		}
		else
		{
			log() <<
				(t_function.is_static_member() ? "static " : "") <<
				get_type_name(t_function.get_return_type(), true) << " " <<
				t_function.get_name() << "(" << arguments_types_with_names << ")" <<
				(t_function.is_const() ? " const" : "") <<
				(t_function.is_volatile() ? " volatile" : "") <<
				(t_function.is_noexcept() ? " noexcept" : "");
		}
	}

	std::string arguments_types;
	for (std::size_t i = 0; i < t_function.get_formal_arguments_count(); ++i)
	{
		if (!arguments_types.empty())
		{
			arguments_types.append(", ");
		}

		arguments_types.append(get_type_name(t_function.get_formal_argument(i).get_type()));
	}
	if (arguments_types.empty())
	{
		arguments_types = "<none>";
	}

	log_indent const function_scope;
	log() << "Name: '" << t_function.get_name() << "'";
	log() << "Return type: " << get_type_name(t_function.get_return_type());
	log() << "Argument types: " << arguments_types;
	log() << "Object type: " << get_type_name(t_function.get_object_type());
	log() << "Object cv-type: " << get_type_name(t_function.get_object_cv_type());
	log() << "Is global? " << yes_or_no(t_function.is_global());
	log() << "Is member? " << yes_or_no(t_function.is_member());
	log() << "Is static member? " << yes_or_no(t_function.is_static_member());
	log() << "Is non-static member? " << yes_or_no(t_function.is_non_static_member());
	log() << "Is const? " << yes_or_no(t_function.is_const());
	log() << "Is volatile? " << yes_or_no(t_function.is_volatile());
	log() << "Is noexcept? " << yes_or_no(t_function.is_noexcept());
	log() << "Is invocable? " << yes_or_no(t_function.is_invocable());
	log() << "Is constructor? " << yes_or_no(t_function.is_constructor());
	log() << "Is converter? " << yes_or_no(t_function.is_converter());
	log() << "Is converting constructor? " << yes_or_no(t_function.is_converting_constructor());
	log() << "Is conversion operator? " << yes_or_no(t_function.is_conversion_operator());
	dump_data(t_function);
}

bool function_pointer_test(int)
{
	return false;
}

// RTTI for test types.

KM_RTTI_EXTEND_CPP_TYPE(enum_with_enumerators, t_type)
{
	t_type.add_data<default_data::label>("Enum with Enumerators");
	t_type.add_data<default_data::description>("Enum type with enumerators used in RTTI unit tests.");
	t_type.add_enumerators({{
		{ enum_with_enumerators::test_value_a, "test_value_a"_sv },
		{ enum_with_enumerators::test_value_b, "test_value_b"_sv },
		{ enum_with_enumerators::test_value_c, "test_value_c"_sv },
		{ enum_with_enumerators::another_value, "another_value"_sv }
	}});
}

KM_RTTI_EXTEND_CPP_TYPE(base_class_a, t_type) { _rtti_base_class_a(t_type); }
void _rtti_base_class_a(extensions::cpp_type_info_extender<base_class_a>& t_type)
{
	t_type.add_data<default_data::label>("Base struct A");
	t_type.add_data<default_data::description>("Base struct for RTTI unit tests.");

	t_type.add_variable<&base_class_a::m_a>("a"_sv);

	if (auto function = t_type.add_function<&base_class_a::a>("a"_sv))
	{
		function.get_next_formal_argument().set_default_value(std::in_place_type<char>, 'c');
	}
}

KM_RTTI_EXTEND_CPP_TYPE(base_class_b, t_type) { _rtti_base_class_b(t_type); }
void _rtti_base_class_b(extensions::cpp_type_info_extender<base_class_b>& t_type)
{
	t_type.add_data<default_data::label>("Base struct B");
	t_type.add_data<default_data::description>("Base struct for RTTI unit tests.");

	t_type.add_variable<&base_class_b::m_b>("b"_sv);

	if (auto function = t_type.add_function<&base_class_b::b>("b"_sv))
	{
		function.get_next_formal_argument();
		function.get_next_formal_argument().set_default_value(std::in_place_type<int>, 2);
	}
}

KM_RTTI_EXTEND_CPP_TYPE(derived_class, t_type) { _rtti_derived_class(t_type); }
void _rtti_derived_class(extensions::cpp_type_info_extender<derived_class>& t_type)
{
	t_type.add_data<default_data::label>("Test Derived Struct");
	t_type.add_data<default_data::description>("Derived struct for RTTI unit tests.");
	t_type.set_base_classes<base_class_a, base_class_b>();

	t_type.add_variable<&derived_class::m_b>("b"_sv);
	t_type.add_variable<&derived_class::m_c>("c"_sv);

	t_type.add_function<traits::get_overloaded_function<int>(&derived_class::b)>("b"_sv);
	t_type.add_function<traits::get_overloaded_function<bool const&>(&derived_class::b)>("b"_sv);
	t_type.add_function<&derived_class::c>("c"_sv);
	t_type.add_function<&derived_class::d>("d"_sv);
	t_type.add_function<&derived_class::e>("e"_sv);
	t_type.add_function<&derived_class::f>("f"_sv);
}

KM_RTTI_EXTEND_CPP_TYPE(constructors_converters, t_type)
{
	if (auto constructor = t_type.add_constructor<int, float>("constructor.int.float"_sv))
	{
		constructor.get_next_formal_argument("a"_sv);
		constructor.get_next_formal_argument("b"_sv);
	}

	if (auto constructor = t_type.add_constructor<int>("constructor.int"_sv))
	{
		constructor.get_next_formal_argument("a"_sv);
	}

	if (auto constructor = t_type.add_constructor<float>("constructor.float"_sv))
	{
		constructor.mark_as_converter();
		constructor.get_next_formal_argument("b"_sv);
	}

	if (auto constructor = t_type.add_static_function<&constructors_converters::static_constructor>("static_constructor"_sv))
	{
		constructor.get_next_formal_argument("b"_sv);
	}

	if (auto constructor = t_type.add_static_function<&constructors_converters::static_converting_constructor>("static_converting_constructor"_sv))
	{
		constructor.mark_as_converter();
		constructor.get_next_formal_argument("b"_sv);
	}

	t_type.add_function<&constructors_converters::get_a>("get_a"_sv);
	t_type.add_function<&constructors_converters::get_b>("get_b"_sv);

	if (auto function = t_type.add_function<&constructors_converters::operator bool>("operator bool"_sv))
	{
		function.mark_as_converter();
	}

	if (auto function = t_type.add_function<&constructors_converters::external_bool_converter>("external_bool_converter"_sv))
	{
		function.mark_as_converter();
	}
}

}
