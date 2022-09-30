//!
//! @file   ExtendableInfo.h
//! @author KanjiMachine
//! @brief  Base class for info objects that can be extended with arbitrary data.
//!

#pragma once

#include "DataHandler.h"
#include "SafeInfo.h"

// KM.Common
#include <KM/Uuid.h>

// C++
#include <map>
#include <utility>

namespace km::rtti
{
class Object;
}

namespace km::rtti::info
{
//! @brief Base class for info objects that can be extended with arbitrary data.
//! If you need to use this type with SafeInfoPointer then you should use ExtendableSafeInfo.
class KM_RTTI_API ExtendableInfo
{
public:
	using DataMap = std::map<Uuid, std::pair<Object, DataHandler const*>>;
	using FnDataHandler = bool(*)(ExtendableInfo&, DataHandler const&, Object const&, bool);

public:
	ExtendableInfo(FnDataHandler t_fnDataHandler);
	ExtendableInfo(ExtendableInfo const&) = delete;
	ExtendableInfo(ExtendableInfo&&) = delete;
	~ExtendableInfo();

	ExtendableInfo& operator=(ExtendableInfo const&) = delete;
	ExtendableInfo& operator=(ExtendableInfo&&) = delete;

	bool AddData(Uuid t_dataUuid, Object&& t_data, DataHandler const* t_pHandler);
	bool RemoveData(Uuid t_dataUuid);
	Object GetData(Uuid t_dataUuid) const;

private:
	bool InvokeDataHandler(DataMap::const_iterator t_iterator, bool t_isAdded);
	DataMap::iterator RemoveData(DataMap::const_iterator t_iterator);
	void RemoveDataByType(Type t_type);

	static void SafeInfoHandler(SafeInfo& t_info, void* t_pState);

private:
	//! @brief The data handler provided by the specialized info type.
	FnDataHandler m_fnDataHandler;
	//! @brief Map that stores arbitrary custom data.
	DataMap m_data;
};

//! @brief Base class for info objects that are both extendable and provide cleanup handlers.
//! This type can be used with SafeInfoPointer.
class KM_RTTI_API ExtendableSafeInfo : public ExtendableInfo, public SafeInfo
{
public:
	ExtendableSafeInfo(FnDataHandler t_fnDataHandler);
	ExtendableSafeInfo(ExtendableSafeInfo const&) = delete;
	ExtendableSafeInfo(ExtendableSafeInfo&&) = delete;
	~ExtendableSafeInfo();

	ExtendableSafeInfo& operator=(ExtendableSafeInfo const&) = delete;
	ExtendableSafeInfo& operator=(ExtendableSafeInfo&&) = delete;
};
}
