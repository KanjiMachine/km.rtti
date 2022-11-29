//!
//! @file   KM/RTTI/Info/FormalArgumentInfo.h
//! @author KanjiMachine
//! @brief  Description of a function's formal argument.
//!

#pragma once

#include "BaseInfo.h"
#include "../Type.h"

// C++
#include <memory>
#include <string_view>

namespace km::rtti
{
class Object;
}

namespace km::rtti::extenders
{
class InfoExtender;
}

namespace km::rtti::info
{
class FunctionInfo;
}

namespace km::rtti::info
{
//! @brief Low-level class describing a function's formal argument in the RTTI system.
class KM_RTTI_API FormalArgumentInfo : public BaseInfo
{
	class DefaultValue final : private info::ICleanupHandler
	{
	public:
		DefaultValue();
		~DefaultValue();

		Object const&                  Get() const { return *m_pObject; }
		bool                           Set(Object&& t_object);
		void                           Invalidate();

	private:
		// ICleanupHandler
		virtual void InfoCleanupCallback(BaseInfo& t_info) override final;
		// ~ICleanupHandler

	private:
		std::unique_ptr<Object> m_pObject;
	};

public:
	FormalArgumentInfo();
	FormalArgumentInfo(FormalArgumentInfo const&) = delete;
	FormalArgumentInfo(FormalArgumentInfo&&) = delete;
	~FormalArgumentInfo();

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
	Object const& GetDefaultValue() const { return m_defaultValue.data.Get(); }

	//! @brief Set the formal argument's default value.
	//! On failure, the default value is not modified.
	//! @param t_defaultValue The formal argument's new default value.
	//! @param t_pOwner The extender that owns the info; nullptr if it's not owned by an extender.
	//! @return true on success; false otherwise.
	bool SetDefaultValue(Object&& t_defaultValue, extenders::InfoExtender const* t_pOwner = nullptr);

	// BaseInfo
	virtual void RemoveExtensions(extenders::InfoExtender const& t_owner) override;
	// ~BaseInfo

	FormalArgumentInfo& operator=(FormalArgumentInfo const&) = delete;
	FormalArgumentInfo& operator=(FormalArgumentInfo&&) = delete;

protected:
	// BaseInfo
	virtual EInfoCategory GetInfoCategory() const override final { return EInfoCategory::FormalArgument; }
	// ~BaseInfo

private:
	CvrType                 m_type;
	std::string_view        m_name;
	OwnedData<DefaultValue> m_defaultValue;
};
}
