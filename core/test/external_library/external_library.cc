//!
//! \file   external_library.cc
//! \author KanjiMachine
//! \brief  km.rtti unit tests external helper library public API.
//!

#include "external_library.h"

// C++
#include <cmath>

// km.rtti
#include <km/rtti/default_data.h>
#include <km/rtti/extension_framework.h>
#include <km/rtti/system.h>

namespace km::rtti::test::external_library
{

int counter;

KM_RTTI_EXTEND_CPP_VARIABLE(counter, t_variable)
{
	t_variable.add_data<default_data::label>("Helper module counter");
	t_variable.add_data<default_data::description>("Public variable exposed by the unit test helper module.");
}

float to_float(int t_value)
{
	return static_cast<float>(t_value);
}

KM_RTTI_EXTEND_CPP_FUNCTION(to_float, t_function)
{
	t_function.add_data<default_data::label>("To Float");
	t_function.add_data<default_data::description>("Convert a floating-point value to an integer.");
	if (auto argument = t_function.get_next_formal_argument("t_value"_sv))
	{
		argument.add_data<default_data::label>("Value");
		argument.add_data<default_data::description>("The floating-point value to convert.");
	}
}

static int private_function(float t_value) noexcept
{
	return static_cast<int>(std::ceil(t_value * 2.f / 3.f));
}

KM_RTTI_EXTEND_CPP_FUNCTION(private_function, t_function)
{
	t_function.add_data<default_data::label>("Private function");
	t_function.add_data<default_data::description>("This function is defined inside the helper module and it's not publicly available except through RTTI.");
	if (auto argument = t_function.get_next_formal_argument("t_value"_sv))
	{
		argument.add_data<default_data::label>("Value");
	}
}

type get_int_type()
{
	return query_type<int>();
}

variable get_counter_variable()
{
	return query_variable<std::addressof(counter)>();
}

function get_to_float_function()
{
	return query_function<std::addressof(to_float)>();
}

function get_private_function()
{
	return query_function<std::addressof(private_function)>();
}

}
