//!
//! @file   km/rtti/default_data.h
//! @author KanjiMachine
//! @brief  Collection of predefined and commonly used custom data definitions.
//!

#pragma once

// C++
#include <string>
#include <string_view>

// km.common
#include <km/uuid.h>

#include "info/basic_info.h"

namespace km::rtti
{
class formal_argument;
class function;
class type;
class variable;
}

namespace km::rtti::default_data
{

//! @brief Utility CRTP class that provides a convenient way to extract custom data from a type.
//! Define a data definition class that inherits from this template class using CRTP and with the
//! following members:
//!   static constexpr uuid data_uuid = <your data type's unique UUID>;
//!   using data_type = <your data type>;
//!   using view_type = <the view data type>;
//! view_type is the type returned by the get() method and it's a view type for data_type. It can be either data_type or another type
//! that can be constructed from it. view_type must also be default-constructible, because a default constructed view_type is
//! returned when the data is not found.
template<typename Data>
struct data_template
{
	static info::data_handler const handler;

	//! @brief Extract the data from a type.
	//! @param t_identifier The identifier from which to extract the data.
	//! @return An object of type Data::view_type on success. In case of failure it returns a default-constructed DataClass::view_type object.
	template<typename Identifier>
	static auto get(Identifier t_identifier);
};

//! @brief Custom data type that provides a user-defined label for the info it's attached to.
struct label : data_template<label>
{
	static constexpr uuid data_uuid = "ba6a8c30-135d-4018-9001-05605eb6f5da"_uuid;
	using data_type = std::string;
	using view_type = std::string_view;
};

//! @brief Custom data type that provides a description for the info it's attached to.
struct description : data_template<description>
{
	static constexpr uuid data_uuid = "4cbe3efb-d788-4b8d-9bda-f38e57c420c5"_uuid;
	using data_type = std::string;
	using view_type = std::string_view;
};

//! @brief Custom data type that provides an identifier that can be used for persistency.
struct persistent_id : data_template<persistent_id>
{
	static constexpr uuid data_uuid = "04f23a10-2a8e-4bc1-925f-98ea4d18c58b"_uuid;
	using data_type = uuid;
	using view_type = uuid;

	KM_RTTI_API static bool data_handler(type t_type, uuid const& t_data, bool t_added);
	KM_RTTI_API static bool data_handler(variable t_variable, uuid const& t_data, bool t_added);
	KM_RTTI_API static bool data_handler(function t_function, uuid const& t_data, bool t_added);
	KM_RTTI_API static bool data_handler(formal_argument t_formal_argument, uuid const& t_data, bool t_added);
};

}

#include "default_data.inl"
