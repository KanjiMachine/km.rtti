//!
//! \file   variable.cc
//! \author KanjiMachine
//! \brief  Unit tests for serialization of RTTI variable identifiers.
//!

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/info/variable_info.h>
#include <km/rtti/system.h>
#include <km/rtti/variable.h>

// km.rtti.serialization
#include <km/rtti/serialization/data.h>
#include <km/rtti/serialization/variable.h>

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

// Test that an RTTI variable with a valid serialization ID can be serialized back and forth.
KM_TEST("km/rtti/serialization/variable/serializable")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Serializable variable identifier.
	variable const serializable_variable_identifier = query_variable<std::addressof(serializable_variable)>();
	KM_TEST_REQUIRED(query_data<id>(serializable_variable_identifier) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(serializable_variable_identifier)->get_uuid() != uuid::nil());
	// Uncaught serialization exceptions will make the test fail.
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_variable_identifier);
	}
	text_buffer.seek(0, seek_mode::begin);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		variable input_variable;
		archive(input_variable);
		KM_TEST_REQUIRED(input_variable == serializable_variable_identifier);
	}

	// Invalid identifier.
	variable const invalid_variable = variable::invalid();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(invalid_variable);
	}
	text_buffer.seek(0, seek_mode::begin);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		variable input_variable = serializable_variable_identifier;
		archive(input_variable);
		KM_TEST_REQUIRED(!input_variable.is_valid());
	}
}

// Test that serialization of an RTTI variable that doesn't have a valid serialization ID fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/variable/non_serializable")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Variable without a serialization ID.
	variable const variable_without_id_identifier = query_variable<std::addressof(variable_without_id)>();
	KM_TEST_REQUIRED(query_data<id>(variable_without_id_identifier) == nullptr);
	buffer_stream text_buffer;
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(variable_without_id_identifier);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}

	// Variable with an invalid serialization ID.
	variable const variable_with_invalid_id_identifier = query_variable<std::addressof(variable_with_invalid_id)>();
	KM_TEST_REQUIRED(query_data<id>(variable_with_invalid_id_identifier) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(variable_with_invalid_id_identifier)->get_uuid() == uuid::nil());

	text_buffer.seek(0, seek_mode::begin);
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(variable_with_invalid_id_identifier);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

// Test that deserialization of an RTTI variable identifier that doesn't map to a valid variable fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/variable/invalid_input")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	buffer_stream text_buffer;
	{
		// To create "legit" input data, we serialize an identifier for a temporary global variable with a valid serialization ID.
		info::variable_info temporary_variable_info{};
		variable const temporary_variable_identifier{ &temporary_variable_info };
		KM_TEST_REQUIRED(temporary_variable_info.add_data(id::data_uuid, object::make(move_initialization, id{ "322b01f1-e163-443b-8537-dfd658a89d92"_uuid })));
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(temporary_variable_identifier);
	}
	text_buffer.seek(0, seek_mode::begin);
	try
	{
		variable input_variable;
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(input_variable);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

}
