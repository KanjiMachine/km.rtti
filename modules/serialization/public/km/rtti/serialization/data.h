//!
//! \file   km/rtti/serialization/data.h
//! \author KanjiMachine
//! \brief  Data definitions used by RTTI serialization.
//!

#pragma once

// C++
#include <type_traits>

// km.common
#include <km/class_utils.h>
#include <km/macro_utils.h>
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>
#include <km/rtti/extensions/cpp_data.h>

// km.serialization
#include <km/serialization/types/enum.h>

namespace km::serialization
{
class archive;
}

namespace km::rtti
{
class type;
}

namespace km::rtti::serialization
{

using namespace km::serialization;

//! \brief Data definition that provides an unique ID for serialization of RTTI identifiers.
//! \details A serialization ID is a random UUID (version 4, variant 1), unique in the scope of the same RTTI identifier type.
//! Any RTTI identifier with a valid serialization ID attached to it becomes serializable.
class KM_HINT_EBCO id : public data_definition, private no_copy
{
public:
	static constexpr uuid data_uuid = "4eb4d0df-7b88-4e6b-90b6-f1364f431643"_uuid;
	using data_type = id;

public:
	//! \brief Create a serialization ID.
	//! \param t_uuid The serialization ID's value (an UUIDv4 variant 1).
	KM_RTTI_SERIALIZATION_API id(km::uuid const& t_uuid) noexcept;
	KM_RTTI_SERIALIZATION_API id(id&& t_other) noexcept;
	KM_RTTI_SERIALIZATION_API ~id();

	//! \brief Get the UUID value.
	//! \return The UUID value.
	uuid const& get_uuid() const noexcept { return m_uuid; }

	KM_RTTI_SERIALIZATION_API id& operator=(id&& t_other) noexcept;
	operator uuid const& () const noexcept { return m_uuid; }

private:
	void _invalidate_id_map() noexcept;

private:
	uuid m_uuid;
};
static_assert(traits::is_data_definition_v<id>);

//! \brief RTTI type value serialization proxy.
//! \details Attach this data to an RTTI type in order to make RTTI objects containing values of that type serializable.
class proxy : public data_definition
{
public:
	static constexpr uuid data_uuid = "1335a8be-3b5b-40a7-8e8f-9d8c1bee19d2"_uuid;
	using data_type = proxy;

	//! \brief Signature of the proxy's serialization function.
	//! \details A function with this signature is invoked when the proxy is used with a valid RTTI object.
	//! \param t_archive The serialization archive.
	//! \param t_value Pointer to the RTTI object's value to serialize; it's guaranteed to be valid.
	//! \param t_type The type of the value pointed by 't_value'.
	using function_type = void(*)(archive& t_archive, void* t_value, type t_type);

public:
	//! \brief Create a serialization proxy.
	//! \param t_function The proxy's serialization function.
	explicit KM_RTTI_SERIALIZATION_API proxy(function_type t_function) noexcept;

	//! \brief Create a serialization proxy for a C++ type.
	//! \tparam T The type.
	template<typename T>
	explicit proxy(extensions::implicit_type_argument_tag<T>) noexcept;

	proxy(proxy const&) noexcept = default;
	KM_RTTI_SERIALIZATION_API proxy(proxy&&) noexcept;
	~proxy() = default;

	proxy& operator=(proxy const& t_other) noexcept = default;
	KM_RTTI_SERIALIZATION_API proxy& operator=(proxy&&) noexcept;

	//! \brief Serialize an RTTI object through an archive using this proxy.
	//! \param t_archive The serialization archive.
	//! \param t_object The RTTI object to serialize.
	KM_RTTI_SERIALIZATION_API void operator()(archive& t_archive, object const& t_object) const;

private:
	template<typename T>
	static void _proxy_impl(archive& t_archive, void* t_value, type t_type);

private:
	function_type m_function;
};
static_assert(traits::is_data_definition_v<proxy>);

//! \brief RTTI data that installs an enumerator proxy for the enum type based on RTTI information.
//! \details Attaching this data to a C++ enum type will make serialization use RTTI enumerators information, and KM_SERIALIZATION_ENUMERATION_BEGIN() will not be necessary anymore.
//! Attaching this data to any other type has no effect.
//! \note The entire class is exported to circumvent what it seems to be a MSVC-specific issue: the delegating constructor looks for the 'vftable' symbol, which is not exported unless the API macro is applied to the class itself.
//! This seems to happen only when the move constructor is deleted, but even if removing inheritance from 'no_copy_no_move', it's still looking for the symbols of the re-implemented virtual functions.
class KM_RTTI_SERIALIZATION_API KM_HINT_EBCO use_enum_rtti_data : public data_definition, private enumerator_provider, private no_copy_no_move
{
public:
	static constexpr uuid data_uuid = "74b3d509-549f-4261-b8d1-06a4dc4b6dcc"_uuid;
	using data_type = use_enum_rtti_data;

	static std::size_t constexpr enumerator_provider_priority = default_enum_provider_priority + 1;

public:
	template<typename T, std::enable_if_t<std::is_enum_v<T>>* = nullptr>
	explicit use_enum_rtti_data(extensions::implicit_type_argument_tag<T>);

	~use_enum_rtti_data();

private:
	explicit use_enum_rtti_data(type_id t_type_id, type t_type) noexcept;

	// enumerator_provider
	virtual std::size_t get_enumerators_count() const noexcept override;
	virtual const_string_view get_enumerator_name(std::size_t t_index) const override;
	virtual void get_enumerator_value(std::size_t t_index, void* t_out_value) const override;
	// ~enumerator_provider

private:
	type_id m_type_id;
	type m_type;
};
static_assert(traits::is_data_definition_v<use_enum_rtti_data>);

//! \brief Rebuild the internal ID map.
//! \note This operation is performed automatically when necessary, but it can also be done on demand.
KM_RTTI_SERIALIZATION_API void rebuild_id_map();

}

#include "data.inl"
