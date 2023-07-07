//!
//! @file   km/rtti/default_data.h
//! @author KanjiMachine
//! @brief  Collection of predefined and commonly used custom data definitions.
//!

#pragma once

#include "info/basic_info.h"

// KM.Common
#include <KM/Uuid.h>

// C++
#include <string>
#include <string_view>

namespace km::rtti
{
class FormalArgument;
class Function;
class Type;
class Variable;
}

namespace km::rtti::default_data
{
//! @brief Utility CRTP class that provides a convenient way to extract custom data from a type.
//! Define a data definition class that inherits from this template class using CRTP and with the
//! following members:
//!   static constexpr Uuid kDataUuid = <your data type's unique UUID>;
//!   using DataType = <your data type>;
//!   using ViewType = <the view data type>;
//! ViewType is the type returned by the Get method and it's a view type for DataType. It can be either DataType or another type
//! that can be constructed from it. ViewType must also be default-constructible, because a default constructed ViewType is
//! returned when the data is not found.
template<typename TDataClass>
struct Template
{
	static info::DataHandler const kHandler;

	//! @brief Extract the data from a type.
	//! @param t_type The type from which to extract the data.
	//! @return An object of type DataClass::ViewType on success. In case of failure it returns a default-constructed DataClass::ViewType object.
	template<typename TReference>
	static auto Get(TReference t_reference);
};

//! @brief Custom data type that provides a user-defined label for the info it's attached to.
struct Label : Template<Label>
{
	static constexpr Uuid kDataUuid = "ba6a8c30-135d-4018-9001-05605eb6f5da"_uuid;
	using DataType = std::string;
	using ViewType = std::string_view;
};

//! @brief Custom data type that provides a description for the info it's attached to.
struct Description : Template<Description>
{
	static constexpr Uuid kDataUuid = "4cbe3efb-d788-4b8d-9bda-f38e57c420c5"_uuid;
	using DataType = std::string;
	using ViewType = std::string_view;
};

//! @brief Custom data type that provides an identifier that can be used for persistency.
struct PersistentId : Template<PersistentId>
{
	static constexpr Uuid kDataUuid = "04f23a10-2a8e-4bc1-925f-98ea4d18c58b"_uuid;
	using DataType = Uuid;
	using ViewType = Uuid;

	KM_RTTI_API static bool DataHandler(Type t_type, Uuid const& t_data, bool t_isAdded);
	KM_RTTI_API static bool DataHandler(Variable t_variable, Uuid const& t_data, bool t_isAdded);
	KM_RTTI_API static bool DataHandler(Function t_function, Uuid const& t_data, bool t_isAdded);
	KM_RTTI_API static bool DataHandler(FormalArgument t_formalArgument, Uuid const& t_data, bool t_isAdded);
};
}

#include "default_data.inl"
