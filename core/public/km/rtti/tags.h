//!
//! \file   km/rtti/tags.h
//! \author KanjiMachine
//! \brief  Special tag types used in some overloaded methods to distinguish the operation they perform.
//!

#pragma once

namespace km::rtti
{

//! \brief Inline namespace containing RTTI tag types and constants.
inline namespace tags
{

//! \brief Tag type that selects default initialization.
struct default_initialization_tag {};

//! \brief Tag type that selects value initialization.
struct value_initialization_tag {};

//! \brief Tag type that selects copy initialization.
struct copy_initialization_tag {};

//! \brief Tag type that selects move initialization.
struct move_initialization_tag {};

//! \brief Tag type that selects initialization through a reflected custom constructor.
struct custom_initialization_tag {};

//! \brief Tag type that selects the creation of a non-const non-volatile reference.
struct reference_initialization_tag {};

//! \brief Tag type that selects the creation of a const non-volatile reference.
struct const_reference_initialization_tag {};

//! \brief Tag type that selects the creation of a non-const volatile reference.
struct volatile_reference_initialization_tag {};

//! \brief Tag type that selects the creation of a const volatile reference.
struct const_volatile_reference_initialization_tag {};

//! \brief Tag type that selects no initialization at all.
struct no_initialization_tag {};

// Tag constants

//! \brief Tag constant for default initialization.
inline constexpr default_initialization_tag default_initialization;

//! \brief Tag constant for value initialization.
inline constexpr value_initialization_tag value_initialization;

//! \brief Tag constant for copy initialization.
inline constexpr copy_initialization_tag copy_initialization;

//! \brief Tag constant for move initialization.
inline constexpr move_initialization_tag move_initialization;

//! \brief Tag constant for custom initialization.
inline constexpr custom_initialization_tag custom_initialization;

//! \brief Tag constant for non-const non-volatile reference initialization.
inline constexpr reference_initialization_tag reference_initialization;

//! \brief Tag constant for const non-volatile reference initialization.
inline constexpr const_reference_initialization_tag const_reference_initialization;

//! \brief Tag constant for non-const volatile reference initialization.
inline constexpr volatile_reference_initialization_tag volatile_reference_initialization;

//! \brief Tag constant for const volatile reference initialization.
inline constexpr const_volatile_reference_initialization_tag const_volatile_reference_initialization;

//! \brief Tag constant for no initialization.
inline constexpr no_initialization_tag no_initialization;

}

}
