//!
//! @file   km/rtti/extenders/variable_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for variables.
//!

#pragma once

#include "info_extender.h"

namespace km::rtti::info
{
class variable_info;
}

namespace km::rtti::extenders
{

//! @brief Extender for variables.
class KM_RTTI_API variable_info_extender : public info_extender
{
public:
	//! @brief Create a variable extender.
	//! @param t_info The variable info object to extend.
	//! @param t_owner The extender that will own the changes introduced by this extender; if nullptr, then this extender will own the changes.
	explicit variable_info_extender(info::variable_info* t_info, info_extender const* t_owner = nullptr);

	variable_info_extender(variable_info_extender const&) = delete;
	variable_info_extender(variable_info_extender&&) = delete;
	virtual ~variable_info_extender();

	variable_info_extender& operator=(variable_info_extender const&) = delete;
	variable_info_extender& operator=(variable_info_extender&&) = delete;

protected:
	info::variable_info* get_info() const { return static_cast<info::variable_info*>(info_extender::get_info()); }
};

}
