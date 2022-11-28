//!
//! @file   KM/RTTI/Info/ExtendableInfo.h
//! @author KanjiMachine
//! @brief  Info object that can be extended with arbitrary data.
//!

#pragma once

#include "SafeInfo.h"

// KM.Common
#include <KM/Uuid.h>

// C++
#include <map>
#include <utility>

namespace km::rtti
{
class Function;
class Object;
class Type;
class Variable;
}

namespace km::rtti::info
{
//! @brief Handler for data addition and removal from types/variables/functions.
//! A data handler can be used to do additional work when data is attached to a type/variable/function (e.g. to mantain a map between data and types/variables/functions).
struct DataHandler
{
	//! @brief Signature of a handler invoked when data is added to/removed from a type/variable/function.
	//! @param t_reference The type/variable/function where the data was added/removed.
	//! @param t_data The data that was added/removed.
	//! @param t_isAdded If true, then the data was added; if false, then the data was removed.
	//! @return On add: true if it's ok to attach the data to the type/variable/function; false if the data should not be attached to the type/variable/function; On remove: irrelevant.
	template<typename TReference>
	using Callback = bool(*)(TReference t_reference, Object const& t_data, bool t_isAdded);

	Callback<Type>     fnHandlerType;
	Callback<Variable> fnHandlerVariable;
	Callback<Function> fnHandlerFunction;
};

//! @brief Base class for info objects that can be extended with arbitrary data.
class KM_RTTI_API ExtendableInfo : private ISafeInfoCleanupHandler
{
public:
	using DataMap = std::map<Uuid, std::pair<Object, DataHandler const*>>;

public:
	ExtendableInfo();
	ExtendableInfo(ExtendableInfo const&) = delete;
	ExtendableInfo(ExtendableInfo&&) = delete;
	virtual ~ExtendableInfo();

	ExtendableInfo& operator=(ExtendableInfo const&) = delete;
	ExtendableInfo& operator=(ExtendableInfo&&) = delete;

	bool AddData(Uuid t_dataUuid, Object&& t_data, DataHandler const* t_pHandler);
	bool RemoveData(Uuid t_dataUuid);
	Object GetData(Uuid t_dataUuid) const;

protected:
	//! @brief Remove all the data attached to this info.
	//! It's very important that derived classes implementing ExecuteDataHandler() call this method inside their destructor,
	//! because it's not possible to remove data from within this class' destructor (removing data invokes ExecuteDataHandler()
	//! for each attached data, and virtual dispatch for that function doesn't work at this point, leading to a crash).
	//! @see SafeInfo::ExecuteCleanupHandlers().
	void RemoveAllData();

	//! @brief Execute the data handler for the given data.
	//! The implementation must call the correct data handler function, depending on the info type.
	virtual bool ExecuteDataHandler(DataHandler const& t_dataHandler, Object const& t_data, bool t_isAdded) = 0;

private:
	bool InvokeDataHandler(DataMap::const_iterator t_iterator, bool t_isAdded);
	DataMap::iterator RemoveData(DataMap::const_iterator t_iterator);
	void RemoveDataByType(Type t_type);

	// ISafeInfoCleanupHandler
	virtual void SafeInfoCleanupCallback(SafeInfo& t_info) override final;
	// ~ISafeInfoCleanupHandler

private:
	//! @brief Map that stores arbitrary custom data.
	DataMap m_data;
};
}
