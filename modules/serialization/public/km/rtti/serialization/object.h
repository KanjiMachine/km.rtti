//!
//! @file   km/rtti/serialization/object.h
//! @author KanjiMachine
//! @brief  Serialization of RTTI objects.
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

//! @brief Serialization function for RTTI objects.
//! This function serializes RTTI objects through the any interface (km::serialization::any); the object's identity (the type information) and value are serialized.
//! Input serialization fails (with a serialization exception) if:
//! - The object's content type cannot be restored.
//! - The restored object's content type is valid, but not default-constructible.
//! - The restored object's content type is a reference or it's volatile-qualified.
//! - The restored object's value is not serializable (the value type doesn't have a valid serialization proxy) or it cannot be restored.
//! Output serialization fails (with a serialization exception) if:
//! - The object is non-empty, and its content is either a reference or it's volatile-qualified.
//! - The object is non-empty, and its type is not serializable (the value type doesn't have a valid serialization ID).
//! - The object is non-empty, and its value is not serializable (the value type doesn't have a valid serialization proxy).
//! @param t_object The RTTI object to serialize.
//! @param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void serialize(serialization::archive& t_archive, object& t_object);

namespace serialization
{

using namespace km::serialization;

//! @brief Create a decorator object that serializes only the value of an RTTI object (its identity is preserved).
//! Serialization of the RTTI object's value fails if:
//! - The object's content is volatile-qualified.
//! - (Input only) The object's content is const-qualified.
//! - The object's content is not serializable (the content type doesn't have a valid serialization proxy) or it fails serialization.
//! @param t_object The RTTI object to serialize.
//! @return A decorator of implementation-defined type that serializes only the object's content.
auto value_only(object const& t_object) noexcept;

}

}

#include "object.inl"
