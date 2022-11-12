//!
//! @file   KM/RTTI/Function.h
//! @author KanjiMachine
//! @brief  Lightweight reference to a function info object and with a safer API.
//!

#pragma once

// KM.Common
#include <KM/Span.h>
#include <KM/Uuid.h>

// C++
#include <functional>
#include <optional>
#include <string_view>

namespace km::rtti
{
class CvrType;
class Object;
class Type;
}

namespace km::rtti::info
{
class FunctionInfo;
}

namespace km::rtti
{
//! @brief Lightweight identifier representing a reflected function.
//! It provides access to the function's properties and allows invocation of the function itself (if invokable).
class KM_RTTI_API Function
{
	friend class Object;
	friend class Type;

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
	bool IsVolatile() const;

	bool IsConstructor() const;
	bool IsConvertingConstructor() const;
	bool IsConversionOperator() const;

	//! @brief Get the function's name.
	//! @return The function's name.
	std::string_view GetName() const;

	//! @brief Get the type of the class owning this function.
	//! @return The owner class' type.
	Type GetObjectType() const;

	//! @brief Get the type of the class owning this function.
	//! The returned type includes the cv-qualifiers of the function.
	//! @return The owner class' type with cvr qualifiers.
	CvrType GetObjectCvType() const;

	//! @brief Get the function's return type.
	//! @return The function's return type.
	CvrType GetReturnType() const;

	//! @brief Get the amount of formal arguments of this function.
	//! @return The amount of formal arguments of this function.
	std::size_t GetFormalArgumentsCount() const;

	//! @brief Get the type of a formal argument.
	//! @param t_index Index of the formal argument.
	//! @return The cvr-qualified type of the formal argument at t_index; an invalid type if t_index is out of range.
	CvrType GetFormalArgumentType(std::size_t t_index) const;

	//! @brief Get the name of a formal argument.
	//! @param t_index Index of the formal argument.
	//! @return The name of the formal argument at t_index; an empty string if t_index is out of range.
	std::string_view GetFormalArgumentName(std::size_t t_index) const;

	//! @brief Get the default value of a formal argument.
	//! @param t_index Index of the formal argument.
	//! @return A const reference to the default value of the formal argument at t_index if it has one; an empty object otherwise (including t_index being out of range).
	Object GetFormalArgumentDefaultValue(std::size_t t_index) const;

	//! @brief Invoke this global or static member function with the given arguments.
	//! @return An optional containing the function's return value as Object (if applicable) on success; an empty optional otherwise.
	std::optional<Object> Invoke(Span<Object const> t_arguments) const;

	//! @brief Invoke this function with the given arguments.
	//! If the function is a non-static member, then t_thisObject must contain a value that can be casted to this function's object type.
	//! @return An optional containing the function's return value as Object (if applicable) on success, an empty optional otherwise.
	std::optional<Object> Invoke(Object const& t_thisObject, Span<Object const> t_arguments) const;

	//! @brief Get custom data attached to this function.
	//! @param t_dataUuid The UUID of the data object to retrieve.
	//! @return A const reference to the data; an empty object if no data with the given UUID was found.
	Object GetData(km::Uuid t_dataUuid) const;

	//! @brief Get custom data attached to a formal argument of this function.
	//! @param t_index Index of the formal argument.
	//! @param t_dataUuid The UUID of the data object to retrieve.
	//! @return A const reference to the data; an empty object if no data with the given UUID was found or t_index is out of range.
	Object GetFormalArgumentData(std::size_t t_index, km::Uuid t_dataUuid) const;

	std::size_t GetHash() const noexcept { return std::hash<info::FunctionInfo*>{}(m_pInfo); }

	bool operator==(Function const& t_other) const { return m_pInfo == t_other.m_pInfo; }
	bool operator!=(Function const& t_other) const { return m_pInfo != t_other.m_pInfo; }
	bool operator<(Function const& t_other)  const { return m_pInfo < t_other.m_pInfo; }
	bool operator<=(Function const& t_other) const { return m_pInfo <= t_other.m_pInfo; }
	bool operator>(Function const& t_other)  const { return m_pInfo > t_other.m_pInfo; }
	bool operator>=(Function const& t_other) const { return m_pInfo >= t_other.m_pInfo; }

	operator bool() const { return IsValid(); }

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
