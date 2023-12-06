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
#include <km/rtti/extension_framework.h>
#include <km/rtti/info/type_info.h>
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

namespace km::rtti::serialization::unit_tests
{

//! @brief Custom exception class thrown by the assert handler.
class assert_handler_exception : public std::runtime_error
{
public:
	assert_handler_exception() :
		std::runtime_error{ "KM_RTTI_ASSERT" }
	{
	}
};

//! @brief RAII class that installs a custom assert handler.
//! The assert handler will throw an exception, which will cause the current test to fail.
//! The old handler is restored on destruction.
class scoped_assert_handler
{
public:
	scoped_assert_handler() :
		m_previous_handler{ install_assert_handler(&_handler) }
	{
	}

	~scoped_assert_handler()
	{
		install_assert_handler(std::move(m_previous_handler));
	}

private:
	static void _handler(assert_info const& t_info)
	{
		// Print the assert's details.
		test::log() << "An assert has been triggered inside km.rtti! Here are the details:";
		test::log() << "  File:      " << t_info.file_name;
		test::log() << "  Line:      " << t_info.line_number;
		test::log() << "  Condition: " << t_info.condition;
		if (!t_info.message.empty())
		{
			test::log() << "  Message:   " << t_info.message;
		}

		// The test is failed.
		throw assert_handler_exception{};
	}

private:
	assert_handler m_previous_handler;
};

KM_RTTI_EXTEND_CPP_TYPE(int, t_type)
{
	t_type.add_data<id>("fceeca50-7f81-4bdd-b718-1f8fd410366a"_uuid);
}

KM_RTTI_EXTEND_CPP_TYPE(bool, t_type)
{
	t_type.add_data<id>(uuid::nil());
}

//! @brief Test that an RTTI type with a valid serialization ID can be serialized back and forth.
KM_TEST("km/rtti/serialization/type/round_trip")
{
	scoped_assert_handler const rtti_assert_scope;
	system const rtti_system;

	// Type 'int' has a valid serialization ID.
	type const int_type = query_type<int>();
	KM_TEST_REQUIRED(query_data<id>(int_type) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(int_type)->get_uuid() != uuid::nil());

	// Test round-trip serialization for type 'int'.
	// Uncaught serialization exceptions will make the test fail.
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(int_type);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		type input_type;
		archive(input_type);
		KM_TEST_REQUIRED(input_type == int_type);
	}

	// Test round-trip serialization for the invalid identifier.
	type const invalid_type = type::invalid();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(invalid_type);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		type input_type = int_type;
		archive(input_type);
		KM_TEST_REQUIRED(!input_type.is_valid());
	}
}

//! @brief Test that serialization of an RTTI type that doesn't have a valid serialization ID fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/type/no_id")
{
	scoped_assert_handler const rtti_assert_scope;
	system const rtti_system;

	// Type 'float' doesn't have a serialization ID.
	type const float_type = query_type<float>();
	KM_TEST_REQUIRED(query_data<id>(float_type) == nullptr);

	// Type 'bool' has a serialization ID, but it's invalid.
	type const bool_type = query_type<bool>();
	KM_TEST_REQUIRED(query_data<id>(bool_type) != nullptr);
	KM_TEST_REQUIRED(query_data<id>(bool_type)->get_uuid() == uuid::nil());

	buffer_stream text_buffer;
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(float_type);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}

	text_buffer.seek(0, seek_mode::start);
	try
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(bool_type);
		KM_TEST_FAILED;
	}
	catch (runtime_error const&) {}
}

//! @brief Test that deserialization of an RTTI type identifier that doesn't map to a valid type fails with a serialization run-time error.
KM_TEST("km/rtti/serialization/type/invalid_input")
{
	scoped_assert_handler const rtti_assert_scope;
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

}
