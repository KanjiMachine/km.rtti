//!
//! \file   km/rtti/_cpp/functions.inl
//! \author KanjiMachine
//! \brief  RTTI implementation details - C++ global functions.
//!

#pragma once

#include "functions.h"

// C++
#include <utility>

// km.common
#include <km/constexpr_utils.h>

#include "../info/formal_argument_info.h"
#include "../info/function_info.h"
#include "../system.h"

namespace km::rtti
{

namespace detail_fun_id
{

template<std::size_t ...Indices>
constexpr auto to_char_array(const_string_view t_string, std::index_sequence<Indices...>)
{
	return std::array{ t_string[Indices]... };
}

}

template<auto F>
class _cpp_fun::fun_id::info : namespace_class
{
	static constexpr auto get_name()
	{
		constexpr std::size_t name_index = 0;
		constexpr std::size_t prefix_index = 1;
		constexpr std::size_t suffix_index = 2;
		constexpr const_string_view strings[3] = {
#if KM_COMPILER_MSVC
			to_string_view(__FUNCTION__),
			to_string_view("km::rtti::_cpp_fun::fun_id::info<&"),
			to_string_view(">::get_name")
#elif KM_COMPILER_GNU
			to_string_view(__PRETTY_FUNCTION__),
			to_string_view("static constexpr auto km::rtti::_cpp_fun::fun_id::info<F>::get_name() [with auto F = "),
			to_string_view("]")
#else
#error "Compiler not supported."
#endif
		};
		constexpr std::size_t name_length = strings[name_index].get_length();
		constexpr std::size_t prefix_length = strings[prefix_index].get_length();
		constexpr std::size_t length = name_length - prefix_length - strings[suffix_index].get_length();
		return detail_fun_id::to_char_array(strings[name_index].substring(prefix_length, length), std::make_index_sequence<length>{});
	}

	static constexpr auto name = get_name();

public:
	static void const* get_handle()
	{
		static void const* handle = _cpp_fun::fun_id::name_to_handle({ name.data(), name.size() });
		return handle;
	}
};

constexpr _cpp_fun::fun_id::fun_id() noexcept :
	m_handle{}
{
}

constexpr _cpp_fun::fun_id::fun_id(void const* m_handle) noexcept :
	m_handle{ m_handle }
{
}

constexpr _cpp_fun::fun_id::fun_id(fun_id&& t_other) noexcept :
	m_handle{ km::exchange(t_other.m_handle, nullptr) }
{
}

template<auto F, std::enable_if_t<traits::is_function_pointer_v<std::remove_reference_t<decltype(F)>>>*>
_cpp_fun::fun_id _cpp_fun::fun_id::of()
{
	return fun_id{ info<F>::get_handle() };
}

constexpr bool _cpp_fun::fun_id::is_valid() const noexcept
{
	return m_handle != nullptr;
}

inline const_string_view _cpp_fun::fun_id::to_string() const
{
	return handle_to_name(m_handle);
}

template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>*>
void _cpp_fun::fun_id::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_handle);
}

constexpr _cpp_fun::fun_id& _cpp_fun::fun_id::operator=(fun_id t_other) noexcept
{
	m_handle = km::exchange(t_other.m_handle, nullptr);
	return *this;
}

constexpr bool _cpp_fun::fun_id::operator==(fun_id t_other) const noexcept
{
	return m_handle == t_other.m_handle;
}

constexpr bool _cpp_fun::fun_id::operator!=(fun_id t_other) const noexcept
{
	return !operator==(t_other);
}

template<auto F, std::enable_if_t<traits::is_function_pointer_v<std::remove_reference_t<decltype(F)>>>*>
function _cpp_fun::get()
{
	return { get_info<F>() };
}

template<auto F>
info::function_info* _cpp_fun::get_info()
{
	static node<F> info_node;
	return info_node.lazy_get();
}

template<typename ...Types>
void _cpp_fun::init_formal_arguments_info(info::function_info& t_info, traits::type_list<Types...>)
{
	constexpr std::size_t arguments_count = traits::type_list<Types...>::size;
	if constexpr (arguments_count > 0)
	{
		std::unique_ptr<info::formal_argument_info> arguments[arguments_count];
		for (std::size_t i = 0; i < arguments_count; ++i)
		{
			arguments[i] = std::make_unique<info::formal_argument_info>(&t_info);
		}
		t_info.add_formal_arguments(arguments);

		cvr_type const arguments_types[] = { query_cvr_type<Types>()... };
		for (std::size_t i = 0; i < arguments_count; ++i)
		{
			info::formal_argument_info* const argument_info = t_info.get_formal_arguments()[i].data.get();
			argument_info->set_type(arguments_types[i]);
		}
	}
}

template<auto F, typename ...Args, std::size_t ...Indices>
operations::function_invoke _cpp_fun::make_invoke_proxy(traits::type_list<Args...>, std::index_sequence<Indices...>)
{
	using function_pointer_type = std::remove_reference_t<decltype(F)>;
	static_assert(traits::is_function_pointer_v<function_pointer_type>, "Function must be a pointer to non-member function.");

	using function_traits = traits::function_traits<function_pointer_type>;
	using function_return_type = typename function_traits::return_type;
	static_assert(std::is_same_v<traits::type_list<Args...>, typename function_traits::arguments_types>);

	return [](info::function_info const&, void* t_return_value, void* /*t_this*/, span<void* const> t_arguments) -> void const volatile*
	{
		if constexpr (std::is_void_v<function_return_type>)
		{
			// The function has no return value; return nullptr.
			F(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...);
			return nullptr;
		}
		else if constexpr (std::is_lvalue_reference_v<function_return_type>)
		{
			// Return a pointer to the referenced object.
			return &(F(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
		}
		else
		{
			// Perform in-place construction of the return value on t_return_value.
			return ::new (t_return_value) function_return_type(F(std::forward<Args>(*static_cast<std::remove_reference_t<Args>*>(t_arguments[Indices]))...));
		}
	};
}

inline _cpp_fun::basic_node::basic_node(fun_id t_id, init_function t_init_function) :
	m_info{},
	m_id{ t_id },
	m_init_function{ t_init_function }
{
}

inline _cpp_fun::basic_node::~basic_node()
{
	if (m_info)
	{
		fini();
	}
}

inline info::function_info* _cpp_fun::basic_node::lazy_get()
{
	if (m_info == nullptr)
	{
		init();
	}
	return m_info;
}

template<auto F>
_cpp_fun::node<F>::node() :
	basic_node{ fun_id::of<F>(), &node::init_info }
{
}

template<auto F>
void _cpp_fun::node<F>::init_info(info::function_info& t_info)
{
	using function_pointer_type = std::remove_reference_t<decltype(F)>;
	using function_traits = traits::function_traits<function_pointer_type>;

	t_info.set_name(fun_id::of<F>().to_string());
	t_info.set_traits(info::function_trait::is_noexcept * function_traits::is_noexcept);
	t_info.set_return_type(query_cvr_type<typename function_traits::return_type>());
	init_formal_arguments_info(t_info, typename function_traits::arguments_types{});
	t_info.set_invoke_proxy(make_invoke_proxy<F>(typename function_traits::arguments_types{}, std::make_index_sequence<function_traits::arguments_types::size>{}));
}

}
