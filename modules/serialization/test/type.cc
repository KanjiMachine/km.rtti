//!
//! @file   type.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of RTTI type identifiers.
//!

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/assert.h>
#include <km/rtti/data.h>
#include <km/rtti/info/type_info.h>
#include <km/rtti/system.h>
#include <km/rtti/type.h>

// km.rtti.serialization
#include <km/rtti/serialization/data.h>
#include <km/rtti/serialization/type.h>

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

// Test that an RTTI type with a valid serialization ID can be serialized back and forth.
KM_TEST("km/rtti/serialization/type/serializable")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Serializable type.
	type const serializable_struct_type = query_type<serializable_struct>();
	KM_TEST_REQUIRED(query_data<id>(serializable_struct_type) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(serializable_struct_type)->get_uuid() != uuid::nil());
	// Uncaught serialization exceptions will make the test fail.
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_struct_type);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		type input_type;
		archive(input_type);
		KM_TEST_REQUIRED(input_type == serializable_struct_type);
	}

	// Invalid identifier.
	type const invalid_type = type::invalid();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(invalid_type);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		type input_type = serializable_struct_type;
		archive(input_type);
		KM_TEST_REQUIRED(!input_type.is_valid());
	}
}

// Test that serialization of an RTTI type that doesn't have a valid serialization ID fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/type/non_serializable")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Type without a serialization ID.
	type const struct_without_id_type = query_type<struct_without_id>();
	KM_TEST_REQUIRED(query_data<id>(struct_without_id_type) == nullptr);
	buffer_stream text_buffer;
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(struct_without_id_type);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}

	// Type with invalid serialization ID.
	type const struct_with_invalid_id_type = query_type<struct_with_invalid_id>();
	KM_TEST_REQUIRED(query_data<id>(struct_with_invalid_id_type) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(struct_with_invalid_id_type)->get_uuid() == uuid::nil());
	text_buffer.seek(0, seek_mode::start);
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(struct_with_invalid_id_type);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

// Test that deserialization of an RTTI type identifier that doesn't map to a valid type fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/type/invalid_input")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	buffer_stream text_buffer;
	{
		// To create "legit" input data, we serialize an identifier for a temporary type with a valid serialization ID.
		info::type_info temporary_type_info{ info::type_category::class_type };
		type const temporary_type{ &temporary_type_info };
		KM_TEST_REQUIRED(temporary_type_info.add_data(id::data_uuid, object::make(move_initialization, id{ "49dfef63-45bd-4025-a196-aa8bb86a5d37"_uuid })));
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(temporary_type);
	}
	text_buffer.seek(0, seek_mode::start);
	try
	{
		type input_type;
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(input_type);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

// Test that if an enum type has RTTI data 'use_enum_rtti_data' attached to it, then serialization of a value of such type will use the RTTI enumerators information.
KM_TEST("km/rtti/serialization/type/use_enum_rtti_data")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		serializable_enum value = serializable_enum::second_value;
		archive(value);
		const_string_view const text_buffer_content{
			reinterpret_cast<char*>(text_buffer.get_buffer().get_data()),
			text_buffer.get_buffer().get_size()
		};
		KM_TEST_REQUIRED(text_buffer_content == "second_value"_sv);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		serializable_enum input_value = serializable_enum::first_value;
		archive(input_value);
		KM_TEST_REQUIRED(input_value == serializable_enum::second_value);
	}
}

// Test that a cvr-qualified RTTI type with a valid serialization ID can be serialized back and forth.
KM_TEST("km/rtti/serialization/cvr_type/serializable")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Serializable type.
	cvr_type const serializable_struct_const_reference_type = query_cvr_type<serializable_struct const&>();
	KM_TEST_REQUIRED(query_data<id>(serializable_struct_const_reference_type.get_unqualified_type()) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(serializable_struct_const_reference_type.get_unqualified_type())->get_uuid() != uuid::nil());
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_struct_const_reference_type);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		cvr_type input_type;
		archive(input_type);
		KM_TEST_REQUIRED(input_type == serializable_struct_const_reference_type);
	}

	// Invalid identifier.
	cvr_type const invalid_type = cvr_type::invalid();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(invalid_type);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		cvr_type input_type = serializable_struct_const_reference_type;
		archive(input_type);
		KM_TEST_REQUIRED(!input_type.is_valid());
	}
}

// Test that serialization of a cvr-qualified RTTI type that doesn't have a valid serialization ID fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/cvr_type/non_serializable")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Type without a serialization ID.
	cvr_type const struct_without_id_volatile_type = query_cvr_type<struct_without_id volatile>();
	KM_TEST_REQUIRED(query_data<id>(struct_without_id_volatile_type.get_unqualified_type()) == nullptr);
	buffer_stream text_buffer;
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(struct_without_id_volatile_type);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}

	// Type with an invalid serialization ID.
	cvr_type const struct_with_invalid_id_rvalue_reference_type = query_cvr_type<struct_with_invalid_id&&>();
	KM_TEST_REQUIRED(query_data<id>(struct_with_invalid_id_rvalue_reference_type.get_unqualified_type()) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(struct_with_invalid_id_rvalue_reference_type.get_unqualified_type())->get_uuid() == uuid::nil());
	text_buffer.seek(0, seek_mode::start);
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(struct_with_invalid_id_rvalue_reference_type);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

//! @brief Test that deserialization of a cvr-qualified RTTI type identifier that doesn't map to a valid type fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/cvr_type/invalid_input")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	buffer_stream text_buffer;
	{
		// To create "legit" input data, we serialize an identifier for a temporary type with a valid serialization ID.
		info::type_info temporary_type_info{ info::type_category::class_type };
		cvr_type const temporary_type{ &temporary_type_info, true, true };
		KM_TEST_REQUIRED(temporary_type_info.add_data(id::data_uuid, object::make(move_initialization, id{ "c9cb90a7-dc64-4cb4-97a9-a4bf8ed2d494"_uuid })));
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(temporary_type);
	}
	text_buffer.seek(0, seek_mode::start);
	try
	{
		cvr_type input_type;
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(input_type);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

}
