//!
//! @file   variable.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of RTTI variable identifiers.
//!

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/extension_framework.h>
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

namespace km::rtti::serialization::unit_tests
{

static int serializable_variable;
static int non_serializable_variable_1;
static int non_serializable_variable_2;

KM_RTTI_EXTEND_CPP_VARIABLE(serializable_variable, t_variable)
{
	t_variable.add_data<id>("2aa1de21-e054-487c-bdfd-b067113647a3"_uuid);
}

KM_RTTI_EXTEND_CPP_VARIABLE(non_serializable_variable_2, t_variable)
{
	t_variable.add_data<id>(uuid::nil());
}

//! @brief Test that an RTTI variable with a valid serialization ID can be serialized back and forth.
KM_TEST("km/rtti/serialization/variable/round_trip")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Variable 'serializable_variable' has a valid serialization ID.
	variable const serializable_variable_identifier = query_variable<std::addressof(serializable_variable)>();
	KM_TEST_REQUIRED(query_data<id>(serializable_variable_identifier) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(serializable_variable_identifier)->get_uuid() != uuid::nil());

	// Test round-trip serialization for variable 'serializable_variable'.
	// Uncaught serialization exceptions will make the test fail.
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_variable_identifier);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		variable input_variable;
		archive(input_variable);
		KM_TEST_REQUIRED(input_variable == serializable_variable_identifier);
	}

	// Test round-trip serialization for the invalid identifier.
	variable const invalid_variable = variable::invalid();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(invalid_variable);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		variable input_variable = serializable_variable_identifier;
		archive(input_variable);
		KM_TEST_REQUIRED(!input_variable.is_valid());
	}
}

//! @brief Test that serialization of an RTTI variable that doesn't have a valid serialization ID fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/variable/no_id")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Variable 'non_serializable_variable_1' doesn't have a serialization ID.
	variable const non_serializable_variable_1_identifier = query_variable<std::addressof(non_serializable_variable_1)>();
	KM_TEST_REQUIRED(query_data<id>(non_serializable_variable_1_identifier) == nullptr);

	// Variable 'non_serializable_variable_2' has a serialization ID, but it's invalid.
	variable const non_serializable_variable_2_identifier = query_variable<std::addressof(non_serializable_variable_2)>();
	KM_TEST_REQUIRED(query_data<id>(non_serializable_variable_2_identifier) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(non_serializable_variable_2_identifier)->get_uuid() == uuid::nil());

	buffer_stream text_buffer;
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(non_serializable_variable_1_identifier);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}

	text_buffer.seek(0, seek_mode::start);
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(non_serializable_variable_2_identifier);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

//! @brief Test that deserialization of an RTTI variable identifier that doesn't map to a valid variable fails with a serialization run-time error.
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
	text_buffer.seek(0, seek_mode::start);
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
