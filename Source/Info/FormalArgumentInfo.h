//!
//! @file   FormalArgumentInfo.h
//! @author KanjiMachine
//! @brief  Function formal argument info object.
//!

#pragma once

#include "ExtendableInfo.h"
#include "../Object.h"

// C++
#include <string_view>

namespace km::rtti::info
{
class SafeInfo;
}

namespace km::rtti::info
{
//! @brief Class that collects information about a function's formal argument.
class KM_RTTI_API FormalArgumentInfo : public ExtendableInfo
{
public:
	FormalArgumentInfo();
	FormalArgumentInfo(FormalArgumentInfo const&) = delete;
	FormalArgumentInfo(FormalArgumentInfo&&) = delete;
	~FormalArgumentInfo();

	FormalArgumentInfo& operator=(FormalArgumentInfo const&) = delete;
	FormalArgumentInfo& operator=(FormalArgumentInfo&&) = delete;

	std::string_view const& GetName() const { return m_name; }
	void SetName(std::string_view t_name) { m_name = t_name; }

	Object const& GetDefaultValue() const { return m_defaultValue; }
	void SetDefaultValue(Object&& t_defaultValue);

private:
	static void SafeInfoHandler(SafeInfo& t_info, void* t_pState);

private:
	//! @brief The formal argument's name.
	std::string_view m_name;
	//! @brief The default value for this formal argument. If it's empty then there's no default value for this formal argument.
	Object m_defaultValue;
};
}
