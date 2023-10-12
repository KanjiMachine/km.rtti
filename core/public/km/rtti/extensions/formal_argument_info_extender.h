//!
//! @file   km/rtti/extensions/formal_argument_info_extender.h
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

namespace km::rtti::extensions
{

//! @brief Extender for formal arguments.
class formal_argument_info_extender : protected info_extender
{
public:
	//! @brief Create an invalid formal argument info extender.
	KM_RTTI_API formal_argument_info_extender();

	//! @brief Create a formal argument info extender.
	//! @param t_token The token associated to the extensions added by this extender.
	//! @param t_info The formal argument info object to extend.
	KM_RTTI_API explicit formal_argument_info_extender(token const* t_token, info::formal_argument_info* t_info);

	KM_RTTI_API formal_argument_info_extender(formal_argument_info_extender const&);
	KM_RTTI_API formal_argument_info_extender(formal_argument_info_extender&&) noexcept;
	KM_RTTI_API ~formal_argument_info_extender();

	//! @brief Set the name of the formal argument.
	//! @param t_name The name of the formal argument.
	//! @return true on success; false otherwise.
	KM_RTTI_API bool set_name(std::string_view t_name);

	//! @brief Set the default value for the formal argument.
	//! @param t_default_value An object containing the default value for the formal argument.
	//! @return true on success; false otherwise.
	KM_RTTI_API bool set_default_value(object&& t_default_value);

	//! @brief Set the default value for the formal argument.
	//! The value will be constructed in place.
	//! @tparam T The actual type of the argument's default value.
	//! @param t_args The arguments forwarded to the default value's constructor.
	//! @return true on success; false otherwise.
	template<typename T, typename ...Args>
	bool set_default_value(std::in_place_type_t<T>, Args&& ...t_args);

	using info_extender::is_valid;
	using info_extender::add_data;
	using info_extender::add_custom_data;
	using info_extender::operator bool;

	KM_RTTI_API formal_argument_info_extender& operator=(formal_argument_info_extender const&);
	KM_RTTI_API formal_argument_info_extender& operator=(formal_argument_info_extender&&) noexcept;

protected:
	info::formal_argument_info& get_info() const { return static_cast<info::formal_argument_info&>(info_extender::get_info()); }
};

}

#include "formal_argument_info_extender.inl"
