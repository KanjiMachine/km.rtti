//!
//! @file   KM/RTTI/Info/FunctionInfo.h
//! @author KanjiMachine
//! @brief  Description of a function.
//!

#pragma once

#include "BaseInfo.h"
#include "Operations.h"
#include "../Type.h"

// KM.Common
#include <KM/BitMask.h>
#include <KM/Span.h>

// C++
#include <limits>
#include <memory>
#include <string_view>
#include <vector>

namespace km::rtti::extenders
{
class InfoExtender;
}

namespace km::rtti::info
{
class FormalArgumentInfo;
}

namespace km::rtti::info
{
//! @brief Function traits.
enum class EFunctionTrait : std::size_t
{
	//! @brief No traits.
	None = 0,
	//! @brief The function is a static member function.
	Static = bitsz(0),
	//! @brief The function is a non-static const member function.
	Const = bitsz(1),
	//! @brief The function is a non-static volatile member function.
	Volatile = bitsz(2),
	//! @brief The function is a conversion function (either a converting constructor or a conversion operator).
	Converter = bitsz(3)
};
KM_DEFINE_BITMASK_TYPE(FunctionTraits, EFunctionTrait)

//! @brief Low-level class describing a function in the RTTI system.
//! Functions can be either global or (static and non-static) member of a class.
//! The getters provide direct access to the class members, in order to be equivalent to a direct member access.
class KM_RTTI_API FunctionInfo : public BaseInfo
{
public:
	using FormalArgumentData = OwnedData<std::unique_ptr<FormalArgumentInfo>>;

public:
	//! @brief Create a global function info.
	FunctionInfo();

	//! @brief Create a member function info.
	//! The member function must be added explicitly with TypeInfo::AddFunctions().
	//! @param t_objectType The owning object's type.
	explicit FunctionInfo(Type t_objectType);

	FunctionInfo(FunctionInfo const&) = delete;
	FunctionInfo(FunctionInfo&&) = delete;
	virtual ~FunctionInfo();

	//! @brief Get the type owning this function.
	//! @return The object's type for member functions; an invalid type for global functions.
	Type const& GetObjectType() const { return m_objectType; }

	//! @brief Get the function's traits.
	//! @return The function's traits.
	FunctionTraits const& GetTraits() const { return m_traits; }

	//! @brief Set the function's traits.
	//! @param t_traits The function's new traits.
	//! @return true on success; false otherwise.
	bool SetTraits(FunctionTraits t_traits);

	//! @brief Get the function's name.
	//! @return The function's name.
	std::string_view const& GetName() const { return m_name; }

	//! @brief Set the function's name.
	//! Names are not required to be unique, not even for member functions.
	//! @param t_name The function's new name.
	//! @return true on success; false otherwise.
	bool SetName(std::string_view t_name);

	//! @brief Get the function's return value type.
	//! @return The function's return value type.
	CvrType const& GetReturnType() const { return m_returnType; }

	//! @brief Set the function's return value type.
	//! @param t_returnType The function's new return value type.
	//! @return true on success; false otherwise.
	bool SetReturnType(CvrType t_returnType);

	//! @brief Get the function's formal arguments.
	//! @return A vector containing this function's formal arguments.
	std::vector<FormalArgumentData> const& GetFormalArguments() const { return m_formalArguments; }

	//! @brief Add formal arguments to this type.
	//! On success, the formal argument pointers will be moved into the formal arguments vector, so they won't be valid anymore; on failure, the pointers will be left untouched.
	//! @param t_formalArguments A span containing the formal arguments to add.
	//! @param t_pOwner The extender owning the new formal arguments; nullptr if there's no extender owning them.
	//! @param t_beginIndex Where to insert the new formal arguments; if the value exceeds the current formal arguments count then the formal arguments will be added at the end.
	//! @return true on success; false otherwise.
	bool AddFormalArguments(Span<std::unique_ptr<FormalArgumentInfo>> t_formalArguments, extenders::InfoExtender const* t_pOwner = nullptr, std::size_t t_beginIndex = std::numeric_limits<std::size_t>::max());

	//! @brief Remove formal arguments from this function.
	//! @param t_beginIndex Low end of the range of formal arguments to remove.
	//! @param t_count How many formal arguments to remove.
	//! @return true if at least one formal argument has been removed; false otherwise.
	bool RemoveFormalArguments(std::size_t t_beginIndex = 0, std::size_t t_count = std::numeric_limits<std::size_t>::max());

	//! @brief Get the proxy that invokes the function.
	//! @return The invocation proxy.
	operations::FunctionInvoke const& GetInvokeProxy() const { return m_fnInvoke; }

	//! @brief Set the proxy that invokes the function.
	//! @return The new invocation proxy.
	//! @return true on success; false otherwise.
	bool SetInvokeProxy(operations::FunctionInvoke t_fnInvoke);

	// BaseInfo
	virtual void RemoveExtensions(extenders::InfoExtender const& t_owner) override;
	// ~BaseInfo

	FunctionInfo& operator=(FunctionInfo const&) = delete;
	FunctionInfo& operator=(FunctionInfo&&) = delete;

protected:
	// BaseInfo
	virtual EInfoCategory GetInfoCategory() const override final { return EInfoCategory::Function; }
	// ~BaseInfo

private:
	Type                            m_objectType;
	FunctionTraits                  m_traits;
	std::string_view                m_name;
	CvrType                         m_returnType;
	std::vector<FormalArgumentData> m_formalArguments;
	operations::FunctionInvoke      m_fnInvoke;
};
}
