//!
//! \file   km/rtti/formal_argument.h
//! \author KanjiMachine
//! \brief  Formal argument identifier.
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
}

namespace km::rtti::info
{
class formal_argument_info;
}

namespace km::rtti
{

//! \brief RTTI function formal argument identifier.
//! \details It's a lightweight reference to the underlying formal argument info object, and it provides a safe, read-only API to access the information stored within.
class formal_argument
{
public:
	//! \brief Create a formal argument identifier.
	//! \param t_info The formal argument info object that the identifier refers to.
	KM_RTTI_API formal_argument(info::formal_argument_info* t_info = nullptr) noexcept;

	formal_argument(formal_argument const&) noexcept = default;
	KM_RTTI_API formal_argument(formal_argument&&) noexcept;
	~formal_argument() noexcept = default;

	//! \brief Create an invalid identifier.
	//! \return An invalid identifier.
	static formal_argument invalid() noexcept { return {}; }

	//! \brief Check whether this identifier is valid or not.
	//! \return true if it's valid; false otherwise.
	bool is_valid() const noexcept { return (m_info != nullptr); }

	//! \brief Get the formal argument's name.
	//! \return The formal argument's name.
	KM_RTTI_API const_string_view get_name() const noexcept;

	//! \brief Get the formal argument's type.
	//! \return The formal argument's type.
	KM_RTTI_API cvr_type get_type() const noexcept;

	//! \brief Get the formal argument's default value.
	//! \return A const reference to the default value of the formal argument if it has one; an empty object otherwise.
	KM_RTTI_API object get_default_value() const noexcept;

	//! \brief Get custom data attached to this formal argument.
	//! \param t_uuid The UUID of the data object to retrieve.
	//! \return A const reference to the data; an empty object if no data with the given UUID was found.
	KM_RTTI_API object get_data(km::uuid t_uuid) const;

	//! \brief Increase the usage counter of the formal argument info object.
	//! \warning Formal argument info objects with non-zero usage counter cannot be safely deleted, and an error will occur if it happens.
	//! \note This operation is thread-safe.
	KM_RTTI_API void up() const noexcept;

	//! \brief Decrease the usage counter of the formal argument info object.
	//! \warning Calling down() more times than up() is undefined behavior.
	//! \note This operation is thread-safe.
	KM_RTTI_API void down() const noexcept;

	//! \brief Compute the hash for this identifier object.
	//! \param t_hash The hash object to use.
	template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>* = nullptr>
	void hash(Hash& t_hash) const noexcept;

	formal_argument& operator=(formal_argument const&) noexcept = default;
	KM_RTTI_API formal_argument& operator=(formal_argument&&) noexcept;
	bool operator==(formal_argument const& t_other) const noexcept { return m_info == t_other.m_info; }
	bool operator!=(formal_argument const& t_other) const noexcept { return m_info != t_other.m_info; }
	bool operator<(formal_argument const& t_other)  const noexcept { return m_info < t_other.m_info; }
	bool operator<=(formal_argument const& t_other) const noexcept { return m_info <= t_other.m_info; }
	bool operator>(formal_argument const& t_other)  const noexcept { return m_info > t_other.m_info; }
	bool operator>=(formal_argument const& t_other) const noexcept { return m_info >= t_other.m_info; }
	operator bool() const noexcept { return is_valid(); }

private:
	info::formal_argument_info* m_info;
};

//! \brief Signal triggered when a formal argument is removed.
//! \param t_formal_argument Identifier of the formal argument being removed.
KM_RTTI_API extern KM_GLOBAL_SIGNAL(signal_formal_argument_removed, (formal_argument /*t_formal_argument*/));

template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>*>
void formal_argument::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_info);
}

}

// The specialization of std::hash for km::rtti::formal_argument is based on FNV-1a.
template<>
struct std::hash<km::rtti::formal_argument> : km::hasher<km::rtti::formal_argument, km::hashing::fnv1a<std::size_t>> {};
