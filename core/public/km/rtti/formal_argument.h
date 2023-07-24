//!
//! @file   km/rtti/formal_argument.h
//! @author KanjiMachine
//! @brief  Formal argument identifier.
//!

#pragma once

// C++
#include <functional>
#include <string_view>

// km.common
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

//! @brief Identifier for a function formal argument.
//! It's a lightweight reference to the underlying formal argument info object
//! and provides a read-only API to access the information stored within.
class KM_RTTI_API formal_argument final
{
public:
	formal_argument(info::formal_argument_info* t_info = nullptr) noexcept;
	formal_argument(formal_argument const&) noexcept = default;
	formal_argument(formal_argument&&) noexcept;
	~formal_argument() noexcept = default;

	static formal_argument invalid() noexcept { return formal_argument(); }

	bool is_valid() const noexcept { return (m_info != nullptr); }

	//! @brief Get the formal argument's name.
	//! @return The formal argument's name.
	std::string_view get_name() const;

	//! @brief Get the formal argument's type.
	//! @return The formal argument's type.
	cvr_type get_type() const;

	//! @brief Get the formal argument's default value.
	//! @return A const reference to the default value of the formal argument if it has one; an empty object otherwise.
	object get_default_value() const;

	//! @brief Get custom data attached to this formal argument.
	//! @param t_uuid The UUID of the data object to retrieve.
	//! @return A const reference to the data; an empty object if no data with the given UUID was found.
	object get_data(km::uuid t_uuid) const;

	std::size_t get_hash() const noexcept { return std::hash<info::formal_argument_info*>{}(m_info); }

	bool operator==(formal_argument const& t_other) const { return m_info == t_other.m_info; }
	bool operator!=(formal_argument const& t_other) const { return m_info != t_other.m_info; }
	bool operator<(formal_argument const& t_other)  const { return m_info < t_other.m_info; }
	bool operator<=(formal_argument const& t_other) const { return m_info <= t_other.m_info; }
	bool operator>(formal_argument const& t_other)  const { return m_info > t_other.m_info; }
	bool operator>=(formal_argument const& t_other) const { return m_info >= t_other.m_info; }
	formal_argument& operator=(formal_argument const&) noexcept = default;
	formal_argument& operator=(formal_argument&&) noexcept;
	operator bool() const { return is_valid(); }

private:
	info::formal_argument_info* m_info;
};

}

//! Specialization of std::hash for km::rtti::formal_argument.
template<>
struct std::hash<km::rtti::formal_argument>
{
	std::size_t operator()(km::rtti::formal_argument const& t_variable) const noexcept { return t_variable.get_hash(); }
};
