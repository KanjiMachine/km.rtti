//!
//! @file   utils/test_types.cc
//! @author KanjiMachine
//! @brief  Types used in RTTI serialization unit tests.
//!

#include "test_types.h"

// km.rtti
#include <km/rtti/extension_framework.h>
#include <km/rtti/system.h>

// km.rtti.serialization
#include <km/rtti/serialization/data.h>

// km.serialization
#include <km/serialization/archive.h>

namespace km::rtti::serialization::unit_tests
{

void serializable_struct::serialize(archive& t_archive)
{
	t_archive(value, "value");
}

KM_RTTI_EXTEND_CPP_TYPE(serializable_struct, t_type)
{
	t_type.add_data<id>("6e5f7f0b-31cf-4551-b75b-e2483e56ced2"_uuid);
	t_type.add_data<proxy>();
}

void struct_without_id::serialize(archive& t_archive)
{
	t_archive(value, "value");
}

KM_RTTI_EXTEND_CPP_TYPE(struct_without_id, t_type)
{
	t_type.add_data<proxy>();
}

void struct_with_invalid_id::serialize(archive& t_archive)
{
	t_archive(value, "value");
}

KM_RTTI_EXTEND_CPP_TYPE(struct_with_invalid_id, t_type)
{
	t_type.add_data<id>(uuid::nil());
	t_type.add_data<proxy>();
}

KM_RTTI_EXTEND_CPP_TYPE(struct_without_proxy, t_type)
{
	t_type.add_data<id>("fceeca50-7f81-4bdd-b718-1f8fd410366a"_uuid);
}

non_default_constructible_class::non_default_constructible_class(int t_my_int, float t_my_float, char t_my_char) noexcept :
	m_my_int{ t_my_int },
	m_my_float{ t_my_float },
	m_my_char{ t_my_char }
{
}

void non_default_constructible_class::serialize(archive& t_archive)
{
	t_archive(m_my_int, "my_int");
	t_archive(m_my_float, "my_float");
	t_archive(m_my_char, "my_char");
}

int non_default_constructible_class::get_my_int() const noexcept
{
	return m_my_int;
}

void non_default_constructible_class::set_my_int(int t_value) noexcept
{
	m_my_int = t_value;
}

float non_default_constructible_class::get_my_float() const noexcept
{
	return m_my_float;
}

void non_default_constructible_class::set_my_float(float t_value) noexcept
{
	m_my_float = t_value;
}

char non_default_constructible_class::get_my_char() const noexcept
{
	return m_my_char;
}

void non_default_constructible_class::set_my_char(char t_value) noexcept
{
	m_my_char = t_value;
}

KM_RTTI_EXTEND_CPP_TYPE(non_default_constructible_class, t_type)
{
	t_type.add_data<id>("a0ad3672-f2cf-4e33-87ff-d9b635daec74"_uuid);
	t_type.add_data<proxy>();
	if (auto constructor = t_type.add_constructor<int, float, char>("constructor.int.float.char"_sv))
	{
		constructor.get_next_formal_argument("t_my_int"_sv);
		constructor.get_next_formal_argument("t_my_float"_sv);
		constructor.get_next_formal_argument("t_my_char"_sv);
	}
	t_type.add_function<&non_default_constructible_class::get_my_int>("get_my_int"_sv);
	if (auto function = t_type.add_function<&non_default_constructible_class::set_my_int>("set_my_int"_sv))
	{
		function.get_next_formal_argument("t_value"_sv);
	}
	t_type.add_function<&non_default_constructible_class::get_my_float>("get_my_float"_sv);
	if (auto function = t_type.add_function<&non_default_constructible_class::set_my_float>("set_my_float"_sv))
	{
		function.get_next_formal_argument("t_value"_sv);
	}
	t_type.add_function<&non_default_constructible_class::get_my_char>("get_my_char"_sv);
	if (auto function = t_type.add_function<&non_default_constructible_class::set_my_char>("set_my_char"_sv))
	{
		function.get_next_formal_argument("t_value"_sv);
	}
}

serializable_derived_class::serializable_derived_class(int t_my_int) noexcept :
	m_my_int{ t_my_int }
{
}

int serializable_derived_class::get_my_int() const noexcept
{
	return m_my_int;
}

void serializable_derived_class::serialize(archive& t_archive)
{
	t_archive(m_my_int, "my_int");
}

KM_RTTI_EXTEND_CPP_TYPE(serializable_derived_class, t_type)
{
	t_type.add_data<id>("378e2c2f-032c-4b5a-b8b6-111194dbf321"_uuid);
	t_type.add_data<proxy>();
	t_type.set_base_classes<non_serializable_base_class>();
}

KM_RTTI_EXTEND_CPP_TYPE(serializable_enum, t_type)
{
	t_type.add_data<id>("537ae389-0b62-409a-bd46-ce3811b0a79e"_uuid);
	t_type.add_data<proxy>();
	t_type.add_data<use_enum_rtti_data>();
	t_type.add_enumerators({{
		{ serializable_enum::first_value, "first_value" },
		{ serializable_enum::second_value, "second_value" },
		{ serializable_enum::third_value, "third_value" }
	}});
}

int serializable_variable;

KM_RTTI_EXTEND_CPP_VARIABLE(serializable_variable, t_variable)
{
	t_variable.add_data<id>("2aa1de21-e054-487c-bdfd-b067113647a3"_uuid);
}

int variable_without_id;

int variable_with_invalid_id;

KM_RTTI_EXTEND_CPP_VARIABLE(variable_with_invalid_id, t_variable)
{
	t_variable.add_data<id>(uuid::nil());
}

bool serializable_function(int t_value)
{
	return false;
}

KM_RTTI_EXTEND_CPP_FUNCTION(serializable_function, t_function)
{
	t_function.add_data<id>("9a75fd1c-3cd7-446a-b741-2a9b3f518e08"_uuid);
}

bool function_without_id(int t_value)
{
	return false;
}

bool function_with_invalid_id(int t_value)
{
	return false;
}

KM_RTTI_EXTEND_CPP_FUNCTION(function_with_invalid_id, t_function)
{
	t_function.add_data<id>(uuid::nil());
}

}
