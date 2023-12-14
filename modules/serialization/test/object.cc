//!
//! @file   object.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of RTTI objects.
//!

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>

// km.rtti.serialization
#include <km/rtti/serialization/context.h>
#include <km/rtti/serialization/data.h>
#include <km/rtti/serialization/object.h>

// km.serialization
#include <km/serialization/archives/text_input_archive.h>
#include <km/serialization/archives/text_output_archive.h>
#include <km/serialization/context.h>
#include <km/serialization/streams/buffer_stream.h>
#include <km/serialization/types/enum.h>

// km.test
#include <km/test/framework.h>

#include "utils/assert_handler.h"
#include "utils/test_types.h"

namespace km::rtti::serialization::unit_tests
{

// Test that it's possible to serialized back and forth a RTTI object that satisfies the requirements to be serializable.
KM_TEST("km/rtti/serialization/object/serializable")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Non-const object.
	object serializable_struct_object = object::make(copy_initialization, serializable_struct{ 15 });
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_struct_object);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		object input_object;
		archive(input_object);
		KM_TEST_REQUIRED(input_object.get_cvr_type() == query_cvr_type<serializable_struct>());
		KM_TEST_REQUIRED(static_cast<serializable_struct*>(input_object.get_raw_pointer())->value == 15);
	}

	// Const object.
	serializable_struct_object = object::make(copy_initialization, serializable_struct{ 1000 });
	serializable_struct_object.set_const();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_struct_object);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		object input_object;
		archive(input_object);
		KM_TEST_REQUIRED(input_object.get_cvr_type() == query_cvr_type<serializable_struct const>());
		KM_TEST_REQUIRED(static_cast<serializable_struct const*>(input_object.get_raw_const_pointer())->value == 1000);
	}

	// Empty object.
	object const empty_object;
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(empty_object);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		object input_object = object::make(copy_initialization, (unsigned int)3);
		archive(input_object);
		KM_TEST_REQUIRED(input_object.is_empty());
	}
}

// Test that it's possible to serialize back and forth a RTTI object with non-default-constructible type if there's a custom initialization context that picks a valid constructor.
KM_TEST("km/rtti/serialization/object/custom_initialization")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	object my_custom_object = object::make(copy_initialization, non_default_constructible_class{ 1, 2.f, '3' });
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		// The context is not required for output serialization.
		archive(my_custom_object);
	}

	// Restore without context.
	text_buffer.seek(0, seek_mode::start);
	try
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		object input_object;
		archive(input_object);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}

	// Restore with right context.
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		object input_object;

		object const arguments[] = {
			object::make(copy_initialization, int(7)),
			object::make(copy_initialization, float(8.f)),
			object::make(copy_initialization, char('9'))
		};
		custom_initialization_context const context_object{ arguments };
		context const context_holder{ archive, context_object };

		archive(input_object);
		KM_TEST_REQUIRED(input_object.get_cvr_type() == query_cvr_type<non_default_constructible_class>());
		KM_TEST_REQUIRED(static_cast<non_default_constructible_class*>(input_object.get_raw_pointer())->get_my_int() == 1);
		KM_TEST_REQUIRED(static_cast<non_default_constructible_class*>(input_object.get_raw_pointer())->get_my_float() == 2.f);
		KM_TEST_REQUIRED(static_cast<non_default_constructible_class*>(input_object.get_raw_pointer())->get_my_char() == '3');
	}
}

}
