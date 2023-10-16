//!
//! @file   unit_tests/variable.cc
//! @author KanjiMachine
//! @brief  Unit tests for km::rtti::variable.
//!

// C++
#include <memory>
#include <type_traits>

// km.test
#include <km/test/framework.h>

// km.rtti
#include <km/rtti/default_data.h>
#include <km/rtti/extension_framework.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>
#include <km/rtti/variable.h>

#include "utils.h"

namespace km::rtti::test
{

// Test the is_valid() and invalid() methods of variable.
KM_TEST("km/rtti/variable/invalid")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	variable const invalid_variable_1;
	variable const invalid_variable_2 = variable::invalid();
	KM_TEST_REQUIRED(!invalid_variable_1.is_valid());
	KM_TEST_REQUIRED(!invalid_variable_2.is_valid());
	KM_TEST_REQUIRED(invalid_variable_1 == invalid_variable_2);
}

//! @brief Global non-const variable for unit tests.
int global_variable = 1;

//! @brief Global const variable for unit tests.
int const global_const_variable = 2;

KM_RTTI_EXTEND_CPP_VARIABLE(global_variable, t_extender)
{
	t_extender.add_data<default_data::label>("Global variable");
	t_extender.add_data<default_data::description>("Global variable for RTTI unit tests.");
}

KM_RTTI_EXTEND_CPP_VARIABLE(global_const_variable, t_extender)
{
	t_extender.add_data<default_data::label>("Global const variable");
	t_extender.add_data<default_data::description>("Global const variable for RTTI unit tests.");
}

// Test that reflected global variables can be accessed correctly.
KM_TEST("km/rtti/variable/global")
{
	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// Non-const global variable.
	variable const variable_global_variable = query_variable<std::addressof(global_variable)>();
	KM_TEST_REQUIRED(variable_global_variable.is_valid());
	// The name of global variables is implementation-defined.
	KM_TEST_REQUIRED(variable_global_variable.get_type() == query_cvr_type<decltype(global_variable)>());
	KM_TEST_REQUIRED(!variable_global_variable.get_object_type().is_valid());
	KM_TEST_REQUIRED(variable_global_variable.is_global());
	KM_TEST_REQUIRED(!variable_global_variable.is_member());
	KM_TEST_REQUIRED(!variable_global_variable.is_static_member());

	// Const global variable.
	variable const variable_global_const_variable = query_variable<std::addressof(global_const_variable)>();
	KM_TEST_REQUIRED(variable_global_const_variable.is_valid());
	KM_TEST_REQUIRED(variable_global_const_variable.get_type() == query_cvr_type<decltype(global_const_variable)>());
	KM_TEST_REQUIRED(!variable_global_const_variable.get_object_type().is_valid());
	KM_TEST_REQUIRED(variable_global_const_variable.is_global());
	KM_TEST_REQUIRED(!variable_global_const_variable.is_member());
	KM_TEST_REQUIRED(!variable_global_const_variable.is_static_member());

	// All the variables must be different.
	KM_TEST_REQUIRED(variable_global_const_variable != variable_global_variable);
}

//! @brief Struct type with member variables for RTTI unit tests.
struct member_variables
{
	int non_static_member = 17;
	float const non_static_const_member = 3.14;
	inline static bool static_member = true;
	inline static char const static_const_member = 'x';
};

KM_RTTI_EXTEND_CPP_TYPE(member_variables, t_extender)
{
	using namespace std::string_view_literals;

	t_extender.add_data<default_data::label>("Member variables");
	t_extender.add_data<default_data::description>("Struct type with member variables for RTTI unit tests.");

	if (auto variable_extender = t_extender.add_variable<&member_variables::non_static_member>("non_static_member"sv))
	{
		variable_extender.add_data<default_data::label>("Non-static non-const member");
	}

	if (auto variable_extender = t_extender.add_variable<&member_variables::non_static_const_member>("non_static_const_member"sv))
	{
		variable_extender.add_data<default_data::label>("Non-static const member");
	}

	if (auto variable_extender = t_extender.add_static_variable<&member_variables::static_member>("static_member"sv))
	{
		variable_extender.add_data<default_data::label>("Static non-const member");
	}

	if (auto variable_extender = t_extender.add_static_variable<&member_variables::static_const_member>("static_const_member"sv))
	{
		variable_extender.add_data<default_data::label>("Static const member");
	}
}

