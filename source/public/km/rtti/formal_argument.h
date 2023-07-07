//!
//! @file   km/rtti/formal_argument.h
//! @author KanjiMachine
//! @brief  Formal argument identifier.
//!

#pragma once

// KM.Common
#include <KM/Uuid.h>

// C++
#include <functional>
#include <string_view>

namespace km::rtti
{
class CvrType;
class Object;
}

namespace km::rtti::info
{
class FormalArgumentInfo;
}

namespace km::rtti
{
//! @brief Identifier for a function formal argument.
//! It's a lightweight reference to the underlying formal argument info object
//! and provides a read-only API to access the information stored within.
class KM_RTTI_API FormalArgument final
{
public:
	FormalArgument(info::FormalArgumentInfo* t_pInfo = nullptr) noexcept;
	FormalArgument(FormalArgument const&) noexcept = default;
	FormalArgument(FormalArgument&&) noexcept;
	~FormalArgument() noexcept = default;

	static FormalArgument Invalid() noexcept { return FormalArgument(); }

	bool IsValid() const noexcept { return (m_pInfo != nullptr); }

	//! @brief Get the formal argument's name.
	//! @return The formal argument's name.
	std::string_view GetName() const;

	//! @brief Get the formal argument's type.
	//! @return The formal argument's type.
	CvrType GetType() const;

	//! @brief Get the formal argument's default value.
	//! @return A const reference to the default value of the formal argument if it has one; an empty object otherwise.
	Object GetDefaultValue() const;

	//! @brief Get custom data attached to this formal argument.
	//! @param t_dataUuid The UUID of the data object to retrieve.
	//! @return A const reference to the data; an empty object if no data with the given UUID was found.
	Object GetData(km::Uuid t_dataUuid) const;

	std::size_t GetHash() const noexcept { return std::hash<info::FormalArgumentInfo*>{}(m_pInfo); }

	bool operator==(FormalArgument const& t_other) const { return m_pInfo == t_other.m_pInfo; }
	bool operator!=(FormalArgument const& t_other) const { return m_pInfo != t_other.m_pInfo; }
	bool operator<(FormalArgument const& t_other)  const { return m_pInfo < t_other.m_pInfo; }
	bool operator<=(FormalArgument const& t_other) const { return m_pInfo <= t_other.m_pInfo; }
	bool operator>(FormalArgument const& t_other)  const { return m_pInfo > t_other.m_pInfo; }
	bool operator>=(FormalArgument const& t_other) const { return m_pInfo >= t_other.m_pInfo; }

	FormalArgument& operator=(FormalArgument const&) noexcept = default;
	FormalArgument& operator=(FormalArgument&&) noexcept;

	operator bool() const { return IsValid(); }

private:
	info::FormalArgumentInfo* m_pInfo;
};
}

//! Specialization of std::hash for km::rtti::Function.
template<>
struct std::hash<km::rtti::FormalArgument>
{
	std::size_t operator()(km::rtti::FormalArgument const& t_variable) const noexcept { return t_variable.GetHash(); }
};
