//!
//! @file   km/rtti/extenders/formal_argument_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for formal arguments.
//!

#pragma once

// C++
#include <type_traits>
#include <utility>

#include "info_extender.h"

namespace km::rtti
{
class object;
}

namespace km::rtti::info
{
class formal_argument_info;
}

namespace km::rtti::extenders
{

//! @brief Extender for formal arguments.
class KM_RTTI_API formal_argument_info_extender : public info_extender
{
public:
	//! @brief create a formal argument extender.
	//! @param t_info The formal argument info object to extend.
	//! @param t_owner The extender that will own the changes introduced by this extender; if nullptr, then this extender will own the changes.
	explicit formal_argument_info_extender(info::formal_argument_info* t_info, info_extender const* t_owner = nullptr);

	formal_argument_info_extender(formal_argument_info_extender const&) = delete;
	formal_argument_info_extender(formal_argument_info_extender&&) = delete;
	virtual ~formal_argument_info_extender();

	//! @brief Set the name of the formal argument.
	//! @param t_name The name of the formal argument.
	//! @return true on success; false otherwise.
	bool set_name(std::string_view t_name);

	//! @brief Set the default value for the formal argument.
	//! @param t_default_value An object containing the default value for the formal argument.
	//! @return true on success; false otherwise.
	bool set_default_value(object&& t_default_value);

	//! @brief Set the default value for the formal argument.
	//! The value will be constructed in place.
	//! @tparam T The actual type of the argument's default value.
	//! @param t_args The arguments forwarded to the default value's constructor.
	//! @return true on success; false otherwise.
	template<typename T, typename ...Args>
	bool set_default_value(std::in_place_type_t<T>, Args&& ...t_args);

	formal_argument_info_extender& operator=(formal_argument_info_extender const&) = delete;
	formal_argument_info_extender& operator=(formal_argument_info_extender&&) = delete;

protected:
	info::formal_argument_info* get_info() const { return static_cast<info::formal_argument_info*>(info_extender::get_info()); }
};

}

#include "formal_argument_info_extender.inl"
