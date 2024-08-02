//!
//! \file   km/rtti/serialization/function.h
//! \author KanjiMachine
//! \brief  Serialization of RTTI function identifiers.
//!

#pragma once

// km.rtti
#include <km/rtti/function.h>

namespace km::serialization
{
class archive;
}

namespace km::rtti
{

//! \brief Serialization save function for RTTI function identifiers.
//! \details The save function succeeds if the identifier meets one of the following requirements:
//! - The identifier is invalid.
//! - The identifier refers to a function with a valid serialization ID (km::rtti::serialization::id).
//! \param t_object The RTTI function identifier to serialize.
//! \param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void save(serialization::archive& t_archive, function const& t_object);

//! \brief Serialization restore function for RTTI function identifiers.
//! \details The restore function succeeds if the serialized data comes from an identifier that meets one of the following requirements:
//! - The identifier is invalid.
//! - The identifier refers to a function with a valid serialization ID (km::rtti::serialization::id).
//! \param t_object The RTTI function identifier to serialize.
//! \param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void restore(serialization::archive& t_archive, function& t_object);

}
