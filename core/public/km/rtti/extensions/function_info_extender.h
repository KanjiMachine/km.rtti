//!
//! \file   km/rtti/extensions/function_info_extender.h
//! \author KanjiMachine
//! \brief  Extender for functions.
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/string_view.h>

#include "info_extender.h"

namespace km::rtti::info
{
class function_info;
}

namespace km::rtti::extensions
{
class formal_argument_info_extender;
}

namespace km::rtti::extensions
{

//! \brief Extender for functions.
class function_info_extender : protected info_extender
{
public:
	//! \brief Create a function info extender.
	//! \param t_token The token that the extender will use.
	//! \param t_info The function info object to extend.
	KM_RTTI_API explicit function_info_extender(token const& t_token, info::function_info* t_info);

	KM_RTTI_API function_info_extender(function_info_extender const&);
	KM_RTTI_API function_info_extender(function_info_extender&&) noexcept;
	KM_RTTI_API ~function_info_extender();

	//! \brief Mark the function as a converter function.
	//! \details If the function is a converting constructor or a conversion operator then it can be used when performing type conversions with object::convert().
	//! \return true on succes; false otherwise.
	KM_RTTI_API bool mark_as_converter();

	//! \brief Get the next formal argument.
	//! \return An extender object for the formal argument on success; an invalid extender otherwise.
	KM_RTTI_API formal_argument_info_extender get_next_formal_argument();

	//! \brief Get the next formal argument and set its name at the same time.
	//! \param t_name The name to assign to the formal argument.
	//! \return An extender object for the formal argument on success; an invalid extender otherwise.
	KM_RTTI_API formal_argument_info_extender get_next_formal_argument(const_string_view t_name);

	using info_extender::is_valid;
	using info_extender::add_data;
	using info_extender::add_custom_data;
	using info_extender::operator bool;

	KM_RTTI_API function_info_extender& operator=(function_info_extender const&);
	KM_RTTI_API function_info_extender& operator=(function_info_extender&&) noexcept;

protected:
	info::function_info& get_info() const { return static_cast<info::function_info&>(info_extender::get_info()); }
	KM_RTTI_API info::formal_argument_info* get_next_formal_argument_info();

private:
	std::size_t m_next_formal_argument_counter;
};

}
