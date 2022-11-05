//!
//! @file   KM/RTTI/Info/FunctionInfo.h
//! @author KanjiMachine
//! @brief  Function info object.
//!

#pragma once

#include "ExtendableInfo.h"
#include "Operations.h"
#include "SafeInfo.h"
#include "SafeInfoPointer.h"
#include "../Type.h"

// KM.Common
#include <KM/BitMask.h>

// C++
#include <memory>
#include <string_view>
#include <vector>

namespace km::rtti::info
{
class FormalArgumentInfo;
}

namespace km::rtti::info
{
//! @brief Class that collects information about a function.
//! Functions can be either global or (static and non-static) member of a class.
struct KM_RTTI_API FunctionInfo : SafeInfo, ExtendableInfo
{
	//! @brief Function traits.
	enum class ETrait : std::size_t
	{
		None       = 0,        //!< No traits.
		Static     = bitsz(0), //!< The function is a static member function.
		Const      = bitsz(1), //!< The function is a non-static const member function.
		Volatile   = bitsz(2), //!< The function is a non-static volatile member function.
		Converter  = bitsz(3)  //!< The function is a conversion function (either a converting constructor or a conversion operator).
	};
	KM_DEFINE_CLASS_BITMASK_TYPE(Traits, ETrait)

	//! @brief The FunctionInfo's object type cannot be changed after construction.
	explicit FunctionInfo(Type t_objectType = {});
	FunctionInfo(FunctionInfo const&) = delete;
	FunctionInfo(FunctionInfo&&) = delete;
	~FunctionInfo();

	FunctionInfo& operator=(FunctionInfo const&) = delete;
	FunctionInfo& operator=(FunctionInfo&&) = delete;

	//! @brief The class type owning this function.
	//! For global variables it's an invalid type.
	Type const objectType;
	//! @brief The function's traits.
	Traits traits;
	//! @brief The function's name.
	std::string_view name;
	//! @brief The function's return type.
	CvrType returnType;
	//! @brief Additional info about the function's formal arguments.
	std::vector<std::unique_ptr<FormalArgumentInfo>> formalArguments;
	//! @brief The proxy that executes the function.
	operations::FunctionInvoke fnInvoke;
};

using FunctionInfoPointer = InfoPointer<FunctionInfo>;
}
