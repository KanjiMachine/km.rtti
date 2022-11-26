//!
//! @file   KM/RTTI/Info/FunctionInfo.h
//! @author KanjiMachine
//! @brief  Description of a function.
//!

#pragma once

#include "ExtendableInfo.h"
#include "Operations.h"
#include "SafeInfo.h"
#include "SafeInfoPointer.h"
#include "../Type.h"

// KM.Common
#include <KM/BitMask.h>
#include <KM/Span.h>

// C++
#include <memory>
#include <string_view>
#include <vector>

namespace km::rtti::info
{
class TypeInfo;
class FormalArgumentInfo;
}

namespace km::rtti::info
{
//! @brief Low-level class describing a function in the RTTI system.
//! Functions can be either global or (static and non-static) member of a class.
class KM_RTTI_API FunctionInfo : public SafeInfo, public ExtendableInfo
{
public:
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

public:
	//! @brief Create a global function info.
	FunctionInfo();

	//! @brief Create a member function info.
	//! The member function must be added explicitly with TypeInfo::AddFunctions().
	//! @param t_objectType The owning object's type.
	explicit FunctionInfo(Type t_objectType);

	FunctionInfo(FunctionInfo const&) = delete;
	FunctionInfo(FunctionInfo&&) = delete;
	~FunctionInfo();

	//! @brief Get the type owning this function.
	//! @return The object's type for member functions; an invalid type for global functions.
	Type GetObjectType() const { return m_objectType; }

	//! @brief Get the function's traits.
	//! @return The function's traits.
	Traits GetTraits() const { return m_traits; }

	//! @brief Set the function's traits.
	//! @param t_traits The function's new traits.
	//! @return true on success; false otherwise.
	bool SetTraits(Traits t_traits);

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
	CvrType GetReturnType() const { return m_returnType; }

	//! @brief Set the function's return value type.
	//! @param t_returnType The function's new return value type.
	//! @return true on success; false otherwise.
	bool SetReturnType(CvrType t_returnType);

	//! @brief Get the number of formal argument of this function.
	//! @return The number of formal argument of this function.
	std::size_t GetFormalArgumentsCount() const { return m_formalArguments.size(); }

	//! @brief Access a formal argument's info.
	//! @param t_index Index of the formal argument to access.
	//! @return A pointer to the formal argument's info on success; nullptr otherwise.
	FormalArgumentInfo* GetFormalArgument(std::size_t t_index) const;

	//! @brief Iterate over each formal argument in this function.
	//! The functor argument must have the following signature: bool(FormalArgumentInfo [const]&).
	//! If the functor returns false then the traversal is interrupted and the method returns false. 
	//! Use this method to iterate over all the formal arguments more efficiently than GetFormalArgument().
	//! @param t_fnFunctor The functor to invoke for each formal argument.
	//! @return true if all the formal arguments have been traversed and the last invocation of the functor returned true; false otherwise.
	template<typename F>
	bool ForEachFormalArgument(F&& t_fnFunctor) const;

	//! @brief Add a formal argument to this function.
	//! The formal argument will be inserted at the end of the list.
	//! @param t_formalArgumentType The cv-qualified type of the new formal argument; it must be valid.
	//! @return A pointer to the new formal argument's info on success; nullptr otherwise.
	FormalArgumentInfo* AddFormalArgument(CvrType t_formalArgumentType);

	//! @brief Add a formal argument to this function.
	//! The formal argument will be inserted at the specified position in the list.
	//! @param t_index Index where the new formal argument will be inserted, in range [ 0, GetFormalArgumentsCount() ].
	//! @param t_formalArgumentType The cv-qualified type of the new formal argument; it must be valid.
	//! @return A pointer to the new formal argument's info on success; nullptr otherwise.
	FormalArgumentInfo* AddFormalArgument(std::size_t t_index, CvrType t_formalArgumentType);

	//! @brief Add formal arguments to this function.
	//! The formal arguments will be inserted at the end of the list.
	//! @param t_formalArgumentTypes A span of cv-qualified types of the new formal arguments; all of them must be valid.
	//! @return true on success; nullptr otherwise.
	bool AddFormalArguments(Span<CvrType const> t_formalArgumentTypes);

	//! @brief Remove a formal argument from this function.
	//! @param t_index The index of the formal argument to remove, in range [ 0, GetFormalArgumentsCount() ).
	//! @return true on success; false otherwise.
	bool RemoveFormalArgument(std::size_t t_index);

	//! @brief Get the proxy that invokes the function.
	//! @return The invocation proxy.
	operations::FunctionInvoke GetInvokeProxy() const { return m_fnInvoke; }

	//! @brief Set the proxy that invokes the function.
	//! @return The new invocation proxy.
	//! @return true on success; false otherwise.
	bool SetInvokeProxy(operations::FunctionInvoke t_fnInvoke);

	FunctionInfo& operator=(FunctionInfo const&) = delete;
	FunctionInfo& operator=(FunctionInfo&&) = delete;

private:
	Type                                             m_objectType;
	Traits                                           m_traits;
	std::string_view                                 m_name;
	CvrType                                          m_returnType;
	std::vector<std::unique_ptr<FormalArgumentInfo>> m_formalArguments;
	operations::FunctionInvoke                       m_fnInvoke;
};

using FunctionInfoPointer = InfoPointer<FunctionInfo>;
}

#include "FunctionInfo.inl"