// Test that member variables are reflected correctly.
KM_TEST("km/rtti/variable/member")
{
	using namespace std::string_view_literals;

	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	type const type_member_variables = query_type<member_variables>();
	KM_TEST_REQUIRED(type_member_variables.get_variables_count() == 4);

	// Non-static non-const member.
	variable const variable_non_static_member = type_member_variables.get_variable(0);
	KM_TEST_REQUIRED(variable_non_static_member.is_valid());
	KM_TEST_REQUIRED(variable_non_static_member.get_name() == "non_static_member"sv);
	KM_TEST_REQUIRED(variable_non_static_member.get_type() == query_cvr_type<decltype(member_variables::non_static_member)>());
	KM_TEST_REQUIRED(variable_non_static_member.get_object_type() == query_type<member_variables>());
	KM_TEST_REQUIRED(!variable_non_static_member.is_global());
	KM_TEST_REQUIRED(variable_non_static_member.is_member());
	KM_TEST_REQUIRED(!variable_non_static_member.is_static_member());

	// Non-static const member.
	variable const variable_non_static_const_member = type_member_variables.get_variable(1);
	KM_TEST_REQUIRED(variable_non_static_const_member.is_valid());
	KM_TEST_REQUIRED(variable_non_static_const_member.get_name() == "non_static_const_member"sv);
	KM_TEST_REQUIRED(variable_non_static_const_member.get_type() == query_cvr_type<decltype(member_variables::non_static_const_member)>());
	KM_TEST_REQUIRED(variable_non_static_const_member.get_object_type() == query_type<member_variables>());
	KM_TEST_REQUIRED(!variable_non_static_const_member.is_global());
	KM_TEST_REQUIRED(variable_non_static_const_member.is_member());
	KM_TEST_REQUIRED(!variable_non_static_const_member.is_static_member());

	// Static non-const member.
	variable const variable_static_member = type_member_variables.get_variable(2);
	KM_TEST_REQUIRED(variable_static_member.is_valid());
	KM_TEST_REQUIRED(variable_static_member.get_name() == "static_member"sv);
	KM_TEST_REQUIRED(variable_static_member.get_type() == query_type<decltype(member_variables::static_member)>());
	KM_TEST_REQUIRED(variable_static_member.get_object_type() == query_type<member_variables>());
	KM_TEST_REQUIRED(!variable_static_member.is_global());
	KM_TEST_REQUIRED(variable_static_member.is_member());
	KM_TEST_REQUIRED(variable_static_member.is_static_member());

	// Static const member.
	variable const variable_static_const_member = type_member_variables.get_variable(3);
	KM_TEST_REQUIRED(variable_static_const_member.is_valid());
	KM_TEST_REQUIRED(variable_static_const_member.get_name() == "static_const_member"sv);
	KM_TEST_REQUIRED(variable_static_const_member.get_type() == query_type<decltype(member_variables::static_const_member)>());
	KM_TEST_REQUIRED(variable_static_const_member.get_object_type() == query_type<member_variables>());
	KM_TEST_REQUIRED(!variable_static_const_member.is_global());
	KM_TEST_REQUIRED(variable_static_const_member.is_member());
	KM_TEST_REQUIRED(variable_static_const_member.is_static_member());

	// No other variables.
	KM_TEST_REQUIRED(!type_member_variables.get_variable(4).is_valid());

	// All the variables must be different.
	KM_TEST_REQUIRED(variable_non_static_const_member != variable_non_static_member);
	KM_TEST_REQUIRED(variable_static_member != variable_non_static_member);
	KM_TEST_REQUIRED(variable_static_member != variable_non_static_const_member);
	KM_TEST_REQUIRED(variable_static_const_member != variable_non_static_member);
	KM_TEST_REQUIRED(variable_static_const_member != variable_non_static_const_member);
	KM_TEST_REQUIRED(variable_static_const_member != variable_static_member);
}

