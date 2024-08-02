//!
//! \file   km/rtti/variable.h
//! \author KanjiMachine
//! \brief  Lightweight reference to a variable info object and with a safer API.
//!

#pragma once

// C++
#include <functional>

// km.common
#include <km/hashing/functions.h>
#include <km/hashing/fnv1a.h>
#include <km/signal.h>
#include <km/string_view.h>
#include <km/uuid.h>

namespace km::rtti
{
class cvr_type;
class object;
class registry;
class type;
}

namespace km::rtti::info
{
class variable_info;
}

namespace km::rtti
{

//! \brief RTTI variable identifier.
//! \details It's a lightweight reference to the underlying variable info object, and it provides a safe, read-only API to access the information stored within.
class variable
{
public:
	//! \brief Create a variable identifier.
	//! \param t_info The variable info object that the identifier refers to.
	KM_RTTI_API variable(info::variable_info* t_info = nullptr) noexcept;

	variable(variable const&) noexcept = default;
	KM_RTTI_API variable(variable&&) noexcept;
	~variable() noexcept = default;

	//! \brief Create an invalid identifier.
	//! \return An invalid identifier.
	static variable invalid() noexcept { return variable(); }

	//! \brief Check whether this identifier is valid or not.
	//! \return true if it's valid; false otherwise.
	bool is_valid() const noexcept { return (m_info != nullptr); }

	//! \brief Check if this variable's value is accessible or not.
	//! \return true if it's accessible; false otherwise.
	KM_RTTI_API bool can_access() const noexcept;

	//! \brief Check if this variable is a global variable or not.
	//! \return true if it's a global variable; false otherwise.
	KM_RTTI_API bool is_global() const noexcept;

	//! \brief Check if this variable is a member variable or not.
	//! \return true if it's a member variable; false otherwise.
	KM_RTTI_API bool is_member() const noexcept;

	//! \brief Check if this variable is a static member variable or not.
	//! \return true if it's a static member variable; false otherwise.
	KM_RTTI_API bool is_static_member() const noexcept;

	//! \brief Check if this variable is a non-static member variable or not.
	//! \return true if it's a non-static member variable; false otherwise.
	KM_RTTI_API bool is_non_static_member() const noexcept;

	//! \brief Get this variable's name.
	//! \return This variable's name.
	KM_RTTI_API const_string_view get_name() const noexcept;

	//! \brief Get this variable's type.
	//! \return This variable's type.
	KM_RTTI_API cvr_type get_type() const noexcept;

	//! \brief Get the type of the class owning this variable.
	//! \return The owner class' type.
	KM_RTTI_API type get_object_type() const noexcept;

	//! \brief Access this global or static member variable.
	//! \details Variable access fails if:
	//! - This variable is not accessible.
	//! \return An RTTI object containing a (potentially const) reference to the variable's value on success; an empty object otherwise.
	KM_RTTI_API object access() const;

	//! \brief Access this variable.
	//! \details Variable access fails if:
	//! - This variable is not accessible.
	//! - This variable is a non-static member variable, and the 'this' argument's content is volatile-qualified.
	//! - This variable is a non-static member variable, and the 'this' argument cannot be casted to this variable's object type.
	//! \param t_object The 'this' argument, used for non-static member variable access; it can be empty in other cases.
	//! \return A (potentially cv-qualified) reference to the variable on success; an invalid object otherwise.
	KM_RTTI_API object access(object const& t_this) const;

	//! \brief Get custom data attached to this variable.
	//! \param t_uuid The UUID of the data object to retrieve.
	//! \return A const reference to the data, or an empty object if no data with the given UUID was found.
	KM_RTTI_API object get_data(km::uuid t_uuid) const;

	//! \brief Increase the usage counter of the variable info object.
	//! \warning Variable info objects with non-zero usage counter cannot be safely deleted, and an error will occur if it happens.
	//! \note This operation is thread-safe.
	KM_RTTI_API void up() const noexcept;

	//! \brief Decrease the usage counter of the variable info object.
	//! \warning Calling down() more times than up() is undefined behavior.
	//! \note This operation is thread-safe.
	KM_RTTI_API void down() const noexcept;

	//! \brief Compute the hash for this identifier object.
	//! \param t_hash The hash object to use.
	template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>* = nullptr>
	void hash(Hash& t_hash) const noexcept;

	variable& operator=(variable const&) noexcept = default;
	KM_RTTI_API variable& operator=(variable&&) noexcept;
	bool operator==(variable const& t_other) const noexcept { return m_info == t_other.m_info; }
	bool operator!=(variable const& t_other) const noexcept { return m_info != t_other.m_info; }
	bool operator<(variable const& t_other)  const noexcept { return m_info < t_other.m_info; }
	bool operator<=(variable const& t_other) const noexcept { return m_info <= t_other.m_info; }
	bool operator>(variable const& t_other)  const noexcept { return m_info > t_other.m_info; }
	bool operator>=(variable const& t_other) const noexcept { return m_info >= t_other.m_info; }
	operator bool() const noexcept { return is_valid(); }

protected:
	info::variable_info* m_info;
};

//! \brief Signal triggered when a variable is removed.
//! \param t_variable Identifier of the variable being removed.
KM_RTTI_API extern KM_GLOBAL_SIGNAL(signal_variable_removed, (variable /*t_variable*/));

template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>*>
void variable::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_info);
}

}

// The specialization of std::hash for km::rtti::variable is based on FNV-1a.
template<>
struct std::hash<km::rtti::variable> : km::hasher<km::rtti::variable, km::hashing::fnv1a<std::size_t>> {};
