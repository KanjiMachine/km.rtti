//!
//! @file   km/rtti/info/basic_info.h
//! @author KanjiMachine
//! @brief  Common base class for info objects.
//!

#pragma once

// C++
#include <cstddef>
#include <map>
#include <set>

// km.common
#include <km/signal.h>
#include <km/uuid.h>

namespace km::rtti
{
class object;
class type;
}

namespace km::rtti::extenders
{
class info_extender;
}

namespace km::rtti::info
{
class basic_info;
struct data;
struct data_handler;
}

namespace km::rtti::info
{

//! @brief Common base class for info objects.
//! It provides common mechanism for info objects, like attaching
//! arbitrary data and a mechanism to automatically cleanup references.
class KM_RTTI_API basic_info : public signal_receiver
{
public:
	//! @brief Utility struct that stores data that can be owned by an extender.
	template<typename T>
	struct owned_data
	{
		//! @brief The data.
		T data;
		//! @brief The extender that owns the data.
		extenders::info_extender const* owner;
	};

public:
	basic_info();
	basic_info(basic_info const&) = delete;
	basic_info(basic_info&&) = delete;
	virtual ~basic_info();

	//! @brief Get custom data attached to this info object.
	//! @param t_uuid Unique identifier for the data.
	//! @return A const reference object to the data on success; an empty object otherwise.
	object get_data(uuid t_uuid) const;

	//! @brief Add custom data to this info object.
	//! If data with the given identifier already exists or the new data could not be attached,
	//! then the existing data (if present) will not be modified, and the new data will not be moved.
	//! @param t_uuid Unique identifier for the data.
	//! @param t_data The data to add.
	//! @return true on success; false otherwise.
	bool add_data(uuid t_uuid, data&& t_data);

	//! @brief Remove custom data from this info object.
	//! @param t_uuid Unique identifier for the data.
	//! @return true if the data was removed; false otherwise.
	bool remove_data(uuid t_uuid);

	//! @brief Remove all the attached data from this info object.
	void clear_data();

	basic_info& operator=(basic_info const&) = delete;
	basic_info& operator=(basic_info&&) = delete;

private:
	void on_type_removed(type t_type);
	void on_extender_removed(extenders::info_extender const& t_extender);

private:
	std::map<uuid, data> m_data;
};

}