// Test that reflected variables can be accessed correctly.
KM_TEST("km/rtti/variable/access")
{
	using namespace std::string_view_literals;

	scoped_assert_handler const use_assert_handler;
	system const rtti_system;

	// Global variables.
	{
		// Non-const global variable.
		variable const variable_global_variable = query_variable<std::addressof(global_variable)>();

		// access to a non-const global variable must yield a non-const reference to the variable.
		object const result = variable_global_variable.access();
		KM_TEST_REQUIRED(!result.is_empty());
		KM_TEST_REQUIRED(result.get_type() == query_type<decltype(global_variable)>());
		KM_TEST_REQUIRED(!result.is_const());
		KM_TEST_REQUIRED(result.is_reference());
		KM_TEST_REQUIRED(result.cast<decltype(global_variable)>() == std::addressof(global_variable));
	}

	{
		// Const global variable.
		variable const variable_global_const_variable = query_variable<std::addressof(global_const_variable)>();

		// access to a const global variable must yield a const reference to the variable.
		object const result = variable_global_const_variable.access();
		KM_TEST_REQUIRED(!result.is_empty());
		KM_TEST_REQUIRED(result.get_type() == query_type<decltype(global_const_variable)>());
		KM_TEST_REQUIRED(result.is_const());
		KM_TEST_REQUIRED(result.is_reference());
		KM_TEST_REQUIRED(result.cast<decltype(global_const_variable)>() == std::addressof(global_const_variable));
	}

	// Member variables.
	type const type_member_variables = query_type<member_variables>();
	member_variables value;

	object const value_object = object::make_reference(value);
	KM_TEST_REQUIRED(value_object.cast<member_variables>() == &value);

	object const value_const_object = object::make_const_reference(value);
	KM_TEST_REQUIRED(value_const_object.cast<member_variables const>() == &value);

	object member_object;

	{
		// Non-static non-const member.
		static_assert(!std::is_const_v<decltype(member_variables::non_static_member)>, "km::rtti::test::member_variables::non_static_member must be non-const.");
		variable const non_static_member = type_member_variables.find_variable("non_static_member"sv);

		// access the non-const member variable of a non-const object must yield a non-const reference to the member.
		member_object = non_static_member.access(value_object);
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::non_static_member)>());
		KM_TEST_REQUIRED(!member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::non_static_member)>() == std::addressof(value.non_static_member));

		// access the non-const member variable of a const object must yield a const reference to the member.
		member_object = non_static_member.access(value_const_object);
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::non_static_member)>());
		KM_TEST_REQUIRED(member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::non_static_member) const>() == std::addressof(value.non_static_member));
	}

	{
		// Non-static const member.
		static_assert(std::is_const_v<decltype(member_variables::non_static_const_member)>, "km::rtti::test::member_variables::non_static_const_member must be const.");
		variable const non_static_const_member = type_member_variables.find_variable("non_static_const_member"sv);

		// access the const member variable of a non-const object must yield a const reference to the member.
		member_object = non_static_const_member.access(value_object);
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::non_static_const_member)>());
		KM_TEST_REQUIRED(member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::non_static_const_member)>() == std::addressof(value.non_static_const_member));

		// access the const member variable of a const object must yield a const reference to the member.
		member_object = non_static_const_member.access(value_const_object);
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::non_static_const_member)>());
		KM_TEST_REQUIRED(member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::non_static_const_member)>() == std::addressof(value.non_static_const_member));
	}

	{
		// Static non-const member.
		static_assert(!std::is_const_v<decltype(member_variables::static_member)>, "km::rtti::test::member_variables::static_member must be non-const.");
		variable const variable_static_member = type_member_variables.find_variable("static_member"sv);

		// access the non-const static member variable must yield a non-const reference to the member, regardless of the object.
		member_object = variable_static_member.access();
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::static_member)>());
		KM_TEST_REQUIRED(!member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::static_member)>() == std::addressof(member_variables::static_member));

		member_object = variable_static_member.access(value_object);
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::static_member)>());
		KM_TEST_REQUIRED(!member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::static_member)>() == std::addressof(member_variables::static_member));

		member_object = variable_static_member.access(value_const_object);
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::static_member)>());
		KM_TEST_REQUIRED(!member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::static_member)>() == std::addressof(member_variables::static_member));
	}

	{
		// Static const member.
		static_assert(std::is_const_v<decltype(member_variables::static_const_member)>, "km::rtti::test::member_variables::static_const_member must be const.");
		variable const variable_static_const_member = type_member_variables.find_variable("static_const_member"sv);

		// access the const static member variable must yield a const reference to the member, regardless of the object.
		member_object = variable_static_const_member.access();
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::static_const_member)>());
		KM_TEST_REQUIRED(member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::static_const_member)>() == std::addressof(member_variables::static_const_member));

		member_object = variable_static_const_member.access(value_object);
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::static_const_member)>());
		KM_TEST_REQUIRED(member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::static_const_member)>() == std::addressof(member_variables::static_const_member));

		member_object = variable_static_const_member.access(value_const_object);
		KM_TEST_REQUIRED(!member_object.is_empty());
		KM_TEST_REQUIRED(member_object.get_type() == query_type<decltype(member_variables::static_const_member)>());
		KM_TEST_REQUIRED(member_object.is_const());
		KM_TEST_REQUIRED(member_object.is_reference());
		KM_TEST_REQUIRED(member_object.cast<decltype(member_variables::static_const_member)>() == std::addressof(member_variables::static_const_member));
	}
}

}
