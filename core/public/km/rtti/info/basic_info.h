//!
//! \file   km/rtti/info/basic_info.h
//! \author KanjiMachine
//! \brief  Common base class for info objects.
//!

#pragma once

// C++
#include <atomic>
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

namespace km::rtti::extensions
{
class token;
}

namespace km::rtti::info
{

//! \brief Common base class for info objects.
//! \details It provides common mechanism for info objects, like attaching arbitrary data and a usage counter.
class basic_info : public signal_receiver
{
	struct info_data;

public:
	KM_RTTI_API basic_info();
	KM_RTTI_API virtual ~basic_info();

	//! \brief Get the value of the usage counter for this info object.
	//! \details A non-zero value means that the info object is not "used" and can be safely deleted.
	//! \return The value of the usage counter.
	KM_RTTI_API std::size_t get_usage_counter() const noexcept;

	//! \brief Increase the usage counter of this info object.
	//! \warning Destroying an info object whose usage counter is non-zero results in an error.
	//! \note This operation is thread-safe.
	KM_RTTI_API void up() noexcept;

	//! \brief Decrease the usage counter of this info object.
	//! \warning Calling down() more times than up() is undefined behavior.
	//! \note This operation is thread-safe.
	KM_RTTI_API void down() noexcept;

	//! \brief Get custom data attached to this info object.
	//! \param t_uuid Unique identifier for the data.
	//! \return A const reference object to the data on success; an empty object otherwise.
	KM_RTTI_API object get_data(uuid t_uuid) const;

	//! \brief Add custom data to this info object.
	//! \details If data with the given identifier already exists or the new data could not be attached,
	//! then the existing data (if present) will not be modified, and the new data will not be moved.
	//! \param t_uuid Unique identifier for the data.
	//! \param t_data The data to add.
	//! \param t_token The token that owns the data being added.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool add_data(uuid t_uuid, object&& t_data, extensions::token const* t_token = nullptr);

	//! \brief Remove custom data from this info object.
	//! \param t_uuid Unique identifier for the data.
	//! \return true if the data was removed; false otherwise.
	KM_RTTI_API bool remove_data(uuid t_uuid);

	//! \brief Remove all the attached data from this info object.
	KM_RTTI_API void clear_data();

private:
	void on_type_removed(type t_type);
	void on_token_removed(extensions::token const* t_token);

private:
	std::atomic_size_t m_usage_counter;
	std::map<uuid, info_data> m_data;
};

}
