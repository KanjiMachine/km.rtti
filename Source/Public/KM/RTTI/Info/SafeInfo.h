//!
//! @file   KM/RTTI/Info/SafeInfo.h
//! @author KanjiMachine
//! @brief  Info object that supports cleanup handlers.
//!

#pragma once

// C++
#include <vector>

namespace km::rtti::info
{
class SafeInfoPointer;
}

namespace km::rtti::info
{
//! @brief Base class for info objects that supports cleanup handlers.
//! Objects of this type or any type that derives from this MUST be managed with a SafeInfoPointer,
//! which guarantees to invoke the cleanup handlers before destroying the info object.
class KM_RTTI_API SafeInfo
{
public:
	using FnHandler = void(*)(SafeInfo&, void*);

	struct HandlerInfo
	{
		FnHandler fnHandler;
		void* pState;

		bool operator==(HandlerInfo const& t_other) const { return (fnHandler == t_other.fnHandler) && (pState == t_other.pState); }
	};

public:
	SafeInfo();
	SafeInfo(SafeInfo const&) = delete;
	SafeInfo(SafeInfo&&) = delete;
	~SafeInfo();

	SafeInfo& operator=(SafeInfo const&) = delete;
	SafeInfo& operator=(SafeInfo&&) = delete;

	bool AddHandler(HandlerInfo&& t_handler);
	bool RemoveHandler(HandlerInfo const& t_handler);

private:
	friend class SafeInfoPointer;

	//! @brief Execute all the cleanup handlers.
	//! All the registered handlers will be removed.
	//! This function is called by SafeInfoPointer before destroying the info object.
	void ExecuteCleanupHandlers();

private:
	//! @brief Vector containing 5he cleanup handlers.
	std::vector<HandlerInfo> m_cleanupHandlers;
};
}
