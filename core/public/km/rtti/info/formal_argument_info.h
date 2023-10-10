//!
//! @file   km/rtti/info/formal_argument_info.h
//! @author KanjiMachine
//! @brief  Description of a function's formal argument.
//!

#pragma once

// C++
#include <memory>
#include <string_view>

#include "basic_info.h"
#include "../type.h"

namespace km::rtti
{
class object;
}

namespace km::rtti::extenders
{
class info_extender;
}

namespace km::rtti::info
{
class function_info;
}

namespace km::rtti::info
{

//! @brief Low-level class describing a function's formal argument in the RTTI system.
class KM_RTTI_API formal_argument_info : public basic_info
{
public:
	formal_argument_info();
	formal_argument_info(formal_argument_info const&) = delete;
	formal_argument_info(formal_argument_info&&) = delete;
	~formal_argument_info();

	//! @brief Get the formal argument's type.
	//! @return The formal argument's type.
	cvr_type get_type() const { return m_type; }

	//! @brief Get the formal argument's type.
	//! @param t_type The formal argument's new type.
	//! @return true on success; false otherwise.
	bool set_type(cvr_type t_type);

	//! @brief Get the formal argument's name.
	//! @return The formal argument's name.
	std::string_view const& get_name() const { return m_name; }

	//! @brief Get the formal argument's name.
	//! Names are not required to be unique.
	//! @param t_name The formal argument's new name.
	//! @return true on success; false otherwise.
	bool set_name(std::string_view t_name);

	//! @brief Get the formal argument's default value.
	//! @return The formal argument's default value.
	object const& get_default_value() const { return *m_default_value.data.get(); }

	//! @brief Set the formal argument's default value.
	//! On failure, the default value is not modified.
	//! @param t_default_value The formal argument's new default value.
	//! @param t_owner The extender that owns the info; nullptr if it's not owned by an extender.
	//! @return true on success; false otherwise.
	bool set_default_value(object&& t_default_value, extenders::info_extender const* t_owner = nullptr);

	//! @brief Clear the formal argument's default value.
	void clear_default_value();

	formal_argument_info& operator=(formal_argument_info const&) = delete;
	formal_argument_info& operator=(formal_argument_info&&) = delete;

private:
	void on_type_removed(type t_type);
	void on_extender_removed(extenders::info_extender const& t_extender);

private:
	cvr_type m_type;
	std::string_view m_name;
	owned_data<std::unique_ptr<object>> m_default_value;
};

}
