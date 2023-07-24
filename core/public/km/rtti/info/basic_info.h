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

//! @brief Info object cleanup handler interface.
class cleanup_handler
{
	friend class basic_info;

public:
	virtual ~cleanup_handler() {}

protected:
	//! @brief Cleanup handler callback.
	//! This function is invoked when the info object where this handler is registered is being destroyed.
	//! The following methods cannot be called from the implementation of this callback:
	//! - km::rtti::global_registry::query_type()
	//! - km::rtti::global_registry::query_cvr_type()
	//! - km::rtti::global_registry::query_variable()
	//! - km::rtti::global_registry::query_function()
	//! The reason behind this restriction is that an info cleanup handler is executed when the info object is destroyed,
	//! which might happen due to the RTTI system shutting down, making impossible to get identifiers with those functions.
	//! The info object doesn't own the handler object, which is never referenced again after this function is called.
	//! @param t_info The basic_info object being destroyed.
	virtual void info_cleanup_callback(basic_info& t_info) = 0;
};

//! @brief The category of an info object.
enum class info_category : std::size_t
{
	//! @brief Type info object (type_info).
	type,
	//! @brief Variable info object (variable_info).
	variable,
	//! @brief Function info object (function_info).
	function,
	//! @brief Formal argument info object (formal_argument_info).
	formal_argument
};

//! @brief Common base class for info objects.
//! It provides common mechanism for info objects, like attaching
//! arbitrary data and a mechanism to automatically cleanup references.
class KM_RTTI_API basic_info : private cleanup_handler
{
	using data_map = std::map<uuid, data>;
	using data_map_iterator = typename data_map::iterator;
	using data_map_const_iterator = typename data_map::const_iterator;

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

	//! @brief Add a cleanup handler to this info object.
	//! The registered cleanup handlers are reference-counted, so it's possible to register the same handler
	//! multiple times; in order to remove the handler completely, you mast call remove_cleanup_handler()
	//! exactly the same amount of times add_cleanup_handler() has been called.
	//! @param t_handler The handler object to add.
	//! @return true on success; false otherwise.
	bool add_cleanup_handler(cleanup_handler& t_handler);

	//! @brief Remove a cleanup handler from this info object.
	//! Even if this function returns true, it's possible that the handler is still registered (because it
	//! has been registered multiple times).
	//! @param t_handler The handler object to remove.
	//! @return true on success; false otherwise.
	bool remove_cleanup_handler(cleanup_handler& t_handler);

	//! @brief Get the info category.
	//! @return The info category.
	virtual info_category get_info_category() const = 0;

	//! @brief Remove all the extensions associated to a specific extender.
	//! @param t_owner The extender whose extensions must be removed.
	virtual void remove_extensions(extenders::info_extender const& t_owner);

	basic_info& operator=(basic_info const&) = delete;
	basic_info& operator=(basic_info&&) = delete;

protected:
	//! @brief Remove all the data attached to this info and execute the registered cleanup handlers.
	//! It's very important that derived classes implementing get_info_category() call this method inside their destructor,
	//! because it's not possible to remove data from within this class' destructor (removing data invokes get_info_category()
	//! for each attached data, and virtual dispatch for that function doesn't work at this point, leading to a crash).
	void cleanup();

private:
	data_map::iterator remove_data(data_map::const_iterator t_where);
	void remove_data_by_type(type t_type);
	bool invoke_data_handler(data const& t_data, bool t_added);

	// cleanup_handler
	virtual void info_cleanup_callback(basic_info& t_info) override final;
	// ~cleanup_handler

private:
	data_map m_data;
	std::multiset<cleanup_handler*> m_cleanup_handler;
};

}
