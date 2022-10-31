//!
//! @file   Extenders/VariableInfoExtender.cc
//! @author KanjiMachine
//! @brief  VariableInfo extension mechanism.
//!

#include "Extenders/VariableInfoExtender.h"

#include "Info/VariableInfo.h"

namespace km::rtti::extenders
{
VariableInfoExtender::VariableInfoExtender(info::VariableInfo* t_pInfo) :
  InfoExtender(t_pInfo)
{
}

VariableInfoExtender::~VariableInfoExtender()
{
}
}
