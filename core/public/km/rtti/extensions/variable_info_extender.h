//!
//! @file   km/rtti/extensions/variable_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for variables.
//!

#pragma once

#include "info_extender.h"

namespace km::rtti::info
{
class variable_info;
}

namespace km::rtti::extensions
{

//! @brief Extender for variables.
class variable_info_extender : protected info_extender
{
public:
	//! @brief Create an invalid variable info extender.
	KM_RTTI_API variable_info_extender();

	//! @brief Create a variable info extender.
	//! @param t_token The token associated to the extensions added by this extender.
	//! @param t_info The variable info object to extend.
	KM_RTTI_API explicit variable_info_extender(token const* t_token, info::variable_info* t_info);

	KM_RTTI_API variable_info_extender(variable_info_extender const&);
	KM_RTTI_API variable_info_extender(variable_info_extender&&) noexcept;
	KM_RTTI_API ~variable_info_extender();

	using info_extender::is_valid;
	using info_extender::add_data;
	using info_extender::add_custom_data;
	using info_extender::operator bool;

	KM_RTTI_API variable_info_extender& operator=(variable_info_extender const&);
	KM_RTTI_API variable_info_extender& operator=(variable_info_extender&&) noexcept;

protected:
	info::variable_info& get_info() const { return static_cast<info::variable_info&>(info_extender::get_info()); }
};

}
