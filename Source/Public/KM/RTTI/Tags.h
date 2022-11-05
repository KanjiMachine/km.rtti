//!
//! @file   KM/RTTI/Tags.h
//! @author KanjiMachine
//! @brief  Special tag types used in some overloaded methods to distinguish the operation they perform.
//!

#pragma once

namespace km::rtti
{
// Tag types

//! @brief Tag type that selects default initialization when creating an object of a given type.
struct DefaultConstructTag {};

//! @brief Tag type that selects value initialization when creating an object of a given type.
struct ValueConstructTag {};

//! @brief Tag type that selects copy initialization when creating an object of a given type.
struct CopyConstructTag {};

//! @brief Tag type that selects move initialization when creating an object of a given type.
struct MoveConstructTag {};

//! @brief Tag type that selects a custom constructor when creating an object of a given type.
struct CustomConstructTag {};

//! @brief Tag type that selects the creation of a non-const non-volatile reference to an object of a given type.
struct ReferenceConstructTag {};

//! @brief Tag type that selects the creation of a const non-volatile reference to an object of a given type.
struct ConstReferenceConstructTag {};

//! @brief Tag type that selects the creation of a non-const volatile reference to an object of a given type.
struct VolatileReferenceConstructTag {};

//! @brief Tag type that selects the creation of a const volatile reference to an object of a given type.
struct ConstVolatileReferenceConstructTag {};

//! @brief Tag type that selects no initialization when creating an object of a given type.
struct UninitializedConstructTag {};

// Tag constants

//! @brief Tag constant for default initialization.
inline constexpr DefaultConstructTag kDefaultConstruct;

//! @brief Tag constant for value initialization.
inline constexpr ValueConstructTag kValueConstruct;

//! @brief Tag constant for copy initialization.
inline constexpr CopyConstructTag kCopyConstruct;

//! @brief Tag constant for move initialization.
inline constexpr MoveConstructTag kMoveConstruct;

//! @brief Tag constant for custom initialization.
inline constexpr CustomConstructTag kCustomConstruct;

//! @brief Tag constant for non-const non-volatile reference creation.
inline constexpr ReferenceConstructTag kReferenceConstruct;

//! @brief Tag constant for const non-volatile reference creation.
inline constexpr ConstReferenceConstructTag kConstReferenceConstruct;

//! @brief Tag constant for non-const volatile reference creation.
inline constexpr VolatileReferenceConstructTag kVolatileReferenceConstruct;

//! @brief Tag constant for const volatile reference creation.
inline constexpr ConstVolatileReferenceConstructTag kConstVolatileReferenceConstruct;

//! @brief Tag constant for no initialization.
inline constexpr UninitializedConstructTag kUninitializedConstruct;
}
