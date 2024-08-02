//!
//! \file   km/rtti/info/formal_argument_info.h
//! \author KanjiMachine
//! \brief  Description of a function's formal argument.
//!

#pragma once

// C++
#include <memory>

// km.common
#include <km/string_view.h>

#include "basic_info.h"
#include "extension.h"
#include "../function.h"
#include "../type.h"

namespace km::rtti
{
class object;
}

namespace km::rtti::extensions
{
class token;
}

namespace km::rtti::info
{
class function_info;
}

namespace km::rtti::info
{

//! \brief Low-level class describing a function formal argument in the RTTI system.
class formal_argument_info : public basic_info
{
public:
	//! \brief Create a formal argument info.
	//! \details The new info is not added automatically to the owner function's info object; you must call 'function_info::add_formal_argumentss()' later.
	//! \param t_function The function that owns this formal argument.
	KM_RTTI_API explicit formal_argument_info(function t_function);

	KM_RTTI_API ~formal_argument_info();

	//! \brief Get the function owning this formal argument.
	//! \return The function that owns this formal argument.
	function const& get_function() const noexcept { return m_function; }

	//! \brief Get the formal argument's type.
	//! \return The formal argument's type.
	cvr_type const& get_type() const noexcept { return m_type; }

	//! \brief Get the formal argument's type.
	//! \param t_type The formal argument's new type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_type(cvr_type t_type);

	//! \brief Get the formal argument's name.
	//! \return The formal argument's name.
	const_string_view const& get_name() const noexcept { return m_name; }

	//! \brief Get the formal argument's name.
	//! \note Names are not required to be unique.
	//! \param t_name The formal argument's new name.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_name(const_string_view t_name) noexcept;

	//! \brief Get the formal argument's default value.
	//! \return The formal argument's default value.
	object const& get_default_value() const noexcept { return *m_default_value.data.get(); }

	//! \brief Set the formal argument's default value.
	//! \details On failure, the default value is not modified.
	//! \param t_default_value The formal argument's new default value.
	//! \param t_token The extension token that owns the default value.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_default_value(object&& t_default_value, extensions::token const* t_token = nullptr);

	//! \brief Clear the formal argument's default value.
	KM_RTTI_API void clear_default_value() noexcept;

private:
	void _update_function_traits() noexcept;
	void on_type_removed(type t_type) noexcept;
	void on_token_removed(extensions::token const* t_token) noexcept;

private:
	function m_function;
	cvr_type m_type;
	const_string_view m_name;
	extension<std::unique_ptr<object>> m_default_value;
};

}
