//!
//! @file   km/rtti/serialization/data.h
//! @author KanjiMachine
//! @brief  Data definitions used by RTTI serialization.
//!

#pragma once

// km.common
#include <km/class_utils.h>
#include <km/macro_utils.h>
#include <km/uuid.h>

// km.rtti
#include <km/rtti/data.h>

namespace km::serialization {}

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

//! @brief Rebuild the internal ID map.
//! This operation is performed automatically when necessary, but it can also be done in advance.
KM_RTTI_SERIALIZATION_API void rebuild_id_map();

}
