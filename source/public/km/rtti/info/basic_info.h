//!
//! @file   km/rtti/info/basic_info.h
//! @author KanjiMachine
//! @brief  Common base class for info objects.
//!

#pragma once

// KM.Common
#include <KM/Uuid.h>

// C++
#include <cstddef>
#include <map>
#include <set>

namespace km::rtti
{
class Object;
class Type;
}

namespace km::rtti::extenders
{
class InfoExtender;
}

namespace km::rtti::info
{
class BaseInfo;
struct Data;
struct DataHandler;
}

namespace km::rtti::info
{
//! @brief Info object cleanup handler interface.
struct ICleanupHandler
{
	friend class BaseInfo;

	virtual ~ICleanupHandler() {}

protected:
	//! @brief Cleanup handler callback.
	//! This function is invoked when the info object where this handler is registered is being destroyed.
	//! The following methods cannot be called from the implementation of this callback:
	//! - km::rtti::global_registry::queryType<>()
	//! - km::rtti::global_registry::queryCvrType<>()
	//! - km::rtti::global_registry::queryVariable<>()
	//! - km::rtti::global_registry::queryFunction<>()
	//! The reason behind this restriction is that an info cleanup handler is executed when the info object is destroyed,
	//! which might happen due to the RTTI system shutting down, making impossible to get identifiers with those functions.
	//! The info object doesn't own the handler object, which is never referenced again after this function is called.
	//! @param t_info The BaseInfo object being destroyed.
	virtual void InfoCleanupCallback(BaseInfo& t_info) = 0;
};

//! @brief The category of an info object.
enum class EInfoCategory : std::size_t
{
	//! @brief Type info object (TypeInfo).
	Type,
	//! @brief Variable info object (VariableInfo).
	Variable,
	//! @brief Function info object (FunctionInfo).
	Function,
	//! @brief Formal argument info object (FormalArgumentInfo).
	FormalArgument
};

//! @brief Common base class for info objects.
//! It provides common mechanism for info objects, like attaching
//! arbitrary data and a mechanism to automatically cleanup references.
class KM_RTTI_API BaseInfo : private ICleanupHandler
{
	using DataMap = std::map<Uuid, Data>;

public:
	//! @brief Utility struct that stores data that can be owned by an extender.
	template<typename T>
	struct OwnedData
	{
		//! @brief The data.
		T data;
		//! @brief The extender that owns the data.
		extenders::InfoExtender const* pOwner;
	};

public:
	BaseInfo();
	BaseInfo(BaseInfo const&) = delete;
	BaseInfo(BaseInfo&&) = delete;
	virtual ~BaseInfo();

	//! @brief Get custom data attached to this info object.
	//! @param t_dataUuid Unique identifier for the data.
	//! @return A const reference object to the data on success; an empty object otherwise.
	Object GetData(Uuid t_dataUuid) const;

	//! @brief Add custom data to this info object.
	//! If data with the given identifier already exists or the new data could not be attached,
	//! then the existing data (if present) will not be modified, and the new data will not be moved.
	//! @param t_dataUuid Unique identifier for the data.
	//! @param t_data The data to add.
	//! @return true on success; false otherwise.
	bool AddData(Uuid t_dataUuid, Data&& t_data);

	//! @brief Remove custom data from this info object.
	//! @param t_dataUuid Unique identifier for the data.
	//! @return true if the data was removed; false otherwise.
	bool RemoveData(Uuid t_dataUuid);

	//! @brief Add a cleanup handler to this info object.
	//! The registered cleanup handlers are reference-counted, so it's possible to register the same handler
	//! multiple times; in order to remove the handler completely, you mast call RemoveCleanupHandler()
	//! exactly the same amount of times AddCleanupHandler() has been called.
	//! @param t_handler The handler object to add.
	//! @return true on success; false otherwise.
	bool AddCleanupHandler(ICleanupHandler& t_handler);

	//! @brief Remove a cleanup handler from this info object.
	//! Even if this function returns true, it's possible that the handler is still registered (because it
	//! has been registered multiple times).
	//! @param t_handler The handler object to remove.
	//! @return true on success; false otherwise.
	bool RemoveCleanupHandler(ICleanupHandler& t_handler);

	//! @brief Get the info category.
	//! @return The info category.
	virtual EInfoCategory GetInfoCategory() const = 0;

	//! @brief Remove all the extensions associated to a specific extender.
	//! @param t_owner The extender whose extensions must be removed.
	virtual void RemoveExtensions(extenders::InfoExtender const& t_owner);

	BaseInfo& operator=(BaseInfo const&) = delete;
	BaseInfo& operator=(BaseInfo&&) = delete;

protected:
	//! @brief Remove all the data attached to this info and execute the registered cleanup handlers.
	//! It's very important that derived classes implementing GetInfoCategory() call this method inside their destructor,
	//! because it's not possible to remove data from within this class' destructor (removing data invokes GetInfoCategory()
	//! for each attached data, and virtual dispatch for that function doesn't work at this point, leading to a crash).
	void Cleanup();

private:
	DataMap::iterator RemoveData(DataMap::const_iterator t_where);
	void              RemoveDataByType(Type t_type);
	bool              InvokeDataHandler(Data const& t_data, bool t_isAdded);

	// ICleanupHandler
	virtual void InfoCleanupCallback(BaseInfo& t_info) override final;
	// ~ICleanupHandler

private:
	DataMap                         m_data;
	std::multiset<ICleanupHandler*> m_cleanupHandlers;
};
}
