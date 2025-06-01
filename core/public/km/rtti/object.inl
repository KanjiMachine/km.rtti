//!
//! \file   km/rtti/object.inl
//! \author KanjiMachine
//! \brief  Type-erased object container.
//!

#pragma once

#include "object.h"

#include "system.h"

namespace km::rtti
{

constexpr bool object::has_local_storage() noexcept
{
	return (local_storage_size > 0);
}

template<typename T, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<T>,
	std::is_default_constructible<T>
>>*>
object object::make(default_initialization_tag)
{
	object new_object;
	new_object.create<T>(default_initialization);
	return new_object;
}

template<typename T, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<T>,
	std::is_default_constructible<T>
>>*>
object object::make(value_initialization_tag)
{
	object new_object;
	new_object.create<T>(value_initialization);
	return new_object;
}

template<typename T, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<T>,
	std::is_copy_constructible<T>
>>*>
object object::make(copy_initialization_tag, T const& t_value)
{
	object new_object;
	new_object.create<T>(copy_initialization, t_value);
	return new_object;
}

template<typename T, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<std::remove_reference_t<T>>,
	std::is_rvalue_reference<T&&>,
	std::is_move_constructible<std::remove_reference_t<T>>
>>*>
object object::make(move_initialization_tag, T&& t_value)
{
	object new_object;
	new_object.create<T>(move_initialization, std::move(t_value));
	return new_object;
}

template<typename T, typename ...Args, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<T>,
	std::disjunction<std::is_constructible<T, Args...>, is_aggregate_initializable<T, Args...>>
>>*>
object object::make(native_initialization_tag, Args&& ...t_args)
{
	object new_object;
	new_object.create<T>(native_initialization, std::forward<Args>(t_args)...);
	return new_object;
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
object object::make(reference_initialization_tag, T& t_value)
{
	object new_object;
	new_object.create<T>(reference_initialization, t_value);
	return new_object;
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
object object::make(const_reference_initialization_tag, T const& t_value)
{
	object new_object;
	new_object.create<T>(const_reference_initialization, t_value);
	return new_object;
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
object object::make(volatile_reference_initialization_tag, T volatile& t_value)
{
	object new_object;
	new_object.create<T>(volatile_reference_initialization, t_value);
	return new_object;
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
object object::make(const_volatile_reference_initialization_tag, T const volatile& t_value)
{
	object new_object;
	new_object.create<T>(const_volatile_reference_initialization, t_value);
	return new_object;
}

inline bool object::is_empty() const noexcept
{
	return !m_type.is_valid();
}

inline type object::get_type() const noexcept
{
	return m_type;
}

inline cvr_type object::get_cvr_type() const noexcept
{
	return cvr_type{ m_type, is_const(), is_volatile(), is_reference() };
}

inline bool object::is_const() const noexcept
{
	return m_traits.has(value_trait::is_const);
}

inline bool object::is_volatile() const noexcept
{
	return m_traits.has(value_trait::is_volatile);
}

inline bool object::is_reference() const noexcept
{
	return m_traits.has(value_trait::is_reference);
}

template<typename T, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<T>,
	std::is_default_constructible<T>
>>*>
bool object::create(default_initialization_tag)
{
	return create(query_type<T>(), default_initialization);
}

template<typename T, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<T>,
	std::is_default_constructible<T>
>>*>
bool object::create(value_initialization_tag)
{
	return create(query_type<T>(), value_initialization);
}

template<typename T, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<T>,
	std::is_copy_constructible<T>
>>*>
bool object::create(copy_initialization_tag, T const& t_value)
{
	return create(query_type<T>(), copy_initialization, &t_value);
}

template<typename T, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<std::remove_reference_t<T>>,
	std::is_rvalue_reference<T&&>,
	std::is_move_constructible<std::remove_reference_t<T>>
>>*>
bool object::create(move_initialization_tag, T&& t_value)
{
	return create(query_type<T>(), move_initialization, &t_value);
}

template<typename T, typename ...Args, std::enable_if_t<std::conjunction_v<
	object_can_hold_value<T>,
	std::disjunction<std::is_constructible<T, Args...>, is_aggregate_initializable<T, Args...>>
>>*>
bool object::create(native_initialization_tag, Args&& ...t_args)
{
	if (!create(query_type<T>(), no_initialization))
	{
		return false;
	}
	if constexpr (std::is_aggregate_v<T>)
	{
		::new (get_raw_pointer()) T{ std::forward<Args>(t_args)... };
	}
	else
	{
		::new (get_raw_pointer()) T(std::forward<Args>(t_args)...);
	}
	set_initialized();
	if constexpr (std::is_const_v<T>)
	{
		set_const();
	}
	return true;
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
bool object::create(reference_initialization_tag, T& t_value)
{
	type const object_type = query_type<T>();
	if constexpr (std::is_volatile_v<T>)
	{
		if constexpr (std::is_const_v<T>)
		{
			return create(object_type, const_volatile_reference_initialization, &t_value);
		}
		else
		{
			return create(object_type, volatile_reference_initialization, &t_value);
		}
	}
	else
	{
		if constexpr (std::is_const_v<T>)
		{
			return create(object_type, const_reference_initialization, &t_value);
		}
		else
		{
			return create(object_type, reference_initialization, &t_value);
		}
	}
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
bool object::create(const_reference_initialization_tag, T const& t_value)
{
	type const object_type = query_type<T>();
	if constexpr (std::is_volatile_v<T>)
	{
		return create(object_type, const_volatile_reference_initialization, &t_value);
	}
	else
	{
		return create(object_type, const_reference_initialization, &t_value);
	}
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
bool object::create(volatile_reference_initialization_tag, T volatile& t_value)
{
	type const object_type = query_type<T>();
	if constexpr (std::is_const_v<T>)
	{
		return create(object_type, const_volatile_reference_initialization, &t_value);
	}
	else
	{
		return create(object_type, volatile_reference_initialization, &t_value);
	}
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
bool object::create(const_volatile_reference_initialization_tag, T const volatile& t_value)
{
	return create(query_type<T>(), const_volatile_reference_initialization, &t_value);
}

template<typename T, std::enable_if_t<object_can_hold_reference_v<T>>*>
object object::upcast() const
{
	return upcast(query_cvr_type<T>());
}

template<typename T, std::enable_if_t<object_can_hold_value_v<T>>*>
object object::convert() const
{
	return convert(query_cvr_type<T>());
}

template<typename T, std::enable_if_t<std::conditional_t<
	std::is_reference_v<T>,
	object_can_hold_reference<T>,
	object_can_hold_value<T>
>::value>*>
object object::cast() const
{
	return cast(query_cvr_type<T>());
}

template<typename T, std::enable_if_t<std::conditional_t<
	std::is_reference_v<T>,
	object_can_hold_reference<T>,
	object_can_hold_value<T>
>::value>*>
bool object::can_cast() const
{
	return can_cast(query_cvr_type<T>());
}

inline bool object::_is_local() const noexcept
{
	if constexpr (has_local_storage())
	{
		return m_traits & value_trait::local;
	}
	else
	{
		// Local storage is disabled.
		return false;
	}
}

inline bool object::_is_uninitialized() const noexcept
{
	return m_traits & value_trait::uninitialized;
}

}
