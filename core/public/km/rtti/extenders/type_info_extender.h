//!
//! @file   km/rtti/extenders/type_info_extender.h
//! @author KanjiMachine
//! @brief  Extender for types.
//!

#pragma once

// km.common
#include <km/span.h>

#include "info_extender.h"
#include "../info/function_info.h"
#include "../info/operations.h"
#include "../info/variable_info.h"

namespace km::rtti::info
{
class type_info;
struct base_class_info;
}

namespace km::rtti::extenders
{
class function_info_extender;
class variable_info_extender;
}

namespace km::rtti::extenders
{

//! @brief Extender for types.
class KM_RTTI_API type_info_extender : public info_extender
{
public:
	//! @brief Create a type extender.
	//! @param t_info The type info object to extend.
	//! @param t_owner The extender that will own the changes introduced by this extender; if nullptr, then this extender will own the changes.
	explicit type_info_extender(info::type_info* t_info, info_extender const* t_owner = nullptr);

	type_info_extender(type_info_extender const&) = delete;
	type_info_extender(type_info_extender&&) = delete;
	virtual ~type_info_extender();

	//! @brief Specify the function that provides enumerators properties for this enum type.
	//! @param t_enumerator_properties_function The new enumerators properties function.
	//! @return true on success; false otherwise.
	bool set_enumerators_properties_function(operations::enumerator_properties t_enumerator_properties_function);

	//! @brief Set the base classes for this class type.
	//! @param t_base_classes Span of base class info.
	//! @return true on success; false otherwise.
	bool set_base_classes(span<info::base_class_info const> t_base_classes);

	//! @brief Add a member variable for this class type.
	//! This extender will own the changes introduced by the result extender.
	//! @return An extender for the new variable on success; an invalid extender otherwise.
	variable_info_extender add_variable(std::unique_ptr<info::variable_info> t_info);

	//! @brief Add a member function for this type.
	//! This extender will own the changes introduced by the result extender.
	//! @return An extender for the new function on success; an invalid extender otherwise.
	function_info_extender add_function(std::unique_ptr<info::function_info> t_info);

	//! @brief Get an extender for an existing variable.
	//! This extender will own the changes introduced by the result extender.
	//! @return A valid extender for the variable on success; an invalid extender otherwise.
	variable_info_extender get_variable(std::size_t t_index);

	//! @brief Get an extender for an existing function.
	//! This extender will own the changes introduced by the result extender.
	//! @return A valid extender for the function on success; an invalid extender otherwise.
	function_info_extender get_function(std::size_t t_index);

	type_info_extender& operator=(type_info_extender const&) = delete;
	type_info_extender& operator=(type_info_extender&&) = delete;

protected:
	info::type_info* get_type_info() const { return static_cast<info::type_info*>(info_extender::get_info()); }
	info::variable_info* add_variable_info(std::unique_ptr<info::variable_info> t_info);
	info::function_info* add_function_info(std::unique_ptr<info::function_info> t_info);
};

}
