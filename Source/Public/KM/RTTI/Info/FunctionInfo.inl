//!
//! @file   KM/RTTI/Info/FunctionInfo.inl
//! @author KanjiMachine
//! @brief  Description of a function.
//!

#pragma once

#include "FunctionInfo.h"

namespace km::rtti::info
{
template<typename F>
bool FunctionInfo::ForEachFormalArgument(F&& t_fnFunctor) const
{
	for (auto const& pFormalArgument : m_formalArguments)
	{
		// Interrupt the traversal also on invalid pointers (which should not happen).
		if ((pFormalArgument == nullptr) || !t_fnFunctor(*pFormalArgument))
		{
			return false;
		}
	}

	return true;
}
}
