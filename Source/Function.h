//!
//! @file   Function.h
//! @author KanjiMachine
//! @brief  Lightweight reference to a function info object and with a safer API.
//!

#pragma once

// KM.Common
#include <KM/Uuid.h>

// C++
#include <functional>
#include <span>
#include <string_view>

namespace km::rtti
{
class CvrType;
class Object;
class Type;
}

namespace km::rtti::info
{
struct FunctionInfo;
}

namespace km::rtti
{
class KM_RTTI_API Function
{
	friend class Object;

public:
	Function(info::FunctionInfo* t_pInfo = nullptr) noexcept;
	Function(Function const&) noexcept = default;
	Function(Function&&) noexcept;
	~Function() noexcept = default;

	Function& operator=(Function const&) noexcept = default;
	Function& operator=(Function&&) noexcept;

	static Function Invalid() noexcept { return Function(); }

	bool IsValid() const noexcept { return (m_pInfo != nullptr); }
	bool IsInvokable() const;

	bool IsGlobal() const;
	bool IsMember() const;
	bool IsStaticMember() const;
	bool IsNonStaticMember() const;

	bool IsConst() const;

	//! @brief Get the function's name.
	//! @return The function's name.
	std::string_view GetName() const;

	//! @brief Get the type of the class owning this function.
	//! @return The owner class' type.
	Type GetObjectType() const;

	//! @brief Get the type of the class owning this function.
	//! The returned type includes the cvr qualifiers of the function.
	//! @return The owner class' type.
	CvrType GetObjectCvrType() const;

	//! @brief Get the function signature's type (the return and arguments types).
	//! @return The function signature's type.
	Type GetType() const;

	//! @brief Invoke this global or static member function with the given arguments.
	//! @return An object containing the function's return value (if applicable) on success, an empty object otherwise.
	Object Invoke(std::span<Object const> t_arguments) const;

	//! @brief Invoke this function with the given arguments.
	//! If the function is a non-static member, then t_thisObject must contain a value that can be casted to this function's object type.
	//! @return An object containing the function's return value (if applicable) on success, an empty object otherwise.
	Object Invoke(Object const& t_thisObject, std::span<Object const> t_arguments) const;

	//! @brief Get custom data attached to this function.
	//! @param t_dataUuid The UUID of the data object to retrieve.
	//! @return A const reference to the data, or an empty object if no data with the given UUID was found.
	Object GetData(km::Uuid t_dataUuid) const;

	std::size_t GetHash() const noexcept { return std::hash<info::FunctionInfo*>{}(m_pInfo); }

	bool operator==(Function const& t_other) const { return m_pInfo == t_other.m_pInfo; }
	bool operator!=(Function const& t_other) const { return m_pInfo != t_other.m_pInfo; }
	bool operator<(Function const& t_other)  const { return m_pInfo < t_other.m_pInfo; }
	bool operator<=(Function const& t_other) const { return m_pInfo <= t_other.m_pInfo; }
	bool operator>(Function const& t_other)  const { return m_pInfo > t_other.m_pInfo; }
	bool operator>=(Function const& t_other) const { return m_pInfo >= t_other.m_pInfo; }

	operator bool() const { return IsValid(); }

private:
	Object InvokeInternal(void* t_pThis, std::span<Object const> t_arguments) const;

protected:
	info::FunctionInfo* m_pInfo;
};
}

//! Specialization of std::hash for km::rtti::Function.
template<>
struct std::hash<km::rtti::Function>
{
	std::size_t operator()(km::rtti::Function const& t_variable) const noexcept { return t_variable.GetHash(); }
};
