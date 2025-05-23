//!
//! \file   km/rtti/extensions/info_extender.h
//! \author KanjiMachine
//! \brief  Info extension mechanism.
//!

#pragma once

// km.common
#include <km/class_utils.h>
#include <km/signal.h>
#include <km/uuid.h>

#include "../data.h"

namespace km::rtti
{
class object;
}

namespace km::rtti::info
{
struct basic_info;
}

namespace km::rtti::extensions
{
class token;
}

namespace km::rtti
{

inline namespace traits
{

template<typename DataDefinition, typename ...Arguments>
struct is_data_definition_constructible_with_arguments : std::conjunction<
	is_data_definition<DataDefinition>,
	std::disjunction<
		is_aggregate_initializable<typename DataDefinition::data_type, Arguments&&...>,
		std::is_constructible<typename DataDefinition::data_type, Arguments&&...>
	>
> {};

template<typename DataDefinition, typename ...Arguments>
constexpr bool is_data_definition_constructible_with_arguments_v = is_data_definition_constructible_with_arguments<DataDefinition, Arguments...>::value;

}

namespace extensions
{

//! \brief Generic extender class for info objects.
//! \details Extenders provide a safe interface to add "extensions" to an info object and manage the ownership of such extensions.
//! Extenders might be "owning" or "non-owning": when an owning extender is deleted, all the extensions it owns will be automatically removed from the target info object.
//! Not all the information stored in an info object has an owner, so it's possible that some extensions added through the extender won't be removed upon destruction.
class info_extender
{
public:
	//! \brief Create an info extender.
	//! \param t_token The token that the extender will use.
	//! \param t_info The info object to extend.
	KM_RTTI_API explicit info_extender(token const& t_token, info::basic_info* t_info);

	KM_RTTI_API info_extender(info_extender const&);
	KM_RTTI_API info_extender(info_extender&&) noexcept;
	KM_RTTI_API ~info_extender();

	//! \brief Check if this info extender is valid or not.
	//! \details A valid info extender has an info object to extend.
	//! \return true if it's valid; false otherwise.
	KM_RTTI_API bool is_valid() const;

	//! \brief Attach data based on a data definition.
	//! \tparam DataDefinition The data definition to use.
	//! \param t_arguments Parameters to forward to the data object constructor.
	//! \return true on success; false otherwise.
	template<typename DataDefinition, typename ...Arguments, std::enable_if_t<is_data_definition_constructible_with_arguments_v<DataDefinition, Arguments... >>* = nullptr>
	bool add_data(Arguments&& ...t_arguments);

	//! \brief Attach custom data.
	//! \param t_uuid Unique identifier for the data to add.
	//! \param t_data The data's value.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool add_custom_data(uuid t_uuid, object&& t_data);

	explicit operator bool() const { return is_valid(); }

	KM_RTTI_API info_extender& operator=(info_extender const&);
	KM_RTTI_API info_extender& operator=(info_extender&&) noexcept;

protected:
	//! \brief Get the info object referenced by this extender.
	//! \note Precondition: this->is_valid().
	//! \return A reference to the info object.
	info::basic_info& get_info() const { return *m_info; }

	//! \brief Get the extension token associated to this extender.
	//! \return The extension token.
	token const& get_token() const { return *m_token; }

private:
	info::basic_info* m_info;
	token const* m_token;
};

}

}

#include "info_extender.inl"
