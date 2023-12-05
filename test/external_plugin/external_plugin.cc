//!
//! @file   external_plugin.cc
//! @author KanjiMachine
//! @brief  km.rtti unit tests external helper plugin implementation.
//!

// km.rtti
#include <km/rtti/default_data.h>
#include <km/rtti/extension_framework.h>
#include <km/rtti/system.h>

namespace km::rtti::test::external_plugin
{

class private_class
{
public:
	private_class() noexcept :
		m_value{ 5 }
	{
	}

	private_class(int t_value) noexcept :
		m_value{ t_value }
	{
	}

	int get_value() const noexcept
	{
		return m_value;
	}

	void set_value(int t_value) noexcept
	{
		m_value = t_value;
	}

private:
	int m_value;
};

KM_RTTI_EXTEND_CPP_TYPE(private_class, t_type)
{
	t_type.add_data<default_data::label>("Plugin private class");
	t_type.add_data<default_data::description>("Private class not directly accessible outside the plugin except via RTTI.");
	if (auto constructor = t_type.add_constructor<int>("constructor.int"_sv))
	{
		constructor.get_next_formal_argument("t_value"_sv);
	}
	t_type.add_function<&private_class::get_value>("get_value"_sv);
	if (auto function = t_type.add_function<&private_class::set_value>("set_value"_sv))
	{
		function.get_next_formal_argument("t_value"_sv);
	}
}

int private_variable;

KM_RTTI_EXTEND_CPP_VARIABLE(private_variable, t_variable)
{
	t_variable.add_data<default_data::label>("Plugin private variable");
	t_variable.add_data<default_data::description>("Private global variable not directly accessible outside the plugin except via RTTI.");
}

constexpr bool is_even(int t_number) noexcept
{
	return (t_number & 1) == 0;
}

KM_RTTI_EXTEND_CPP_FUNCTION(is_even, t_function)
{
	t_function.add_data<default_data::label>("Plugin private function");
	t_function.add_data<default_data::description>("Private global function not directly accessible outside the plugin except via RTTI.");
	t_function.get_next_formal_argument("t_value"_sv);
}

}
