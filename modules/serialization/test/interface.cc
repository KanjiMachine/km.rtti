//!
//! @file   interface.cc
//! @author KanjiMachine
//! @brief  Unit tests for serialization of RTTI interfaces.
//!

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/extension_framework.h>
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

namespace km::rtti::serialization::unit_tests
{

//! @brief Test non-serializable base class.
class my_non_serializable_base_class
{
public:
	virtual ~my_non_serializable_base_class() {}

	virtual int get_my_int() const noexcept = 0;
};

//! @brief Test serializable derived class.
class my_serializable_derived_class : public my_non_serializable_base_class
{
public:
	my_serializable_derived_class(int t_my_int = 4) :
		m_my_int{ t_my_int }
	{
	}

	virtual int get_my_int() const noexcept override { return m_my_int; }

	void serialize(archive& t_archive)
	{
		t_archive(m_my_int, "my_int");
	}

private:
	int m_my_int;
};

KM_RTTI_EXTEND_CPP_TYPE(my_serializable_derived_class, t_type)
{
	t_type.add_data<id>("378e2c2f-032c-4b5a-b8b6-111194dbf321"_uuid);
	t_type.add_data<proxy>(std::in_place_type<my_serializable_derived_class>);
	t_type.set_base_classes<my_non_serializable_base_class>();
}

//! @brief Test that it's possible to serialized back and forth a RTTI interface that satisfies the requirements to be serializable.
KM_TEST("km/rtti/serialization/interface/round_trip")
{
	assert_handler_scope const rtti_assert_scope;
	system const rtti_system;

	// Test round-trip for an interface holding a serializable value.
	interface<my_non_serializable_base_class> const my_class_interface = object::make<my_serializable_derived_class>(default_initialization);
	buffer_stream text_buffer;
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(my_class_interface);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		interface<my_non_serializable_base_class> input_interface;
		archive(input_interface);
		KM_TEST_REQUIRED(input_interface.get_cvr_type() == query_cvr_type<my_serializable_derived_class>());
		KM_TEST_REQUIRED(input_interface->get_my_int() == 4);
	}

	// Test round-trip serialization for the empty interface.
	interface<my_non_serializable_base_class> const empty_interface;
	text_buffer.clear_buffer();
	{
		text_output_archive archive{ text_archive_encoding::utf8, text_buffer };
		archive(empty_interface);
	}
	text_buffer.seek(0, seek_mode::start);
	{
		text_input_archive archive{ text_archive_encoding::utf8, text_buffer };
		interface<my_non_serializable_base_class> input_interface = my_class_interface.get_object().reference();
		archive(input_interface);
		KM_TEST_REQUIRED(input_interface.is_empty());
	}
}

}
