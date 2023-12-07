//!
//! @file   function.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of RTTI function identifiers.
//!

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/extension_framework.h>
#include <km/rtti/function.h>
#include <km/rtti/info/function_info.h>
#include <km/rtti/system.h>

// km.rtti.serialization
#include <km/rtti/serialization/data.h>
#include <km/rtti/serialization/function.h>

// km.serialization
#include <km/serialization/archives/text_input_archive.h>
#include <km/serialization/archives/text_output_archive.h>
#include <km/serialization/streams/buffer_stream.h>

// km.test
#include <km/test/framework.h>

#include "utils/assert_handler.h"

namespace km::rtti::serialization::unit_tests
{

static bool serializable_function(int t_value)
{
	return false;
}

static bool non_serializable_function_1(int t_value)
{
	return false;
}

static bool non_serializable_function_2(int t_value)
{
	return false;
}

KM_RTTI_EXTEND_CPP_FUNCTION(serializable_function, t_function)
{
	t_function.add_data<id>("9a75fd1c-3cd7-446a-b741-2a9b3f518e08"_uuid);
}

KM_RTTI_EXTEND_CPP_FUNCTION(non_serializable_function_2, t_function)
{
	t_function.add_data<id>(uuid::nil());
}

//! @brief Test that an RTTI function with a valid serialization ID can be serialized back and forth.
KM_TEST("km/rtti/serialization/function/round_trip")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Variable 'serializable_variable' has a valid serialization ID.
	function const serializable_function_identifier = query_function<std::addressof(serializable_function)>();
	KM_TEST_REQUIRED(query_data<id>(serializable_function_identifier) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(serializable_function_identifier)->get_uuid() != uuid::nil());

	// Test round-trip serialization for function 'serializable_function'.
	// Uncaught serialization exceptions will make the test fail.
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(serializable_function_identifier);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		function input_function;
		archive(input_function);
		KM_TEST_REQUIRED(input_function == serializable_function_identifier);
	}

	// Test round-trip serialization for the invalid identifier.
	function const invalid_function = function::invalid();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(invalid_function);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		function input_function = serializable_function_identifier;
		archive(input_function);
		KM_TEST_REQUIRED(!input_function.is_valid());
	}
}

//! @brief Test that serialization of an RTTI function that doesn't have a valid serialization ID fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/function/no_id")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Function 'non_serializable_function_1' doesn't have a serialization ID.
	function const non_serializable_function_1_identifier = query_function<std::addressof(non_serializable_function_1)>();
	KM_TEST_REQUIRED(query_data<id>(non_serializable_function_1_identifier) == nullptr);

	// Function 'non_serializable_function_2' has a serialization ID, but it's invalid.
	function const non_serializable_function_2_identifier = query_function<std::addressof(non_serializable_function_2)>();
	KM_TEST_REQUIRED(query_data<id>(non_serializable_function_2_identifier) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(non_serializable_function_2_identifier)->get_uuid() == uuid::nil());

	buffer_stream text_buffer;
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(non_serializable_function_1_identifier);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}

	text_buffer.seek(0, seek_mode::start);
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(non_serializable_function_2_identifier);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

//! @brief Test that deserialization of an RTTI function identifier that doesn't map to a valid function fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/function/invalid_input")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	buffer_stream text_buffer;
	{
		// To create "legit" input data, we serialize an identifier for a temporary global function with a valid serialization ID.
		info::function_info temporary_function_info{};
		function const temporary_function_identifier{ &temporary_function_info };
		KM_TEST_REQUIRED(temporary_function_info.add_data(id::data_uuid, object::make(move_initialization, id{ "1b778c01-3e82-47b4-878e-1c09c924732b"_uuid })));
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(temporary_function_identifier);
	}
	text_buffer.seek(0, seek_mode::start);
	try
	{
		function input_function;
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(input_function);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

}
