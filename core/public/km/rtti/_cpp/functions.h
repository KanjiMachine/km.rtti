//!
//! \file   km/rtti/_cpp/functions.h
//! \author KanjiMachine
//! \brief  RTTI implementation details - C++ global functions.
//!

#pragma once

// km.common
#include <km/hashing/fnv1a.h>
#include <km/hashing/functions.h>
#include <km/macro_utils.h>
#include <km/traits.h>

#include "common.h"
#include "../info/operations.h"
#include "../function.h"

namespace km::rtti::extensions
{
template<typename T>
class cpp_type_info_extender;
template<auto F>
class cpp_function_info_extender;
}

namespace km::rtti::info
{
class function_info;
}

namespace km::rtti
{

//! \brief Namespace class hosting RTTI implementation details specific to C++ functions.
class _cpp_fun : namespace_class
{
	template<typename T>
	friend class extensions::cpp_type_info_extender;
	template<auto F>
	friend class extensions::cpp_function_info_extender;

public:
	//! \brief Internal function identifier.
	//! \details Two identifiers to the same functions will be always equal even if they're obtained from different shared object modules (DLLs/DSOs).
	class fun_id
	{
		template<auto F>
		class info;

	public:
		//! \brief Construct an invalid identifier.
		constexpr fun_id() noexcept;
		constexpr fun_id(fun_id const&) = default;
		constexpr fun_id(fun_id&&) noexcept;

		//! \brief Construct an identifier for the given function.
		//! \tparam F Address of the function whose identifier will be created.
		//! \return An identifier for F.
		template<auto F, std::enable_if_t<traits::is_function_pointer_v<std::remove_reference_t<decltype(F)>>>* = nullptr>
		static fun_id of();

		//! \brief Check whether this identifier is valid or not.
		//! \return true if it's valid; false otherwise.
		constexpr bool is_valid() const noexcept;

		//! \brief Get a string with the name of the function that this identifier represents.
		//! \return A string containing name of the function if valid; an empty string otherwise.
		const_string_view to_string() const;

		//! \brief Compute the hash for this identifier.
		//! \param t_hash The hash object to use.
		template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>* = nullptr>
		void hash(Hash& t_hash) const noexcept;

		constexpr fun_id& operator=(fun_id) noexcept;
		constexpr bool operator==(fun_id) const noexcept;
		constexpr bool operator!=(fun_id) const noexcept;

	private:
		constexpr fun_id(void const* m_handle) noexcept;

		KM_RTTI_API static void const* name_to_handle(const_string_view t_name);
		KM_RTTI_API static const_string_view handle_to_name(void const* t_handle);

	private:
		void const* m_handle;
	};

public:
	//! \brief Get the RTTI identifier of a C++ global function.
	//! \tparam F The global function.
	//! \return The global function's RTTI identifier.
	template<auto F, std::enable_if_t<traits::is_function_pointer_v<std::remove_reference_t<decltype(F)>>>* = nullptr>
	static function get();

private:
	//! \brief Get the function info object for a global function.
	//! \tparam F The global function.
	//! \return A pointer to the function info object (it may be nullptr).
	template<auto F>
	static info::function_info* get_info();

	//! \brief Create the formal arguments for a function.
	//! \tparam ...Types The formal arguments' types.
	//! \param t_info The function info.
	template<typename ...Types>
	static void init_formal_arguments_info(info::function_info& t_info, traits::type_list<Types...>);

	//! \brief Create an invoke proxy function for a global function.
	//! \tparam F The global function.
	//! \return The invoke proxy function.
	template<auto F, typename ...Args, std::size_t ...Indices>
	static operations::function_invoke make_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>);

	//! \brief Basic variable node implementation.
	class basic_node : public _cpp::basic_node
	{
		//! \brief Signature of a type info initialization function.
		using init_function = void(*)(info::function_info& t_info);

	public:
		//! \brief Create a function node.
		//! \param t_id The function ID.
		//! \param t_init_function Init function that can fill the basic properties of the function info object.
		basic_node(fun_id t_id, init_function t_init_function);
		virtual ~basic_node();

		//! \brief Get the function info object managed by this node.
		//! \details If the node doesn't have a function info yet, then it will attempt to get one.
		//! \return The function info object on success; nullptr otherwise.
		info::function_info* lazy_get();

	protected:
		KM_RTTI_API virtual void init() override final;
		KM_RTTI_API virtual void fini() override final;

	private:
		info::function_info* m_info;
		fun_id m_id;
		init_function m_init_function;
	};

	//! \brief Function node implementation for a specific global function.
	//! \note The entire node class is module-local to prevent sharing between binary modules.
	//! \tparam F The function.
	template<auto F>
	class KM_MODULE_LOCAL node : public basic_node
	{
	public:
		//! \brief Create a function node for global function F.
		node();

	private:
		//! \brief Init function for the global function F.
		//! \param t_info The function info object to initialize.
		static void init_info(info::function_info& t_info);

	private:
		//! \brief Static variable that enforces the creation of the function info object during static initialization.
		//! \details The initialization of this variable ensures that the global function will be available in the global registry without having to call query_function() first,
		//! which can happen if the containing module is loaded dynamically _after_ the RTTI system's initialization.
		//! \note This variable is not referenced by any other code, so it's marked with KM_USED to avoid getting removed by compiler optimizations (it would cancel its effect).
		KM_USED inline static char m_static_init = (_cpp_fun::get_info<F>(), 0);
	};
};

namespace _cpp
{

//! \brief Get the RTTI identifier of a C++ global function.
//! \param F The function.
//! \return The global function's RTTI identifier.
template<auto F>
function get_function()
{
	return _cpp_fun::get<F>();
}

}

}

// The specialization of std::hash for km::rtti::_cpp_var::fun_id is based on FNV-1a.
template<>
struct std::hash<km::rtti::_cpp_fun::fun_id> : km::hasher<km::rtti::_cpp_fun::fun_id, km::hashing::fnv1a<std::size_t>> {};

#include "functions.inl"
