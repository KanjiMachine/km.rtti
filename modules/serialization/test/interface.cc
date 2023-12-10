//!
//! @file   interface.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of RTTI interfaces.
//!

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/interface.h>
#include <km/rtti/object.h>
#include <km/rtti/system.h>

// km.rtti.serialization
#include <km/rtti/serialization/context.h>
#include <km/rtti/serialization/data.h>
#include <km/rtti/serialization/interface.h>

// km.serialization
#include <km/serialization/archives/text_input_archive.h>
#include <km/serialization/archives/text_output_archive.h>
#include <km/serialization/streams/buffer_stream.h>

// km.test
#include <km/test/framework.h>

#include "utils/assert_handler.h"
#include "utils/test_types.h"

namespace km::rtti::serialization::unit_tests
{

// Test that it's possible to serialized back and forth a RTTI interface that satisfies the requirements to be serializable.
KM_TEST("km/rtti/serialization/interface/round_trip")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Interface holding a serializable value.
	interface<non_serializable_base_class> const non_serializable_base_class_interface = object::make<serializable_derived_class>(default_initialization);
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(non_serializable_base_class_interface);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		interface<non_serializable_base_class> input_interface;
		archive(input_interface);
		KM_TEST_REQUIRED(input_interface.get_cvr_type() == query_cvr_type<serializable_derived_class>());
		KM_TEST_REQUIRED(input_interface->get_my_int() == 4);
	}

	// Empty interface.
	interface<non_serializable_base_class> const empty_interface;
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(empty_interface);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		interface<non_serializable_base_class> input_interface = non_serializable_base_class_interface.get_object().reference();
		archive(input_interface);
		KM_TEST_REQUIRED(input_interface.is_empty());
	}
}

}
