//!
//! \file   km/rtti/_cpp/variables.inl
//! \author KanjiMachine
//! \brief  RTTI implementation details - C++ global variables.
//!

#pragma once

#include "variables.h"

// C++
#include <utility>

// km.common
#include <km/constexpr_utils.h>

#include "../info/variable_info.h"
#include "../system.h"

namespace km::rtti
{

namespace detail_var_id
{

template<std::size_t ...Indices>
constexpr auto to_char_array(const_string_view t_string, std::index_sequence<Indices...>)
{
	return std::array{ t_string[Indices]... };
}

}

template<auto V>
class _cpp_var::var_id::info : namespace_class
{
	static constexpr auto get_name()
	{
		constexpr std::size_t name_index = 0;
		constexpr std::size_t prefix_index = 1;
		constexpr std::size_t suffix_index = 2;
		constexpr const_string_view strings[3] = {
#if KM_COMPILER_MSVC
			to_string_view(__FUNCTION__),
			to_string_view("km::rtti::_cpp_var::var_id::info<&"),
			to_string_view(">::get_name")
#elif KM_COMPILER_GNU
			to_string_view(__PRETTY_FUNCTION__),
			to_string_view("static constexpr auto km::rtti::_cpp_var::var_id::info<V>::get_name() [with auto V = (& "),
			to_string_view(")]")
#else
#error "Compiler not supported."
#endif
		};
		constexpr std::size_t name_length = strings[name_index].get_length();
		constexpr std::size_t prefix_length = strings[prefix_index].get_length();
		constexpr std::size_t length = name_length - prefix_length - strings[suffix_index].get_length();
		return detail_var_id::to_char_array(strings[name_index].substring(prefix_length, length), std::make_index_sequence<length>{});
	}

	static constexpr auto name = get_name();

public:
	static void const* get_handle()
	{
		static void const* handle = _cpp_var::var_id::name_to_handle({ name.data(), name.size() });
		return handle;
	}
};

constexpr _cpp_var::var_id::var_id() noexcept :
	m_handle{}
{
}

constexpr _cpp_var::var_id::var_id(void const* m_handle) noexcept :
	m_handle{ m_handle }
{
}

constexpr _cpp_var::var_id::var_id(var_id&& t_other) noexcept :
	m_handle{ km::exchange(t_other.m_handle, nullptr) }
{
}

template<auto V, std::enable_if_t<traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>>*>
_cpp_var::var_id _cpp_var::var_id::of()
{
	return var_id{ info<V>::get_handle() };
}

constexpr bool _cpp_var::var_id::is_valid() const noexcept
{
	return m_handle != nullptr;
}

inline const_string_view _cpp_var::var_id::to_string() const
{
	return handle_to_name(m_handle);
}

template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>*>
void _cpp_var::var_id::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_handle);
}

constexpr _cpp_var::var_id& _cpp_var::var_id::operator=(var_id t_other) noexcept
{
	m_handle = km::exchange(t_other.m_handle, nullptr);
	return *this;
}

constexpr bool _cpp_var::var_id::operator==(var_id t_other) const noexcept
{
	return m_handle == t_other.m_handle;
}

constexpr bool _cpp_var::var_id::operator!=(var_id t_other) const noexcept
{
	return !operator==(t_other);
}

template<auto V, std::enable_if_t<traits::is_object_pointer_v<std::remove_reference_t<decltype(V)>>>*>
variable _cpp_var::get()
{
	return { get_info<V>() };
}

template<auto V>
info::variable_info* _cpp_var::get_info()
{
	static node<V> info_node;
	return info_node.lazy_get();
}

template<auto V>
void const volatile* _cpp_var::access_proxy(info::variable_info const& /*t_info*/, void const* /*t_object*/)
{
	return V;
}

inline _cpp_var::basic_node::basic_node(var_id t_id, init_function t_init_function) :
	m_info{},
	m_id{ t_id },
	m_init_function{ t_init_function }
{
}

inline _cpp_var::basic_node::~basic_node()
{
	if (m_info)
	{
		fini();
	}
}

inline info::variable_info* _cpp_var::basic_node::lazy_get()
{
	if (m_info == nullptr)
	{
		init();
	}
	return m_info;
}

template<auto V>
_cpp_var::node<V>::node() :
	basic_node{ var_id::of<V>(), &node::init_info }
{
}

template<auto V>
void _cpp_var::node<V>::init_info(info::variable_info& t_info)
{
	using variable_type = std::remove_pointer_t<std::remove_reference_t<decltype(V)>>;

	t_info.set_name(var_id::of<V>().to_string());
	t_info.set_type(query_cvr_type<variable_type>());
	t_info.set_access_proxy(&_cpp_var::access_proxy<V>);
}

}
