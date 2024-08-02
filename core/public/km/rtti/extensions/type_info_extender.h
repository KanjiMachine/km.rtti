//!
//! \file   km/rtti/extensions/type_info_extender.h
//! \author KanjiMachine
//! \brief  Extender for types.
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

namespace km::rtti::extensions
{
class function_info_extender;
class variable_info_extender;
}

namespace km::rtti::extensions
{

//! \brief Extender for types.
class type_info_extender : protected info_extender
{
public:
	//! \brief Create a type info extender.
	//! \param t_token The token that the extender will use.
	//! \param t_info The type info object to extend.
	KM_RTTI_API explicit type_info_extender(token const& t_token, info::type_info* t_info);

	KM_RTTI_API type_info_extender(type_info_extender const&);
	KM_RTTI_API type_info_extender(type_info_extender&&) noexcept;
	KM_RTTI_API ~type_info_extender();

	//! \brief Disable use of RTTI object's local storage for this type, even if it fits the requirements for it.
	//! \details This trait is almost never needed, but when it's used, it's almost 100% together with a custom allocator/deallocator for the type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool dont_use_object_local_storage();

	//! \brief Specify the function that provides enumerators properties for this enum type.
	//! \param t_enumerator_properties_function The new enumerators properties function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_enumerators_properties_function(operations::enumerator_properties t_enumerator_properties_function);

	//! \brief Set the base classes for this class type.
	//! \param t_base_classes Span of base class info.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_base_classes(span<info::base_class_info const> t_base_classes);

	//! \brief Add a member variable for this class type.
	//! \details This extender will own the changes introduced by the result extender.
	//! \return An extender for the new variable on success; an invalid extender otherwise.
	KM_RTTI_API variable_info_extender add_variable(std::unique_ptr<info::variable_info> t_info);

	//! \brief Add a member function for this type.
	//! \details This extender will own the changes introduced by the result extender.
	//! \return An extender for the new function on success; an invalid extender otherwise.
	KM_RTTI_API function_info_extender add_function(std::unique_ptr<info::function_info> t_info);

	//! \brief Get an extender for an existing variable.
	//! \details This extender will own the changes introduced by the result extender.
	//! \return A valid extender for the variable on success; an invalid extender otherwise.
	KM_RTTI_API variable_info_extender get_variable(std::size_t t_index);

	//! \brief Get an extender for an existing function.
	//! \details This extender will own the changes introduced by the result extender.
	//! \return A valid extender for the function on success; an invalid extender otherwise.
	KM_RTTI_API function_info_extender get_function(std::size_t t_index);

	using info_extender::is_valid;
	using info_extender::add_data;
	using info_extender::add_custom_data;
	using info_extender::operator bool;

	KM_RTTI_API type_info_extender& operator=(type_info_extender const&);
	KM_RTTI_API type_info_extender& operator=(type_info_extender&&) noexcept;

protected:
	info::type_info& get_info() const { return static_cast<info::type_info&>(info_extender::get_info()); }
	KM_RTTI_API info::variable_info* add_variable_info(std::unique_ptr<info::variable_info> t_info);
	KM_RTTI_API info::function_info* add_function_info(std::unique_ptr<info::function_info> t_info);
};

}
