//!
//! @file   function.cc
//! @author KanjiMachine
//! @brief  Function identifier.
//!

#include "function.h"

// C++
#include <algorithm>
#include <array>
#include <vector>

// km.common
#include <km/span_utils.h>

#include "details/function_invocation.h"
#include "details/function_traits.h"
#include "formal_argument.h"
#include "info/function_info.h"
#include "object.h"
#include "type.h"

namespace km::rtti
{

KM_RTTI_API KM_GLOBAL_SIGNAL(signal_function_removed, (function /*t_function*/));

function::function(info::function_info* t_info) noexcept :
	m_info{ t_info }
{
}

function::function(function&& t_other) noexcept :
	m_info{ std::exchange(t_other.m_info, nullptr) }
{
}

function& function::operator=(function&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_info = std::exchange(t_other.m_info, nullptr);
	}

	return *this;
}

bool function::is_invocable() const
{
	return is_valid() && m_info->get_traits().has(info::function_trait::is_invocable);
}

bool function::is_global() const
{
	return is_valid() && !m_info->get_traits().has(info::function_trait::is_member);
}

bool function::is_member() const
{
	return is_valid() && m_info->get_traits().has(info::function_trait::is_member);
}

bool function::is_static_member() const
{
	return is_valid() && m_info->get_traits().has_all(info::function_trait::is_member | info::function_trait::is_static);
}

bool function::is_non_static_member() const
{
	return is_valid() && ((m_info->get_traits() & (info::function_trait::is_member | info::function_trait::is_static)) == info::function_trait::is_member);
}

bool function::is_const() const
{
	return is_valid() && ((m_info->get_traits() & (info::function_trait::is_member | info::function_trait::is_static | info::function_trait::is_const)) == (info::function_trait::is_member | info::function_trait::is_const));
}

bool function::is_volatile() const
{
	return is_valid() && ((m_info->get_traits() & (info::function_trait::is_member | info::function_trait::is_static | info::function_trait::is_volatile)) == (info::function_trait::is_member | info::function_trait::is_volatile));
}

bool function::is_constructor() const
{
	return is_valid() && m_info->get_traits().has_all(info::function_trait::is_member | info::function_trait::is_constructor | info::function_trait::is_static);
}

bool function::is_converting_constructor() const
{
	return is_valid() && m_info->get_traits().has_all(info::function_trait::is_member | info::function_trait::is_constructor | info::function_trait::is_static | info::function_trait::is_converter);
}

bool function::is_conversion_operator() const
{
	return is_valid() && ((m_info->get_traits() & (info::function_trait::is_member | info::function_trait::is_constructor | info::function_trait::is_static | info::function_trait::is_converter)) == (info::function_trait::is_member | info::function_trait::is_converter));
}

const_string_view function::get_name() const
{
	if (m_info)
	{
		return m_info->get_name();
	}

	return {};
}

type function::get_object_type() const
{
	if (m_info)
	{
		return m_info->get_object_type();
	}

	return {};
}

cvr_type function::get_object_cv_type() const
{
	if (m_info)
	{
		if (function_helpers::is_non_static_member(*m_info))
		{
			return cvr_type{ m_info->get_object_type(), m_info->get_traits() & info::function_trait::is_const, m_info->get_traits() & info::function_trait::is_volatile };
		}
		else
		{
			return cvr_type{ m_info->get_object_type() };
		}
	}

	return {};
}

cvr_type function::get_return_type() const
{
	if (m_info)
	{
		return m_info->get_return_type();
	}

	return {};
}

std::size_t function::get_formal_arguments_count() const
{
	if (m_info)
	{
		return m_info->get_formal_arguments().size();
	}

	return 0;
}

formal_argument function::get_formal_argument(std::size_t t_index) const
{
	if (m_info && (t_index < m_info->get_formal_arguments().size()))
	{
		return { m_info->get_formal_arguments()[t_index].data.get() };
	}

	return {};
}

std::optional<object> function::invoke(span<object const> t_arguments) const
{
	auto result = std::make_optional<object>();
	if (invoke(t_arguments, result.value()))
	{
		return result;
	}

	return std::nullopt;
}

bool function::invoke(span<object const> t_arguments, object& t_return_value) const
{
	if (is_invocable() && (is_global() || is_static_member()))
	{
		return function_helpers::invoke(
			*m_info,
			function_helpers::object_return_value{ t_return_value, m_info->get_return_type() },
			nullptr,
			t_arguments
		);
	}

	return false;
}

std::optional<object> function::invoke(object const& t_this, span<object const> t_arguments) const
{
	auto result = std::make_optional<object>();
	if (invoke(t_this, t_arguments, result.value()))
	{
		return result;
	}

	return std::nullopt;
}

bool function::invoke(object const& t_this, span<object const> t_arguments, object& t_return_value) const
{
	if (!is_non_static_member())
	{
		// t_this doesn't matter.
		return invoke(t_arguments, t_return_value);
	}

	if (is_invocable())
	{
		// Extract 'this' from t_this, matching also the cv-qualifiers.
		void const volatile* this_value = nullptr;
		if (m_info->get_traits() & info::function_trait::is_volatile)
		{
			if (m_info->get_traits() & info::function_trait::is_const)
			{
				this_value = t_this.cast_const_volatile(m_info->get_object_type());
			}
			else
			{
				this_value = t_this.cast_volatile(m_info->get_object_type());
			}
		}
		else
		{
			if (m_info->get_traits() & info::function_trait::is_const)
			{
				this_value = t_this.cast_const(m_info->get_object_type());
			}
			else
			{
				this_value = t_this.cast(m_info->get_object_type());
			}
		}

		if (this_value)
		{
			return function_helpers::invoke(
				*m_info,
				function_helpers::object_return_value{ t_return_value, m_info->get_return_type() },
				const_cast<void*>(this_value),
				t_arguments
			);
		}
		// 'this' is incompatible.
	}

	return false;
}

bool function::invoke_raw(span<void* const> t_arguments, void* t_return_value) const
{
	if (is_invocable() && (is_global() || is_static_member()))
	{
		return function_helpers::invoke_raw(
			*m_info,
			function_helpers::non_allocating_return_value{ t_return_value },
			nullptr,
			t_arguments
		);
	}

	return false;
}

bool function::invoke_raw(void* t_this, span<void* const> t_arguments, void* t_return_value) const
{
	if (!is_non_static_member())
	{
		// t_this doesn't matter.
		return invoke_raw(t_arguments, t_return_value);
	}

	if (t_this && is_invocable())
	{
		return function_helpers::invoke_raw(
			*m_info,
			function_helpers::non_allocating_return_value{ t_return_value },
			t_this,
			t_arguments
		);
	}

	return false;
}

object function::get_data(km::uuid t_uuid) const
{
	if (m_info)
	{
		return m_info->get_data(t_uuid);
	}

	return {};
}

void function::up() const noexcept
{
	if (m_info)
	{
		m_info->up();
	}
}

void function::down() const noexcept
{
	if (m_info)
	{
		m_info->down();
	}
}

}
