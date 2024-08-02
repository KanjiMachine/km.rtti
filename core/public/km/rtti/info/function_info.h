//!
//! \file   km/rtti/info/function_info.h
//! \author KanjiMachine
//! \brief  Description of a function.
//!

#pragma once

// C++
#include <limits>
#include <memory>
#include <vector>

// km.common
#include <km/bit_mask.h>
#include <km/span.h>
#include <km/string_view.h>

#include "basic_info.h"
#include "extension.h"
#include "operations.h"
#include "../type.h"

namespace km::rtti::extensions
{
class token;
}

namespace km::rtti::info
{
class formal_argument_info;
}

namespace km::rtti::info
{

//! \brief Function traits.
enum class function_trait : std::size_t
{
	//! \brief No traits.
	none = 0,
	//! \brief The function is invocable (it has a valid invoke proxy).
	//! \note This trait cannot be modified via function_info::set_traits(); it's set automatically if the function info satisfies specific requirements.
	is_invocable = bit_sz(0),
	//! \brief The function is a member function (it has a valid object type).
	//! \note This trait cannot be modified via function_info::set_traits(); it's set automatically if the function info satisfies specific requirements.
	is_member = bit_sz(1),
	//! \brief The function is a constructor (it's a static member function whose return type is exactly the object type).
	//! \note This trait cannot be modified via function_info::set_traits(); it's set automatically if the function info satisfies specific requirements.
	is_constructor = bit_sz(2),
	//! \brief The function is a static member function.
	//! \note This trait can be set only on member functions.
	is_static = bit_sz(3),
	//! \brief The function is a non-static const member function.
	//! \note This trait can be set only on member functions.
	is_const = bit_sz(4),
	//! \brief The function is a non-static volatile member function.
	//! \note This trait can be set only on member functions.
	is_volatile = bit_sz(5),
	//! \brief The function is a noexcept function (it doesn't throw exceptions).
	is_noexcept = bit_sz(6),
	//! \brief The function satisfies the requirements of a conversion function (it could be either a converting constructor or a conversion operator).
	//! \note In order for the function to be recognized as a conversion function, the trait 'should_be_converter' must be set as well.
	//! This trait cannot be modified via function_info::set_traits(); it's set automatically if the function info satisfies specific requirements.
	can_be_converter = bit_sz(7),
	//! \brief The function should be treated as a conversion function (either a converting constructor or a conversion operator) if it qualifies for being one.
	//! \note In order for the function to be recognized as a conversion function, the trait 'can_be_converter' must be set as well.
	//! This trait can be set only on member functions.
	should_be_converter = bit_sz(8)
};
KM_DEFINE_BIT_MASK_TYPE(function_traits, (function_trait))

//! \brief Low-level class describing a function in the RTTI system.
//! \details Functions can be either global or (static and non-static) member of a class.
//! The getters provide direct access to the class members, in order to be equivalent to a direct member access.
class function_info : public basic_info
{
	friend class formal_argument_info;

public:
	struct formal_argument_data : extension<std::unique_ptr<formal_argument_info>> {};

public:
	//! \brief Create a global function info.
	KM_RTTI_API function_info();

	//! \brief Create a member function info.
	//! \details The new info is not added automatically to the object type's info object; you must call 'type_info::add_functions()' later.
	//! \param t_object_type The owning object's type.
	KM_RTTI_API explicit function_info(type t_object_type);

	KM_RTTI_API ~function_info();

	//! \brief Get the type owning this function.
	//! \return The object's type for member functions; an invalid type for global functions.
	type const& get_object_type() const noexcept { return m_object_type; }

	//! \brief Get the function's traits.
	//! \return The function's traits.
	function_traits const& get_traits() const noexcept { return m_traits; }

	//! \brief Set the function's traits.
	//! \param t_traits The function's new traits.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_traits(function_traits t_traits) noexcept;

	//! \brief Get the function's name.
	//! \return The function's name.
	const_string_view const& get_name() const noexcept { return m_name; }

	//! \brief Set the function's name.
	//! \note Names are not required to be unique, not even for member functions.
	//! \param t_name The function's new name.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_name(const_string_view t_name) noexcept;

	//! \brief Get the function's return value type.
	//! \return The function's return value type.
	cvr_type const& get_return_type() const noexcept { return m_return_type; }

	//! \brief Set the function's return value type.
	//! \param t_return_type The function's new return value type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_return_type(cvr_type t_return_type) noexcept;

	//! \brief Get the function's formal arguments.
	//! \return A vector containing this function's formal arguments.
	std::vector<formal_argument_data> const& get_formal_arguments() const noexcept { return m_formal_arguments; }

	//! \brief Add formal arguments to this type.
	//! \details On success, the formal argument pointers will be moved into the formal arguments vector, so they won't be valid anymore; on failure, the pointers will be left untouched.
	//! \param t_formal_arguments A span containing the formal arguments to add.
	//! \param t_token The extension token that owns the new formal arguments.
	//! \param t_begin_index Where to insert the new formal arguments; if the value exceeds the current formal arguments count then the formal arguments will be added at the end.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool add_formal_arguments(span<std::unique_ptr<formal_argument_info>> t_formal_arguments, extensions::token const* t_token = nullptr, std::size_t t_begin_index = std::numeric_limits<std::size_t>::max());

	//! \brief Remove formal arguments from this function.
	//! \param t_begin_index Low end of the range of formal arguments to remove.
	//! \param t_count How many formal arguments to remove.
	//! \return true if at least one formal argument has been removed; false otherwise.
	KM_RTTI_API bool remove_formal_arguments(std::size_t t_begin_index = 0, std::size_t t_count = std::numeric_limits<std::size_t>::max());

	//! \brief Get the proxy that invokes the function.
	//! \return The invocation proxy.
	operations::function_invoke const& get_invoke_proxy() const noexcept { return m_invoke_proxy; }

	//! \brief Set the proxy that invokes the function.
	//! \return The new invocation proxy.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_invoke_proxy(operations::function_invoke t_invoke_proxy) noexcept;

private:
	void _update_automatic_traits() noexcept;
	void on_token_removed(extensions::token const* t_token);

private:
	type m_object_type;
	function_traits m_traits;
	const_string_view m_name;
	cvr_type m_return_type;
	std::vector<formal_argument_data> m_formal_arguments;
	operations::function_invoke m_invoke_proxy;
};

}
