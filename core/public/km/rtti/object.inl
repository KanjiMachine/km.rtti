//!
//! @file   km/rtti/object.inl
//! @author KanjiMachine
//! @brief  Type-erased object container.
//!

#pragma once

#include "object.h"

#include "system.h"

namespace km::rtti
{

constexpr bool object::has_local_storage()
{
	return (local_storage_size > 0);
}

template<typename T, typename>
object object::make(default_initialization_tag)
{
	object new_object;
	new_object.create<T>(default_initialization);
	return new_object;
}

template<typename T, typename>
object object::make(value_initialization_tag)
{
	object new_object;
	new_object.create<T>(value_initialization);
	return new_object;
}

template<typename T, typename>
object object::make(copy_initialization_tag, T const& t_other)
{
	object new_object;
	new_object.create<T>(copy_initialization, t_other);
	return new_object;
}

template<typename T, typename>
object object::make(move_initialization_tag, T&& t_other)
{
	object new_object;
	new_object.create<T>(move_initialization, std::move(t_other));
	return new_object;
}

template<typename T, typename>
object object::make(reference_initialization_tag, T& t_object)
{
	object new_object;
	new_object.create<T>(reference_initialization, t_object);
	return new_object;
}

template<typename T, typename>
object object::make(const_reference_initialization_tag, T const& t_object)
{
	object new_object;
	new_object.create<T>(const_reference_initialization, t_object);
	return new_object;
}

template<typename T, typename>
object object::make(volatile_reference_initialization_tag, T volatile& t_object)
{
	object new_object;
	new_object.create<T>(volatile_reference_initialization, t_object);
	return new_object;
}

template<typename T, typename>
object object::make(const_volatile_reference_initialization_tag, T const volatile& t_object)
{
	object new_object;
	new_object.create<T>(const_volatile_reference_initialization, t_object);
	return new_object;
}

inline bool object::is_empty() const
{
	return !m_type.is_valid();
}

inline type object::get_type() const
{
	return m_type;
}

inline cvr_type object::get_cvr_type() const
{
	return cvr_type{ m_type, is_const(), is_volatile(), is_reference() };
}

inline bool object::is_const() const
{
	return m_traits.has(value_trait::is_const);
}

inline bool object::is_volatile() const
{
	return m_traits.has(value_trait::is_volatile);
}

inline bool object::is_reference() const
{
	return m_traits.has(value_trait::is_reference);
}

template<typename T, typename>
T* object::cast() const
{
	type const object_type = query_type<T>();
	if constexpr (std::is_volatile_v<T>)
	{
		if constexpr (std::is_const_v<T>)
		{
			return static_cast<T*>(cast_const_volatile(object_type));
		}
		else
		{
			return static_cast<T*>(cast_volatile(object_type));
		}
	}
	else
	{
		if constexpr (std::is_const_v<T>)
		{
			return static_cast<T*>(cast_const(object_type));
		}
		else
		{
			return static_cast<T*>(cast(object_type));
		}
	}
}

template<typename T, typename>
bool object::create(default_initialization_tag)
{
	return create(default_initialization, query_type<T>());
}

template<typename T, typename>
bool object::create(value_initialization_tag)
{
	return create(value_initialization, query_type<T>());
}

template<typename T, typename>
bool object::create(copy_initialization_tag, T const& t_other)
{
	return create(copy_initialization, query_type<T>(), &t_other);
}

template<typename T, typename>
bool object::create(move_initialization_tag, T&& t_other)
{
	return create(move_initialization, query_type<T>(), &t_other);
}

template<typename T, typename>
bool object::create(reference_initialization_tag, T& t_object)
{
	type const object_type = query_type<T>();
	if constexpr (std::is_volatile_v<T>)
	{
		if constexpr (std::is_const_v<T>)
		{
			return create(const_volatile_reference_initialization, object_type, &t_object);
		}
		else
		{
			return create(volatile_reference_initialization, object_type, &t_object);
		}
	}
	else
	{
		if constexpr (std::is_const_v<T>)
		{
			return create(const_reference_initialization, object_type, &t_object);
		}
		else
		{
			return create(reference_initialization, object_type, &t_object);
		}
	}
}

template<typename T, typename>
bool object::create(const_reference_initialization_tag, T const& t_object)
{
	type const object_type = query_type<T>();
	if constexpr (std::is_volatile_v<T>)
	{
		return create(const_volatile_reference_initialization, object_type, &t_object);
	}
	else
	{
		return create(const_reference_initialization, object_type, &t_object);
	}
}

template<typename T, typename>
bool object::create(volatile_reference_initialization_tag, T volatile& t_object)
{
	type const object_type = query_type<T>();
	if constexpr (std::is_const_v<T>)
	{
		return create(const_volatile_reference_initialization, object_type, &t_object);
	}
	else
	{
		return create(volatile_reference_initialization, object_type, &t_object);
	}
}

template<typename T, typename>
bool object::create(const_volatile_reference_initialization_tag, T const volatile& t_object)
{
	return create(const_volatile_reference_initialization, query_type<T>(), &t_object);
}

template<typename T, typename>
object object::convert() const
{
	return convert(query_type<T>());
}

inline bool object::is_local() const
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

inline bool object::is_uninitialized() const
{
	return m_traits & value_trait::uninitialized;
}

}
