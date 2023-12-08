//!
//! @file   object.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of RTTI objects.
//!

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/extension_framework.h>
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

// km.test
#include <km/test/framework.h>

#include "utils/assert_handler.h"

namespace km::rtti::serialization::unit_tests
{

//! @brief Test serializable class with a custom constructor.
class my_serializable_class
{
public:
	my_serializable_class(int t_my_int, float t_my_float, char t_my_char) noexcept :
		m_my_int{ t_my_int },
		m_my_float{ t_my_float },
		m_my_char{ t_my_char }
	{
	}

	void serialize(archive& t_archive)
	{
		t_archive(m_my_int, "my_int");
		t_archive(m_my_float, "my_float");
		t_archive(m_my_char, "my_char");
	}

	int get_my_int() const { return m_my_int; }
	void set_my_int(int t_value) { m_my_int = t_value; }

	float get_my_float() const { return m_my_float; }
	void set_my_float(float t_value) { m_my_float = t_value; }

	char get_my_char() const { return m_my_char; }
	void set_my_char(char t_value) { m_my_char = t_value; }

private:
	int m_my_int;
	float m_my_float;
	char m_my_char;
};

KM_RTTI_EXTEND_CPP_TYPE(unsigned int, t_type)
{
	t_type.add_data<id>("6e5f7f0b-31cf-4551-b75b-e2483e56ced2"_uuid);
	t_type.add_data<proxy>(std::in_place_type<unsigned int>);
}

KM_RTTI_EXTEND_CPP_TYPE(my_serializable_class, t_type)
{
	t_type.add_data<id>("a0ad3672-f2cf-4e33-87ff-d9b635daec74"_uuid);
	t_type.add_data<proxy>(std::in_place_type<my_serializable_class>);
	if (auto constructor = t_type.add_constructor<int, float, char>("constructor.int.float.char"_sv))
	{
		constructor.get_next_formal_argument("t_my_int"_sv);
		constructor.get_next_formal_argument("t_my_float"_sv);
		constructor.get_next_formal_argument("t_my_char"_sv);
	}
}

//! @brief Test that it's possible to serialized back and forth a RTTI object that satisfies the requirements to be serializable.
KM_TEST("km/rtti/serialization/object/round_trip")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Test round-trip for a serializable non-const object.
	object my_int_object = object::make(copy_initialization, (unsigned int)15);
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(my_int_object);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		object input_object;
		archive(input_object);
		KM_TEST_REQUIRED(input_object.get_cvr_type() == query_cvr_type<unsigned int>());
		KM_TEST_REQUIRED(*static_cast<unsigned int*>(input_object.get_raw_pointer()) == 15);
	}

	// Test round-trip for a serializable const object.
	my_int_object = object::make(copy_initialization, (unsigned int)1000);
	my_int_object.set_const();
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(my_int_object);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		object input_object;
		archive(input_object);
		KM_TEST_REQUIRED(input_object.get_cvr_type() == query_cvr_type<unsigned int const>());
		KM_TEST_REQUIRED(*static_cast<unsigned int const*>(input_object.get_raw_const_pointer()) == 1000);
	}

	// Test round-trip serialization for the empty object.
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

//! @brief Test that it's possible to serialize back and forth a non-default-constructible type
//! as long as it as a custom constructor and a valid custom initialization context is provided.
KM_TEST("km/rtti/serialization/object/custom_initialization")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	object my_custom_object = object::make(copy_initialization, my_serializable_class{ 1, 2.f, '3' });
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		// The context is not required for output serialization.
		archive(my_custom_object);
	}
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
		KM_TEST_REQUIRED(input_object.get_cvr_type() == query_cvr_type<my_serializable_class>());
		KM_TEST_REQUIRED(static_cast<my_serializable_class*>(input_object.get_raw_pointer())->get_my_int() == 1);
		KM_TEST_REQUIRED(static_cast<my_serializable_class*>(input_object.get_raw_pointer())->get_my_float() == 2.f);
		KM_TEST_REQUIRED(static_cast<my_serializable_class*>(input_object.get_raw_pointer())->get_my_char() == '3');
	}
}

}
