//!
//! @file   km/rtti/info/variable_info.h
//! @author KanjiMachine
//! @brief  Description of a variable.
//!

#pragma once

// km.common
#include <km/bit_mask.h>

#include "basic_info.h"
#include "operations.h"
#include "../type.h"

namespace km::rtti::info
{

//! @brief Variable traits.
enum class variable_trait : std::size_t
{
	//! @brief No traits.
	none = 0,
	//! @brief The variable is a static member variable.
	is_static = bit_sz(0)
};
KM_DEFINE_BIT_MASK_TYPE(variable_traits, variable_trait)

//! @brief Low-level class describing a variable in the RTTI system.
//! Variables can be either global or (static and non-static) member of a class.
//! The getters provide direct access to the class members, in order to be equivalent to a direct member access.
class KM_RTTI_API variable_info : public basic_info
{
public:
	//! @brief Create a global variable info.
	variable_info();

	//! @brief Create a member variable info.
	//! The member variable must be added explicitly with type_info::add_variables().
	//! @param t_object_type The owning object's type.
	explicit variable_info(type t_object_type);

	variable_info(variable_info const&) = delete;
	variable_info(variable_info&&) = delete;
	virtual ~variable_info();

	//! @brief Get the type owning this variable.
	//! @return The object's type for member variables; an invalid type for global variables.
	type const& get_object_type() const { return m_object_type; }

	//! @brief Get the variable's traits.
	//! @return The variable's traits.
	variable_traits const& get_traits() const { return m_traits; }

	//! @brief Set the variable's traits.
	//! @param t_traits The variable's new traits.
	//! @return true on success; false otherwise.
	bool set_traits(variable_traits t_traits);

	//! @brief Get the variable's name.
	//! @return The variable's name.
	std::string_view const& get_name() const { return m_name; }

	//! @brief Set the variable's name.
	//! Names are not required to be unique, not even for member variables.
	//! @param t_name The variable's new name.
	//! @return true on success; false otherwise.
	bool set_name(std::string_view t_name);

	//! @brief Get the variable's type.
	//! @return The variable's type, including cvr-qualifiers.
	cvr_type const& get_type() const { return m_type; }

	//! @brief Set the variable's type.
	//! @param t_type The variable's new type.
	//! @return true on success; false otherwise.
	bool set_type(cvr_type t_type);

	//! @brief Get the proxy function that accesses the variable.
	//! @return A pointer to the access proxy function; nullptr if this variable has no access proxy function.
	operations::variable_access const& get_access_proxy() const { return m_access_proxy; }

	//! @brief Set the proxy function that accesses the variable.
	//! @param t_access_proxy Pointer to the new access proxy function.
	//! @return true on success; false otherwise.
	bool set_access_proxy(operations::variable_access t_access_proxy);

	// basic_info
	virtual info_category get_info_category() const override final { return info_category::variable; }
	// ~basic_info

	variable_info& operator=(variable_info const&) = delete;
	variable_info& operator=(variable_info&&) = delete;

private:
	type m_object_type;
	variable_traits m_traits;
	std::string_view m_name;
	cvr_type m_type;
	operations::variable_access m_access_proxy;
};

}
