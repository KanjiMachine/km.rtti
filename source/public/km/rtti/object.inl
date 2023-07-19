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

template<typename T>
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

template<typename T>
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

template<typename T>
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

template<typename T>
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

template<typename T>
bool object::create(const_volatile_reference_initialization_tag, T const volatile& t_object)
{
	return create(const_volatile_reference_initialization, query_type<T>(), &t_object);
}

template<typename T>
object object::convert() const
{
	return convert(query_type<T>());
}

template<typename T, typename>
object object::make_default()
{
	object new_object;
	new_object.create<T>(default_initialization);
	return new_object;
}

template<typename T, typename>
object object::make_value()
{
	object new_object;
	new_object.create<T>(value_initialization);
	return new_object;
}

template<typename T, typename>
object object::make_copy(T const& t_other)
{
	object new_object;
	new_object.create<T>(copy_initialization, t_other);
	return new_object;
}

template<typename T, typename>
object object::make_move(T&& t_other)
{
	object new_object;
	new_object.create<T>(move_initialization, std::move(t_other));
	return new_object;
}

template<typename T>
object object::make_reference(T& t_object)
{
	object new_object;
	new_object.create<T>(reference_initialization, t_object);
	return new_object;
}

template<typename T>
object object::make_const_reference(T const& t_object)
{
	object new_object;
	new_object.create<T>(const_reference_initialization, t_object);
	return new_object;
}

template<typename T>
object object::make_volatile_reference(T volatile& t_object)
{
	object new_object;
	new_object.create<T>(volatile_reference_initialization, t_object);
	return new_object;
}

template<typename T>
object object::make_const_volatile_reference(T const volatile& t_object)
{
	object new_object;
	new_object.create<T>(const_volatile_reference_initialization, t_object);
	return new_object;
}

inline bool object::is_local() const
{
	if constexpr (has_local_storage())
	{
		return m_traits & trait::local;
	}
	else
	{
		// Local storage is disabled.
		// Code invoking this function can be optimized.
		return false;
	}
}

}
