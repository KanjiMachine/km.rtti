//!
//! @file   extenders/variable_info_extender.cc
//! @author KanjiMachine
//! @brief  Extender for variables.
//!

#include "extenders/variable_info_extender.h"

#include "info/variable_info.h"

namespace km::rtti::extenders
{
VariableInfoExtender::VariableInfoExtender(info::VariableInfo* t_pInfo, InfoExtender const* t_pOwner) :
	InfoExtender(t_pInfo, t_pOwner)
{
}

VariableInfoExtender::~VariableInfoExtender()
{
}
}
