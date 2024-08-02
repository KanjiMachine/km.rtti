//!
//! \file   km/rtti/_cpp/types.h
//! \author KanjiMachine
//! \brief  RTTI implementation details - C++ types.
//!

#pragma once

// km.common
#include <km/macro_utils.h>
#include <km/string_view.h>

// km.type_id
#include <km/type_id.h>

#include "common.h"
#include "../type.h"

namespace km::rtti::extensions
{
template<typename T>
class cpp_type_info_extender;
}

namespace km::rtti::info
{
enum class type_category : std::size_t;
class type_info;
}

namespace km::rtti
{

//! \brief Namespace class hosting RTTI implementation details specific to C++ types.
class _cpp_type : namespace_class
{
	template<typename T>
	friend class extensions::cpp_type_info_extender;

public:
	//! \brief Get the RTTI identifier of a C++ type.
	//! \tparam T The type.
	//! \return The type's RTTI identifier.
	template<typename T>
	static type get();

private:
	//! \brief Get the type info object for a type.
	//! \tparam T The type.
	//! \return A pointer to the type info object (it may be nullptr).
	template<typename T>
	static info::type_info* get_info();

	//! \brief Convert a list of types into an std::array<km::rtti::cvr_type>.
	//! \tparam ...Types The list of types.
	//! \return An std::array containing km::rtti::cvr_type identifiers corresponding to the types in Types.
	template<typename ...Types>
	static auto type_list_to_cvr_type_array(traits::type_list<Types...>);

	//! \brief Add an enumerator to an enumeration type info.
	//! \param t_info The enumeration type info.
	//! \param t_value Pointer to the enumerator's value.
	//! \param t_name The enumerator's name.
	KM_RTTI_API static void add_enumerator(info::type_info& t_info, void const* t_value, const_string_view t_name);

	//! \brief Basic type node implementation.
	class basic_node : public _cpp::basic_node
	{
		//! \brief Signature of a type info initialization function.
		using init_function = void(*)(info::type_info& t_info);

	public:
		//! \brief Create a type node.
		//! \param t_id The type ID.
		//! \param t_category The type's category.
		//! \param t_init_function Init function that can fill the basic properties of the type info object.
		basic_node(type_id t_id, info::type_category t_category, init_function t_init_function);
		virtual ~basic_node();

		//! \brief Get the type info object managed by this node.
		//! \details If the node doesn't have a type info yet, then it will attempt to get one.
		//! \return The type info object on success; nullptr otherwise.
		info::type_info* lazy_get();

	protected:
		KM_RTTI_API virtual void init() override final;
		KM_RTTI_API virtual void fini() override final;

	private:
		info::type_info* m_info;
		type_id m_id;
		info::type_category m_category;
		init_function m_init_function;
	};

	//! \brief Type node implementation for a specific type.
	//! \note The entire node class is module-local to prevent sharing between binary modules.
	//! \tparam T The type.
	template<typename T>
	class KM_MODULE_LOCAL node : public basic_node
	{
	public:
		//! \brief Create a type node for type T.
		node();

	private:
		//! \brief Get the type category of type T.
		//! \return T's type category
		static info::type_category get_category();

		//! \brief Init function for type T.
		//! \param t_info The type info object to initialize.
		static void init_info(info::type_info& t_info);

		template<typename Visitor, typename U = T, std::enable_if_t<traits::is_bounded_array_v<U>>* = nullptr>
		static void for_each_array_element(void* t_array, Visitor&& t_visitor) noexcept(noexcept(std::declval<Visitor&>()(std::declval<std::remove_all_extents_t<U>*>())));

	private:
		//! \brief Static variable that enforces the creation of the type info object during static initialization.
		//! \details The initialization of this variable ensures that the type will be available in the global registry without having to call query_type() first,
		//! which can happen if the containing module is loaded dynamically _after_ the RTTI system's initialization.
		//! \note This variable is not referenced by any other code, so it's marked with KM_USED to avoid getting removed by compiler optimizations (it would cancel its effect).
		KM_USED inline static char m_static_init = (_cpp_type::get_info<T>(), 0);
	};
};

namespace _cpp
{

//! \brief Get the RTTI identifier of a C++ type.
//! \param T The type.
//! \return The type's RTTI identifier.
template<typename T>
type get_type()
{
	return _cpp_type::get<T>();
}

}

}

#include "types.inl"
