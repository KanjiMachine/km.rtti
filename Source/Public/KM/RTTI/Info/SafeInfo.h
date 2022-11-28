//!
//! @file   KM/RTTI/Info/SafeInfo.h
//! @author KanjiMachine
//! @brief  Info object that supports cleanup handlers.
//!

#pragma once

// C++
#include <set>

namespace km::rtti::info
{
class SafeInfo;
}

namespace km::rtti::info
{
//! @brief Safe info cleanup handler interface.
struct ISafeInfoCleanupHandler
{
	friend class SafeInfo;

	virtual ~ISafeInfoCleanupHandler() {}

protected:
	//! @brief Safe handler cleanup callback.
	//! This function is invoked when the object where this handler is registered is being destroyed.
	//! The following methods cannot be called from the implementation of this callback:
	//! - km::rtti::global_registry::queryType<>()
	//! - km::rtti::global_registry::queryCvrType<>()
	//! - km::rtti::global_registry::queryVariable<>()
	//! - km::rtti::global_registry::queryFunction<>()
	//! The reason behind this restriction is that a safe info cleanup handler is executed when the info object is destroyed,
	//! which might happen due to the RTTI system shutting down, making impossible to get identifiers with those functions.
	//! The SafeInfo object doesn't own the handler object, which is never referenced again after this function is called.
	//! @param t_info The SafeInfo object being destroyed.
	virtual void SafeInfoCleanupCallback(SafeInfo& t_info) = 0;
};

//! @brief Base class for info objects that supports cleanup handlers.
//! Objects of this type or any type that derives from this MUST be managed with a SafeInfoPointer,
//! which guarantees to invoke the cleanup handlers before destroying the info object.
class KM_RTTI_API SafeInfo
{
public:
	SafeInfo();
	SafeInfo(SafeInfo const&) = delete;
	SafeInfo(SafeInfo&&) = delete;
	virtual ~SafeInfo();

	//! @brief Add a cleanup handler to this object.
	//! The registered cleanup handlers are reference-counted, so it's possible to register the same handler multiple times;
	//! in order to remove the handler completely, you mast call RemoveHandler() exactly the same amount of times AddHandler() has been called.
	//! @param t_pHandler Pointer to the handler object to add.
	//! @return true on success; false otherwise.
	bool AddCleanupHandler(ISafeInfoCleanupHandler* t_pHandler);

	//! @brief Remove a cleanup handler from this object.
	//! Even if this function returns true, it's possible that the handler is still registered because its reference counter didn't reach 0.
	//! @param t_pHandler Pointer to the handler object to remove.
	//! @return true on success; false otherwise.
	bool RemoveCleanupHandler(ISafeInfoCleanupHandler* t_pHandler);

	SafeInfo& operator=(SafeInfo const&) = delete;
	SafeInfo& operator=(SafeInfo&&) = delete;

protected:
	//! @brief Execute and remove all the cleanup handlers.
	//! It's very important that immediately derived classes call this method inside their destructor,
	//! because it's not safe to invoke the cleanup handlers when the info object is partially
	//! destroyed (it will most probably lead to a crash due to partially uninitialized state).
	//! @see ExtendableInfo::RemoveAllData().
	void ExecuteCleanupHandlers();

private:
	//! @brief Registered cleanup handlers.
	//! Using a multiset allows to store the same handler multiple times.
	std::multiset<ISafeInfoCleanupHandler*> m_cleanupHandlers;
};
}
