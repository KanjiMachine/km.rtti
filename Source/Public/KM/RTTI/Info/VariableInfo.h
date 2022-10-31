//!
//! @file   KM/RTTI/Info/VariableInfo.h
//! @author KanjiMachine
//! @brief  Variable info object.
//!

#pragma once

#include "ExtendableInfo.h"
#include "Operations.h"
#include "SafeInfo.h"
#include "SafeInfoPointer.h"
#include "../Type.h"

// KM.Common
#include <KM/BitMask.h>

namespace km::rtti::info
{
//! @brief Class that collects information and operators for a variable.
//! Variables can be either global or (static and non-static) member of a class.
struct KM_RTTI_API VariableInfo : SafeInfo, ExtendableInfo
{
	//! @brief Variable traits.
	enum class ETrait : std::size_t
	{
		None   = 0,       //! No traits.
		Static = bitsz(0) //! The variable is a static member variable.
	};
	KM_DEFINE_CLASS_BITMASK_TYPE(Traits, ETrait)

	//! @brief The VariableInfo's object type cannot be changed after construction.
	explicit VariableInfo(Type t_objectType = {});
	VariableInfo(VariableInfo const&) = delete;
	VariableInfo(VariableInfo&&) = delete;
	~VariableInfo();

	VariableInfo& operator=(VariableInfo const&) = delete;
	VariableInfo& operator=(VariableInfo&&) = delete;

	//! @brief The class type owning this variable.
	//! For global variables it's an invalid type.
	Type const objectType;
	//! @brief The variable's traits.
	Traits traits;
	//! @brief The variable's name.
	std::string_view name;
	//! @brief The variable's type (including cvr-qualifiers).
	CvrType type;
	//! @brief Function that performs access to the variable.
	operations::VariableAccess fnAccess;
};

using VariableInfoPointer = InfoPointer<VariableInfo>;
}
