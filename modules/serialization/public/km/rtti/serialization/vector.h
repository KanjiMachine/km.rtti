//!
//! \file   km/rtti/serialization/vector.h
//! \author KanjiMachine
//! \brief  Serialization of RTTI vectors.
//!

#pragma once

// km.rtti
#include <km/rtti/vector.h>

namespace km::serialization
{
class archive;
}

namespace km::rtti
{

//! \brief Serialization function for RTTI vectors.
//! \details This function serializes RTTI vectors through the any interface (km::serialization::any) and the container interface (km::serialization::container)
//! at the same time (container inside any); the vector's identity (element type and size) and content are serialized.
//! Serialization of this decorator uses the following serialization contexts in exclusive access mode:
//! - 'km::rtti::serialization::custom_initialization_context': If a context of this type is available, then custom initialization is used when resizing the vector; otherwise, default initialization is used.
//! Serialization fails if:
//! - (Input only) The vector's input element type is valid, but not compatible with an RTTI vector.
//! - (Input only) The vector's input element type is a reference or it's volatile-qualified.
//! - (Input only) The vector cannot be resized.
//! - The vector is non-empty, and its (input) element type is not serializable (it doesn't have a valid serialization ID).
//! - The vector is non-empty, and its (input) element type doesn't have a valid serialization proxy.
//! \param t_object The RTTI vector to serialize.
//! \param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void serialize(serialization::archive& t_archive, vector& t_object);

namespace serialization
{

using namespace km::serialization;

//! \brief Create a decorator object that serializes the size and content of an RTTI vector, but not its element type information.
//! \details This decorator serializes RTTI vectors through the container interface (km::serialization::container)
//! Serialization of this decorator uses the following serialization contexts in exclusive access mode:
//! - 'km::rtti::serialization::custom_initialization_context': If a context of this type is available, then custom initialization is used when resizing the vector; otherwise, default initialization is used.
//! Serialization fails if:
//! - (Input only) Either the vector itself or its content is const-qualified.
//! - (Input only) The vector cannot be resized.
//! - The vector is non-empty, and its (input) element type doesn't have a valid serialization proxy.
//! \param t_object The RTTI vector to serialize.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
auto size_and_content(vector& t_object) noexcept;
auto size_and_content(vector const& t_object) noexcept;
auto size_and_content(vector&& t_object) noexcept;

//! \brief Create a decorator object that serializes only the content of an RTTI vector.
//! \details This decorator serializes RTTI vectors through the container interface (km::serialization::container)
//! It's not required to resize the vector beforehand when restoring; the expected size must be provided explicitly, and the serialization logic will take care of resizing when necessary.
//! Serialization of this decorator uses the following serialization contexts in exclusive access mode:
//! - 'km::rtti::serialization::custom_initialization_context': If a context of this type is available, then custom initialization is used when resizing the vector; otherwise, default initialization is used.
//! Serialization fails if:
//! - (Input only) The vector's content is const-qualified.
//! - (Input only) The vector cannot be resized.
//! - (Input only) There's a mismatch between the vector's expected size and the serialized content (whether this is detected or not is archive-dependent).
//! - The vector is non-empty, and its (input) element type doesn't have a valid serialization proxy.
//! \param t_object The RTTI vector to serialize.
//! \param t_expected_size The vector's expected size.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
auto content_only(vector& t_object, std::size_t t_expected_size) noexcept;
auto content_only(vector const& t_object, std::size_t t_expected_size) noexcept;
auto content_only(vector&& t_object, std::size_t t_expected_size) noexcept;

//! \brief Create a decorator object that serializes only the content of an RTTI vector.
//! \details This decorator serializes RTTI vectors through the container interface (km::serialization::container)
//! When restoring, the vector must have the correct size.
//! Serialization of this decorator doesn't use any serialization context.
//! Serialization fails if:
//! - (Input only) The vector's content is const-qualified.
//! - (Input only) There's a mismatch between the vector's size and the serialized content (whether this is detected or not is archive-dependent).
//! - The vector is non-empty, and its (input) element type doesn't have a valid serialization proxy.
//! \param t_object The RTTI vector to serialize.
//! \return An implementation-defined decorator object that must be passed to archive::operator().
auto content_only(vector const& t_object) noexcept;

}

}

#include "vector.inl"
