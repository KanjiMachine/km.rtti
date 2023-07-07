//!
//! @file   km/rtti/variable.h
//! @author KanjiMachine
//! @brief  Lightweight reference to a variable info object and with a safer API.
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
class Registry;
class Type;
}

namespace km::rtti::info
{
class VariableInfo;
}

namespace km::rtti
{
class KM_RTTI_API Variable
{
	friend class Object;
	friend class Registry;

public:
	Variable(info::VariableInfo* t_pInfo = nullptr) noexcept;
	Variable(Variable const&) noexcept = default;
	Variable(Variable&&) noexcept;
	~Variable() noexcept = default;

	Variable& operator=(Variable const&) noexcept = default;
	Variable& operator=(Variable&&) noexcept;

	static Variable Invalid() noexcept { return Variable(); }

	bool IsValid() const noexcept { return (m_pInfo != nullptr); }
	bool CanAccess() const;

	bool IsGlobal() const;
	bool IsMember() const;
	bool IsStaticMember() const;
	bool IsNonStaticMember() const;

	//! @brief Get the variable's name.
	//! @return The variable's name.
	std::string_view GetName() const;

	//! @brief Get the variable's type.
	//! @return The variable's type.
	CvrType GetType() const;

	//! @brief Get the type of the class owning this variable.
	//! @return The owner class' type.
	Type GetObjectType() const;

	//! @brief Access the global or static member variable.
	//! @return An object containing a (potentially const) reference to the variable's value on success; an empty object otherwise.
	Object Access() const;

	//! @brief Access the variable.
	//! If the variable is a non-static member, then t_object must contain a value that can be casted to the variable's object type;
	//! For non-static member variables, if the object's value is cv-qualified then those qualifiers will be added to the returned object too.
	//! @param t_object The object on which to perform non-static member access.
	//! @return A (potentially cv-qualified) reference to the variable on success; an invalid object otherwise.
	Object Access(Object const& t_object) const;

	//! @brief Get custom data attached to this variable.
	//! @param t_dataUuid The UUID of the data object to retrieve.
	//! @return A const reference to the data, or an empty object if no data with the given UUID was found.
	Object GetData(km::Uuid t_dataUuid) const;

	std::size_t GetHash() const noexcept { return std::hash<info::VariableInfo*>{}(m_pInfo); }

	bool operator==(Variable const& t_other) const { return m_pInfo == t_other.m_pInfo; }
	bool operator!=(Variable const& t_other) const { return m_pInfo != t_other.m_pInfo; }
	bool operator<(Variable const& t_other)  const { return m_pInfo < t_other.m_pInfo; }
	bool operator<=(Variable const& t_other) const { return m_pInfo <= t_other.m_pInfo; }
	bool operator>(Variable const& t_other)  const { return m_pInfo > t_other.m_pInfo; }
	bool operator>=(Variable const& t_other) const { return m_pInfo >= t_other.m_pInfo; }

	operator bool() const { return IsValid(); }

protected:
	info::VariableInfo* m_pInfo;
};
}

//! Specialization of std::hash for km::rtti::Variable.
template<>
struct std::hash<km::rtti::Variable>
{
	std::size_t operator()(km::rtti::Variable const& t_variable) const noexcept { return t_variable.GetHash(); }
};
