//!
//! @file   km/rtti/serialization/data.h
//! @author KanjiMachine
//! @brief  Data definitions used by RTTI serialization.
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

//! @brief Data definition that provides an unique ID for serialization of RTTI identifiers.
//! A serialization ID is a random UUID (version 4, variant 1), unique in the scope of the same RTTI identifier type.
//! Any RTTI identifier with a valid serialization ID attached to it becomes serializable.
class KM_HINT_EBCO id : public data_definition, private no_copy
{
public:
	static constexpr uuid data_uuid = "4eb4d0df-7b88-4e6b-90b6-f1364f431643"_uuid;
	using data_type = id;

public:
	//! @brief Create a serialization ID.
	//! @param t_uuid The serialization ID's value (an UUIDv4 variant 1).
	KM_RTTI_SERIALIZATION_API id(km::uuid const& t_uuid) noexcept;
	KM_RTTI_SERIALIZATION_API id(id&& t_other) noexcept;
	KM_RTTI_SERIALIZATION_API ~id();

	//! @brief Get the UUID value.
	//! @return The UUID value.
	uuid const& get_uuid() const noexcept { return m_uuid; }

	KM_RTTI_SERIALIZATION_API id& operator=(id&& t_other) noexcept;
	operator uuid const& () const noexcept { return m_uuid; }

private:
	void _invalidate_id_map() noexcept;

private:
	uuid m_uuid;
};
static_assert(traits::is_data_definition_v<id>);

//! @brief RTTI type value serialization proxy.
//! Attach this data to an RTTI type in order to make RTTI objects containing values of that type serializable.
class proxy : public data_definition
{
public:
	static constexpr uuid data_uuid = "1335a8be-3b5b-40a7-8e8f-9d8c1bee19d2"_uuid;
	using data_type = proxy;

	//! @brief Signature of the proxy's serialization function.
	//! A function with this signature is invoked when the proxy is used with a valid RTTI object.
	//! @param t_archive The serialization archive.
	//! @param t_value Pointer to the RTTI object's value to serialize; it's guaranteed to be valid.
	//! @param t_type The type of the value pointed by 't_value'.
	using function_type = void(*)(archive& t_archive, void* t_value, type t_type);

public:
	//! @brief Create a serialization proxy.
	//! @param t_function The proxy's serialization function.
	explicit KM_RTTI_SERIALIZATION_API proxy(function_type t_function) noexcept;

	//! @brief Create a serialization proxy for a C++ type.
	//! @tparam T The type.
	template<typename T>
	explicit proxy(extensions::implicit_type_argument_tag<T>) noexcept;

	proxy(proxy const&) noexcept = default;
	KM_RTTI_SERIALIZATION_API proxy(proxy&&) noexcept;
	~proxy() = default;

	proxy& operator=(proxy const& t_other) noexcept = default;
	KM_RTTI_SERIALIZATION_API proxy& operator=(proxy&&) noexcept;

	//! @brief Serialize an RTTI object through an archive using this proxy.
	//! @param t_archive The serialization archive.
	//! @param t_object The RTTI object to serialize.
	KM_RTTI_SERIALIZATION_API void operator()(archive& t_archive, object const& t_object) const;

private:
	template<typename T>
	static void _proxy_impl(archive& t_archive, void* t_value, type t_type);

private:
	function_type m_function;
};
static_assert(traits::is_data_definition_v<proxy>);

//! @brief Rebuild the internal ID map.
//! This operation is performed automatically when necessary, but it can also be done in advance.
KM_RTTI_SERIALIZATION_API void rebuild_id_map();

}

#include "data.inl"
