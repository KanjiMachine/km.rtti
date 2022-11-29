//!
//! @file   Extenders/VariableInfoExtender.cc
//! @author KanjiMachine
//! @brief  Extender for variables.
//!

#include "Extenders/VariableInfoExtender.h"

#include "Info/VariableInfo.h"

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
