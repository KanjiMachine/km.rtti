//!
//! @file   km/rtti/extenders/info_extender.h
//! @author KanjiMachine
//! @brief  Info extension mechanism.
//!

#pragma once

// km.common
#include <km/signal.h>
#include <km/uuid.h>

namespace km::rtti
{
class object;
}

namespace km::rtti::info
{
struct basic_info;
struct data_handler;
}

namespace km::rtti::extenders
{

//! @brief Generic extender class for info objects.
//! Extenders provide a safe interface to add "extensions" to an info object and manage the ownership of such extensions.
//! Extenders might be "owning" or "non-owning": when an owning extender is deleted, all the extensions it owns will be automatically removed from the target info object.
//! Not all the information stored in an info object has an owner, so it's possible that some extensions added through the extender won't be removed upon destruction.
class KM_RTTI_API info_extender
{
public:
	//! @brief Create an extender.
	//! @param t_info The info object to extend.
	//! @param t_owner The extender that will own the changes introduced by this extender (non-owning extender); if nullptr, then this extender will own the changes (owning extender).
	explicit info_extender(info::basic_info* t_info, info_extender const* t_owner = nullptr);

	info_extender(info_extender const&) = delete;
	info_extender(info_extender&&) = delete;
	virtual ~info_extender();

	//! @brief Add custom data to this info.
	//! @tparam T The data class template to use.
	//! @param t_args Parameters to forward to the data object constructor.
	//! @return true on success; false otherwise.
	template<typename Data, typename ...Args>
	bool add_data(Args&& ...t_args);

	//! @brief Add custom data to this info.
	//! @param t_uuid Unique identifier for the data to add.
	//! @param t_data The data's value.
	//! @return true on success; false otherwise.
	bool add_custom_data(uuid t_uuid, object&& t_data);

	explicit operator bool() const { return (m_info != nullptr); }
	info_extender& operator=(info_extender const&) = delete;
	info_extender& operator=(info_extender&&) = delete;

protected:
	info::basic_info* get_info() const  { return m_info; }
	info_extender const* get_owner() const { return m_owner; }
	void refresh_info(info::basic_info* t_info);

private:
	info::basic_info* m_info;
	info_extender const* m_owner;
};

//! @brief Global signal emitted when an info extender is removed.
//! Info objects that contain extensions should connect to this signal to remove the associated extensions.
//! @param t_extender The info extender being removed.
KM_RTTI_API extern KM_GLOBAL_SIGNAL(signal_extender_removed, (info_extender const& /*t_extender*/));

}

#include "info_extender.inl"
