//!
//! \file   km/rtti/serialization/object.h
//! \author KanjiMachine
//! \brief  Serialization of RTTI objects.
//!

#pragma once

// km.rtti
#include <km/rtti/object.h>

namespace km::serialization
{
class archive;
}

namespace km::rtti
{

//! \brief Serialization function for RTTI objects.
//! \details This function serializes RTTI objects through the any interface (km::serialization::any); the object's identity (the type information) and value are serialized.
//! Serialization of this decorator uses the following serialization contexts in exclusive access mode:
//! - 'km::rtti::serialization::custom_initialization_context': If a context of this type is available, then custom initialization is used when initializing the object; otherwise, default initialization is used.
//! Serialization fails if:
//! - (Input only) The object's content cannot be initialized.
//! - The object's content type is a reference or it's volatile-qualified.
//! - The object's content type is not serializable.
//! - The object's content type doesn't have a valid serialization proxy.
//! \param t_object The RTTI object to serialize.
//! \param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void serialize(serialization::archive& t_archive, object& t_object);

namespace serialization
{

using namespace km::serialization;

//! \brief Create a decorator object that serializes only the content of an RTTI object.
//! \details Serialization of this decorator doesn't use any serialization context.
//! Serialization fails if:
//! - The object's content is volatile-qualified.
//! - (Input only) The object's content is const-qualified.
//! - The object's content type doesn't have a valid serialization proxy.
//! \param t_object The RTTI object to serialize.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
auto content_only(object const& t_object) noexcept;

}

}

#include "object.inl"
