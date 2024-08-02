//!
//! \file   km/rtti/serialization/interface.h
//! \author KanjiMachine
//! \brief  Serialization of RTTI interfaces.
//!

#pragma once

// km.rtti
#include <km/rtti/interface.h>

namespace km::serialization
{
class archive;
}

namespace km::rtti
{

//! \brief Serialization save function for RTTI interfaces.
//! \details This function serializes RTTI interfaces in the same way as RTTI objects.
//! Output serialization fails (with a serialization exception) if:
//! - The interface is non-empty, and its actual content is either a reference or it's volatile-qualified.
//! - The interface is non-empty, and its actual type is not serializable (the actual value type doesn't have a valid serialization ID).
//! - The interface is non-empty, and its actual value is not serializable (the actual value type doesn't have a valid serialization proxy).
//! \param t_object The RTTI interface to serialize.
//! \param t_archive The serialization archive.
template<typename T>
void save(serialization::archive& t_archive, interface<T> const& t_object);

//! \brief Serialization restore function for RTTI interfaces.
//! \details This function serializes RTTI interfaces in the same way as RTTI objects.
//! Input serialization fails (with a serialization exception) if:
//! - The interface's actual content type cannot be restored.
//! - The restored interface's actual content type is valid, but not default-constructible.
//! - The restored interface's actual content type is a reference or it's volatile-qualified.
//! - The restored interface's actual value is not serializable (the actual value type doesn't have a valid serialization proxy) or it cannot be restored.
//! \param t_object The RTTI interface to serialize.
//! \param t_archive The serialization archive.
template<typename T>
void restore(serialization::archive& t_archive, interface<T>& t_object);

namespace serialization
{

using namespace km::serialization;

//! \brief Create a decorator object that serializes only the value of an RTTI interface (its identity is preserved).
//! \details This function serializes RTTI interfaces in the same way as RTTI objects.
//! Serialization of the RTTI interfaces's value fails if:
//! - The interface's actual content is volatile-qualified.
//! - (Input only) The interface's actual content is const-qualified.
//! - The interface's actual content is not serializable (the actual content type doesn't have a valid serialization proxy) or it fails serialization.
//! \param t_object The RTTI interface to serialize.
//! \return A decorator of implementation-defined type that serializes only the interface's actual content.
template<typename T>
auto content_only(interface<T> const& t_object) noexcept;

}

}

#include "interface.inl"
