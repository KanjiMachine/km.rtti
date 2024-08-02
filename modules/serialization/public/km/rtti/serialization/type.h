//!
//! \file   km/rtti/serialization/type.h
//! \author KanjiMachine
//! \brief  Serialization of RTTI type identifiers.
//!

#pragma once

// km.rtti
#include <km/rtti/type.h>

namespace km::serialization
{
class archive;
}

namespace km::rtti
{

//! \brief Serialization save function for RTTI type identifiers.
//! \details The save function succeeds if the identifier meets one of the following requirements:
//! - The identifier is invalid.
//! - The identifier refers to a type with a valid serialization ID (km::rtti::serialization::id).
//! \param t_object The RTTI type identifier to serialize.
//! \param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void save(serialization::archive& t_archive, type const& t_object);

//! \brief Serialization restore function for RTTI type identifiers.
//! \details The restore function succeeds if the serialized data comes from an identifier that meets one of the following requirements:
//! - The identifier is invalid.
//! - The identifier refers to a type with a valid serialization ID (km::rtti::serialization::id).
//! \param t_object The RTTI type identifier to serialize.
//! \param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void restore(serialization::archive& t_archive, type& t_object);

//! \brief Serialization save function for cvr-qualified RTTI type identifiers.
//! \details The requirements for unqualified RTTI type identifiers apply here as well.
//! \param t_object The cvr-qualified RTTI type identifier to serialize.
//! \param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void save(serialization::archive& t_archive, cvr_type const& t_object);

//! \brief Serialization restore function for cvr-qualified RTTI type identifiers.
//! \details The requirements for unqualified RTTI type identifiers apply here as well.
//! \param t_object The cvr-qualified RTTI type identifier to serialize.
//! \param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void restore(serialization::archive& t_archive, cvr_type& t_object);

}
