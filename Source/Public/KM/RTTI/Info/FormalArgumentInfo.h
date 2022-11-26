//!
//! @file   KM/RTTI/Info/FormalArgumentInfo.h
//! @author KanjiMachine
//! @brief  Description of a function's formal argument.
//!

#pragma once

#include "ExtendableInfo.h"
#include "../Object.h"
#include "../Type.h"

// C++
#include <string_view>

namespace km::rtti::info
{
class FunctionInfo;
class SafeInfo;
}

namespace km::rtti::info
{
//! @brief Low-level class describing a function's formal argument in the RTTI system.
class KM_RTTI_API FormalArgumentInfo : public ExtendableInfo
{
	friend class FunctionInfo;

public:
	FormalArgumentInfo(FormalArgumentInfo const&) = delete;
	FormalArgumentInfo(FormalArgumentInfo&&) = delete;
	~FormalArgumentInfo();

	FormalArgumentInfo& operator=(FormalArgumentInfo const&) = delete;
	FormalArgumentInfo& operator=(FormalArgumentInfo&&) = delete;

	//! @brief Get the formal argument's type.
	//! @return The formal argument's type.
	CvrType GetType() const { return m_type; }

	//! @brief Get the formal argument's type.
	//! @param t_type The formal argument's new type.
	//! @return true on success; false otherwise.
	bool SetType(CvrType t_type);

	//! @brief Get the formal argument's name.
	//! @return The formal argument's name.
	std::string_view const& GetName() const { return m_name; }

	//! @brief Get the formal argument's name.
	//! Names are not required to be unique.
	//! @param t_name The formal argument's new name.
	//! @return true on success; false otherwise.
	bool SetName(std::string_view t_name);

	//! @brief Get the formal argument's default value.
	//! @return The formal argument's default value.
	Object const& GetDefaultValue() const { return m_defaultValue; }

	//! @brief Set the formal argument's default value.
	//! On failure, the default value is not modified.
	//! @param t_defaultValue The formal argument's new default value.
	//! @return true on success; false otherwise.
	bool SetDefaultValue(Object&& t_defaultValue);

private:
	//! @brief Only a FunctionInfo can create a FormalArgumentInfo.
	FormalArgumentInfo(CvrType t_type);

	//! @brief Safe info handler for the formal argument's default value's type.
	static void SafeInfoHandler(SafeInfo& t_info, void* t_pState);

	//! @brief Invalidate the currently stored default value object.
	void InvalidateDefaultValue();

private:
	CvrType          m_type;
	std::string_view m_name;
	Object           m_defaultValue;
};
}
