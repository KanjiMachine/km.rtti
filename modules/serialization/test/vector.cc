//!
//! @file   vector.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of RTTI vectors.
//!

// km.common
#include <km/constexpr_utils.h>
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>
#include <km/rtti/vector.h>

// km.rtti.serialization
#include <km/rtti/serialization/context.h>
#include <km/rtti/serialization/data.h>
#include <km/rtti/serialization/vector.h>

// km.serialization
#include <km/serialization/archives/text_input_archive.h>
#include <km/serialization/archives/text_output_archive.h>
#include <km/serialization/context.h>
#include <km/serialization/streams/buffer_stream.h>

// km.test
#include <km/test/framework.h>

#include "utils/assert_handler.h"
#include "utils/test_types.h"

namespace km::rtti::serialization::unit_tests
{

// Test that it's possible to serialized back and forth a RTTI vector that satisfies the requirements to be serializable.
KM_TEST("km/rtti/serialization/vector/serializable")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Vector with serializable element type.
	serializable_struct constexpr ref_values[] = { { 3 }, { 5 }, { 22 }, { -1 }, { 70 } };
	std::size_t constexpr ref_values_count = array_size(ref_values);
	vector serializable_struct_vector;
	KM_TEST_REQUIRED(serializable_struct_vector.set_element_type<serializable_struct>());
	for (std::size_t i = 0; i < ref_values_count; ++i)
	{
		KM_TEST_REQUIRED(serializable_struct_vector.push_back(copy_initialization, &ref_values[i]));
	}
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_struct_vector);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		vector input_vector;
		archive(input_vector);
		KM_TEST_REQUIRED(input_vector.get_element_cvr_type() == query_cvr_type<serializable_struct>());
		KM_TEST_REQUIRED(input_vector.get_size() == ref_values_count);
		for (std::size_t i = 0; i < ref_values_count; ++i)
		{
			object const o = input_vector[i];
			KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<serializable_struct&>());
			KM_TEST_REQUIRED(static_cast<serializable_struct*>(o.get_raw_pointer())->value == ref_values[i].value);
		}
	}

	// Vector with serializable const-qualified element type.
	serializable_struct_vector.set_const();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_struct_vector);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		vector input_vector;
		archive(input_vector);
		KM_TEST_REQUIRED(input_vector.get_element_cvr_type() == query_cvr_type<serializable_struct const>());
		KM_TEST_REQUIRED(input_vector.get_size() == ref_values_count);
		for (std::size_t i = 0; i < ref_values_count; ++i)
		{
			object const o = input_vector[i];
			KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<serializable_struct const&>());
			KM_TEST_REQUIRED(static_cast<serializable_struct const*>(o.get_raw_const_pointer())->value == ref_values[i].value);
		}
	}

	// Invalid vector.
	vector const invalid_vector;
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(invalid_vector);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		vector input_vector = serializable_struct_vector.copy();
		KM_TEST_REQUIRED(input_vector.is_valid());
		archive(input_vector);
		KM_TEST_REQUIRED(!input_vector.is_valid());
	}
}

// Test that it's possible to serialize back and forth a RTTI vector with non-default-constructible element type if there's a custom initialization context that picks a valid constructor.
KM_TEST("km/rtti/serialization/vector/custom_initialization")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	non_default_constructible_class const ref_values[] = {
		non_default_constructible_class{ 1, 2.f, '3' },
		non_default_constructible_class{ 4, 5.f, '6' }
	};
	std::size_t constexpr ref_values_count = array_size(ref_values);
	vector non_default_constructible_class_vector;
	KM_TEST_REQUIRED(non_default_constructible_class_vector.set_element_type<non_default_constructible_class>());
	for (std::size_t i = 0; i < ref_values_count; ++i)
	{
		KM_TEST_REQUIRED(non_default_constructible_class_vector.push_back(copy_initialization, &ref_values[i]));
	}
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		// The context is not required for output serialization.
		archive(non_default_constructible_class_vector);
	}

	// Restore without context.
	text_buffer.seek(0, seek_mode::start);
	try
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		vector input_vector;
		archive(input_vector);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}

	// Restore with right context.
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		vector input_vector;

		object const arguments[] = {
			object::make(copy_initialization, int(7)),
			object::make(copy_initialization, float(8.f)),
			object::make(copy_initialization, char('9'))
		};
		custom_initialization_context const context_object{ arguments };
		context const context_holder{ archive, context_object };

		archive(input_vector);
		KM_TEST_REQUIRED(input_vector.get_element_cvr_type() == query_cvr_type<non_default_constructible_class>());
		KM_TEST_REQUIRED(input_vector.get_size() == ref_values_count);
		for (std::size_t i = 0; i < ref_values_count; ++i)
		{
			object const o = input_vector[i];
			KM_TEST_REQUIRED(o.get_cvr_type() == query_cvr_type<non_default_constructible_class&>());
			non_default_constructible_class& v = *static_cast<non_default_constructible_class*>(o.get_raw_pointer());
			non_default_constructible_class const& r = ref_values[i];
			KM_TEST_REQUIRED(v.get_my_int() == r.get_my_int());
			KM_TEST_REQUIRED(v.get_my_float() == r.get_my_float());
			KM_TEST_REQUIRED(v.get_my_char() == r.get_my_char());
		}
	}
}

}
