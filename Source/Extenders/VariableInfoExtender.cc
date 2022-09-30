//!
//! @file   VariableInfoExtender.cc
//! @author KanjiMachine
//! @brief  VariableInfo extension mechanism.
//!

#include "VariableInfoExtender.h"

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
