//!
//! \file   km/rtti/_cpp/variables.h
//! \author KanjiMachine
//! \brief  RTTI implementation details - C++ global variables.
//!

#pragma once

// km.common
#include <km/hashing/fnv1a.h>
#include <km/hashing/functions.h>
#include <km/macro_utils.h>
#include <km/traits.h>

#include "common.h"
#include "../variable.h"

namespace km::rtti::extensions
{
template<typename T>
class cpp_type_info_extender;
template<auto V>
class cpp_variable_info_extender;
}

namespace km::rtti::info
{
class variable_info;
}

namespace km::rtti
{

//! \brief Namespace class hosting RTTI implementation details specific to C++ variables.
class _cpp_var : namespace_class
{
	template<typename T>
	friend class extensions::cpp_type_info_extender;
	template<auto V>
	friend class extensions::cpp_variable_info_extender;

public:
	//! \brief Internal variable identifier.
	//! \details Two identifiers to the same variable will be always equal even if they're obtained from different shared object modules (DLLs/DSOs).
	class var_id
	{
		template<auto V>
		class info;

	public:
		//! \brief Construct an invalid identifier.
		constexpr var_id() noexcept;

		constexpr var_id(var_id const&) = default;
		constexpr var_id(var_id&&) noexcept;

		//! \brief Construct an identifier for the given variable.
		//! \tparam V Address of the variable whose identifier will be created.
		//! \return An identifier for V.
		template<auto V, std::enable_if_t<traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>>* = nullptr>
		static var_id of();

		//! \brief Check whether this identifier is valid or not.
		//! \return true if it's valid; false otherwise.
		constexpr bool is_valid() const noexcept;

		//! \brief Get a string with the name of the variable that this identifier represents.
		//! \return A string containing name of the variable if valid; an empty string otherwise.
		const_string_view to_string() const;

		//! \brief Compute the hash for this identifier.
		//! \param t_hash The hash object to use.
		template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>* = nullptr>
		void hash(Hash& t_hash) const noexcept;

		constexpr var_id& operator=(var_id) noexcept;
		constexpr bool operator==(var_id) const noexcept;
		constexpr bool operator!=(var_id) const noexcept;

	private:
		constexpr var_id(void const* m_handle) noexcept;

		KM_RTTI_API static void const* name_to_handle(const_string_view t_name);
		KM_RTTI_API static const_string_view handle_to_name(void const* t_handle);

	private:
		void const* m_handle;
	};

public:
	//! \brief Get the RTTI identifier of a C++ global variable.
	//! \tparam V The global variable.
	//! \return The global variable's RTTI identifier.
	template<auto V, std::enable_if_t<traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>>* = nullptr>
	static variable get();

private:
	//! \brief Get the variable info object for a global variable.
	//! \tparam V The global variable.
	//! \return A pointer to the variable info object (it may be nullptr).
	template<auto V>
	static info::variable_info* get_info();

	//! \brief Global variable access proxy function.
	//! \tparam V The global variable.
	//! \param t_info The variable info object.
	//! \param t_object Pointer to the owning object (only for member variable access).
	//! \return V.
	template<auto V>
	static void const volatile* access_proxy(info::variable_info const& t_info, void const* t_object);

	//! \brief Basic variable node implementation.
	class basic_node : public _cpp::basic_node
	{
		//! \brief Signature of a type info initialization function.
		using init_function = void(*)(info::variable_info& t_info);

	public:
		//! \brief Create a variable node.
		//! \param t_id The variable ID.
		//! \param t_init_function Init function that can fill the basic properties of the variable info object.
		basic_node(var_id t_id, init_function t_init_function);
		virtual ~basic_node();

		//! \brief Get the variable info object managed by this node.
		//! \details If the node doesn't have a variable info yet, then it will attempt to get one.
		//! \return The variable info object on success; nullptr otherwise.
		info::variable_info* lazy_get();

	protected:
		KM_RTTI_API virtual void init() override final;
		KM_RTTI_API virtual void fini() override final;

	private:
		info::variable_info* m_info;
		var_id m_id;
		init_function m_init_function;
	};

	//! \brief Variable node implementation for a specific global variable.
	//! \note The entire node class is module-local to prevent sharing between binary modules.
	//! \tparam V The variable.
	template<auto V>
	class KM_MODULE_LOCAL node : public basic_node
	{
	public:
		//! \brief Create a variable node for global variable V.
		node();

	private:
		//! \brief Init function for the global variable V.
		//! \param t_info The variable info object to initialize.
		static void init_info(info::variable_info& t_info);

	private:
		//! \brief Static variable that enforces the creation of the variable info object during static initialization.
		//! \details The initialization of this variable ensures that the global variable will be available in the global registry without having to call query_variable() first,
		//! which can happen if the containing module is loaded dynamically _after_ the RTTI system's initialization.
		//! \note This variable is not referenced by any other code, so it's marked with KM_USED to avoid getting removed by compiler optimizations (it would cancel its effect).
		KM_USED inline static char m_static_init = (_cpp_var::get_info<V>(), 0);
	};
};

namespace _cpp
{

//! \brief Get the RTTI identifier of a C++ global variable.
//! \param V The variable.
//! \return The global variable's RTTI identifier.
template<auto V>
variable get_variable()
{
	return _cpp_var::get<V>();
}

}

}

// The specialization of std::hash for km::rtti::_cpp_var::var_id is based on FNV-1a.
template<>
struct std::hash<km::rtti::_cpp_var::var_id> : km::hasher<km::rtti::_cpp_var::var_id, km::hashing::fnv1a<std::size_t>> {};

#include "variables.inl"
