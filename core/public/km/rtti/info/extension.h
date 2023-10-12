//!
//! @file   km/rtti/info/extension.h
//! @author KanjiMachine
//! @brief  Info object extension.
//!

#pragma once

namespace km::rtti::extenders
{
class token;
}

namespace km::rtti::info
{

//! @brief Info object extension.
//! @tparam T The extension's data type.
template<typename T>
struct extension
{
	//! @brief The extension's data.
	T data;
	//! @brief The token that owns this extension.
	//! If nullptr, then no token owns the extension.
	extenders::token const* owner;
};

}
