//!
//! @file   km/rtti/extenders/function_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for functions.
//!

#pragma once

// C++
#include <cstddef>
#include <string_view>

#include "info_extender.h"

namespace km::rtti::info
{
class function_info;
}

namespace km::rtti::extenders
{
class formal_argument_info_extender;
}

namespace km::rtti::extenders
{

//! @brief Extender for functions.
class KM_RTTI_API function_info_extender : public info_extender
{
public:
	//! @brief Create a function extender.
	//! @param t_info The function info object to extend.
	//! @param t_owner The extender that will own the changes introduced by this extender; if nullptr, then this extender will own the changes.
	explicit function_info_extender(info::function_info* t_info, info_extender const* t_owner = nullptr);

	function_info_extender(function_info_extender const&) = delete;
	function_info_extender(function_info_extender&&) = delete;
	virtual ~function_info_extender();

	//! Mark the function as a converter function.
	//! If the function is a converting constructor or a conversion operator then it can be used when performing type conversions with object::convert().
	//! @return true on succes; false otherwise.
	bool mark_as_converter();

	//! @brief Add a new formal argument.
	//! This extender will own the changes introduced by the result extender.
	//! @return An extender object for the new formal argument on success; an invalid extender otherwise.
	formal_argument_info_extender add_formal_argument();

	//! @brief Add a new formal argument and set its name at the same time.
	//! This extender will own the changes introduced by the result extender.
	//! @param t_name The name of the new formal argument.
	//! @return An extender object for the new formal argument on success; an invalid extender otherwise.
	formal_argument_info_extender add_formal_argument(std::string_view t_name);

	//! @brief Get the next formal argument.
	//! This extender will own the changes introduced by the result extender.
	//! @return An extender object for the formal argument on success; an invalid extender otherwise.
	formal_argument_info_extender get_next_formal_argument();

	//! @brief Get the next formal argument and set its name at the same time.
	//! This extender will own the changes introduced by the result extender.
	//! @param t_name The name to assign to the formal argument.
	//! @return An extender object for the formal argument on success; an invalid extender otherwise.
	formal_argument_info_extender get_next_formal_argument(std::string_view t_name);

	function_info_extender& operator=(function_info_extender const&) = delete;
	function_info_extender& operator=(function_info_extender&&) = delete;

protected:
	info::function_info* get_info() const { return static_cast<info::function_info*>(info_extender::get_info()); }
	info::formal_argument_info* add_formal_argument_info();
	info::formal_argument_info* get_next_formal_argument_info();
	void reset_formal_argument_counter();

private:
	std::size_t m_next_formal_argument_counter;
};

}
