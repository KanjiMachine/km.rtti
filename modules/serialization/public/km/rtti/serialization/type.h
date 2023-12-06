//!
//! @file   km/rtti/serialization/type.h
//! @author KanjiMachine
//! @brief  Serialization of RTTI type identifiers.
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

//! @brief Serialization save function for RTTI type identifiers.
//! Only RTTI types with a valid serialization ID can be serialized.
//! @param t_object The RTTI type identifier to serialize.
//! @param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void save(serialization::archive& t_archive, type const& t_object);

//! @brief Serialization restore function for RTTI type identifiers.
//! Only RTTI types with a valid serialization ID can be serialized.
//! @param t_object The RTTI type identifier to serialize.
//! @param t_archive The serialization archive.
KM_RTTI_SERIALIZATION_API void restore(serialization::archive& t_archive, type& t_object);

}
