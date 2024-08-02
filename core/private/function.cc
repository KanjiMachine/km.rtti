//!
//! \file   function.cc
//! \author KanjiMachine
//! \brief  Function identifier.
//!

#include "function.h"

// C++
#include <algorithm>
#include <array>
#include <vector>

// km.common
#include <km/span_utils.h>

#include "details/function_info_helpers.h"
#include "details/function_invocation.h"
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

bool function::is_invocable() const noexcept
{
	return is_valid() && function_info_helpers::is_invocable(*m_info);
}

bool function::is_global() const noexcept
{
	return is_valid() && function_info_helpers::is_global(*m_info);
}

bool function::is_member() const noexcept
{
	return is_valid() && function_info_helpers::is_member(*m_info);
}

bool function::is_static_member() const noexcept
{
	return is_valid() && function_info_helpers::is_static_member(*m_info);
}

bool function::is_non_static_member() const noexcept
{
	return is_valid() && function_info_helpers::is_non_static_member(*m_info);
}

bool function::is_const() const noexcept
{
	return is_valid() && function_info_helpers::is_const(*m_info);
}

bool function::is_volatile() const noexcept
{
	return is_valid() && function_info_helpers::is_volatile(*m_info);
}

bool function::is_noexcept() const noexcept
{
	return is_valid() && function_info_helpers::is_noexcept(*m_info);
}

bool function::is_constructor() const noexcept
{
	return is_valid() && function_info_helpers::is_constructor(*m_info);
}

bool function::is_converter() const noexcept
{
	return is_valid() && function_info_helpers::is_converter(*m_info);
}

bool function::is_converting_constructor() const noexcept
{
	return is_valid() && function_info_helpers::is_converting_constructor(*m_info);
}

bool function::is_conversion_operator() const noexcept
{
	return is_valid() && function_info_helpers::is_conversion_operator(*m_info);
}

const_string_view function::get_name() const noexcept
{
	if (m_info)
	{
		return m_info->get_name();
	}

	return {};
}

type function::get_object_type() const noexcept
{
	if (m_info)
	{
		return m_info->get_object_type();
	}

	return {};
}

cvr_type function::get_object_cv_type() const noexcept
{
	if (m_info)
	{
		return cvr_type{ m_info->get_object_type(), m_info->get_traits() & info::function_trait::is_const, m_info->get_traits() & info::function_trait::is_volatile };
	}

	return {};
}

cvr_type function::get_return_type() const noexcept
{
	if (m_info)
	{
		return m_info->get_return_type();
	}

	return {};
}

std::size_t function::get_formal_arguments_count() const noexcept
{
	if (m_info)
	{
		return m_info->get_formal_arguments().size();
	}

	return 0;
}

formal_argument function::get_formal_argument(std::size_t t_index) const noexcept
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
	if (is_invocable() && !function_info_helpers::is_non_static_member(*m_info))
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
		object const this_object = t_this.upcast(cvr_type{
			m_info->get_object_type(),
			m_info->get_traits().has(info::function_trait::is_const),
			m_info->get_traits().has(info::function_trait::is_volatile),
			true
		});
		void const volatile* this_value = this_object.get_raw_const_volatile_pointer();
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
	if (t_return_value && is_invocable() && !function_info_helpers::is_non_static_member(*m_info) && (t_arguments.size() == m_info->get_formal_arguments().size()))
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

	if (t_return_value && t_this && is_invocable() && (t_arguments.size() == m_info->get_formal_arguments().size()))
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
