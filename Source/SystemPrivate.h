//!
//! @file   SystemPrivate.h
//! @author KanjiMachine
//! @brief  Private include that contains some RTTI implementation details.
//!

#pragma once

namespace km::rtti
{
class Registry;
}

namespace km::rtti::detail
{
inline Registry* s_pGlobalRegistry = nullptr;
}
