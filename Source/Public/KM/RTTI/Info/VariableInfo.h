//!
//! @file   KM/RTTI/Info/VariableInfo.h
//! @author KanjiMachine
//! @brief  Description of a variable.
//!

#pragma once

#include "ExtendableInfo.h"
#include "Operations.h"
#include "SafeInfo.h"
#include "../Type.h"

// KM.Common
#include <KM/BitMask.h>

namespace km::rtti::info
{
//! @brief Variable traits.
enum class EVariableTrait : std::size_t
{
	//! @brief No traits.
	None = 0,
	//! @brief The variable is a static member variable.
	Static = bitsz(0)
};
KM_DEFINE_BITMASK_TYPE(VariableTraits, EVariableTrait)

//! @brief Low-level class describing a variable in the RTTI system.
//! Variables can be either global or (static and non-static) member of a class.
//! The getters provide direct access to the class members, in order to be equivalent to a direct member access.
class KM_RTTI_API VariableInfo : public SafeInfo, public ExtendableInfo
{
public:
	//! @brief Create a global variable info.
	VariableInfo();

	//! @brief Create a member variable info.
	//! The member variable must be added explicitly with TypeInfo::AddVariables().
	//! @param t_objectType The owning object's type.
	explicit VariableInfo(Type t_objectType);

	VariableInfo(VariableInfo const&) = delete;
	VariableInfo(VariableInfo&&) = delete;
	virtual ~VariableInfo();

	//! @brief Get the type owning this variable.
	//! @return The object's type for member variables; an invalid type for global variables.
	Type const& GetObjectType() const { return m_objectType; }

	//! @brief Get the variable's traits.
	//! @return The variable's traits.
	VariableTraits const& GetTraits() const { return m_traits; }

	//! @brief Set the variable's traits.
	//! @param t_traits The variable's new traits.
	//! @return true on success; false otherwise.
	bool SetTraits(VariableTraits t_traits);

	//! @brief Get the variable's name.
	//! @return The variable's name.
	std::string_view const& GetName() const { return m_name; }

	//! @brief Set the variable's name.
	//! Names are not required to be unique, not even for member variables.
	//! @param t_name The variable's new name.
	//! @return true on success; false otherwise.
	bool SetName(std::string_view t_name);

	//! @brief Get the variable's type.
	//! @return The variable's type, including cvr-qualifiers.
	CvrType const& GetType() const { return m_type; }

	//! @brief Set the variable's type.
	//! @param t_type The variable's new type.
	//! @return true on success; false otherwise.
	bool SetType(CvrType t_type);

	//! @brief Get the proxy that accesses the variable.
	//! @return A pointer to the access proxy; nullptr if this variable has no access proxy.
	operations::VariableAccess const& GetAccessProxy() const { return m_fnAccess; }

	//! @brief Set the proxy that accesses the variable.
	//! @param t_fnAccess Pointer to the new access proxy.
	//! @return true on success; false otherwise.
	bool SetAccessProxy(operations::VariableAccess t_fnAccess);

	VariableInfo& operator=(VariableInfo const&) = delete;
	VariableInfo& operator=(VariableInfo&&) = delete;

protected:
	// SafeInfo
	virtual bool ExecuteDataHandler(DataHandler const& t_dataHandler, Object const& t_data, bool t_isAdded) override final;
	// ~SafeInfo

private:
	Type                       m_objectType;
	VariableTraits             m_traits;
	std::string_view           m_name;
	CvrType                    m_type;
	operations::VariableAccess m_fnAccess;
};
}
