//!
//! @file   KM/RTTI/Object.inl
//! @author KanjiMachine
//! @brief  Type-erased object container.
//!

#pragma once

#include "Object.h"

#include "System.h"

namespace km::rtti
{
template<typename T>
T* Object::Cast() const
{
	Type const type = queryType<T>();
	if constexpr (std::is_volatile_v<T>)
	{
		if constexpr (std::is_const_v<T>)
		{
			return static_cast<T*>(ConstVolatileCast(type));
		}
		else
		{
			return static_cast<T*>(VolatileCast(type));
		}
	}
	else
	{
		if constexpr (std::is_const_v<T>)
		{
			return static_cast<T*>(ConstCast(type));
		}
		else
		{
			return static_cast<T*>(Cast(type));
		}
	}
}

template<typename T, typename>
bool Object::Create(DefaultConstructTag)
{
	return Create(kDefaultConstruct, queryType<T>());
}

template<typename T, typename>
bool Object::Create(ValueConstructTag)
{
	return Create(kValueConstruct, queryType<T>());
}

template<typename T, typename>
bool Object::Create(CopyConstructTag, T const& t_other)
{
	return Create(kCopyConstruct, queryType<T>(), &t_other);
}

template<typename T, typename>
bool Object::Create(MoveConstructTag, T&& t_other)
{
	return Create(kMoveConstruct, queryType<T>(), &t_other);
}

template<typename T>
bool Object::Create(ReferenceConstructTag, T& t_object)
{
	Type const type = queryType<T>();
	if constexpr (std::is_volatile_v<T>)
	{
		if constexpr (std::is_const_v<T>)
		{
			return Create(kConstVolatileReferenceConstruct, type, &t_object);
		}
		else
		{
			return Create(kVolatileReferenceConstruct, type, &t_object);
		}
	}
	else
	{
		if constexpr (std::is_const_v<T>)
		{
			return Create(kConstReferenceConstruct, type, &t_object);
		}
		else
		{
			return Create(kReferenceConstruct, type, &t_object);
		}
	}
}

template<typename T>
bool Object::Create(ConstReferenceConstructTag, T const& t_object)
{
	Type const type = queryType<T>();
	if constexpr (std::is_volatile_v<T>)
	{
		return Create(kConstVolatileReferenceConstruct, type, &t_object);
	}
	else
	{
		return Create(kConstReferenceConstruct, type, &t_object);
	}
}

template<typename T>
bool Object::Create(VolatileReferenceConstructTag, T volatile& t_object)
{
	Type const type = queryType<T>();
	if constexpr (std::is_const_v<T>)
	{
		return Create(kConstVolatileReferenceConstruct, type, &t_object);
	}
	else
	{
		return Create(kVolatileReferenceConstruct, type, &t_object);
	}
}

template<typename T>
bool Object::Create(ConstVolatileReferenceConstructTag, T const volatile& t_object)
{
	return Create(kConstVolatileReferenceConstruct, queryType<T>(), &t_object);
}

template<typename T>
Object Object::Convert() const
{
	return Convert(queryType<T>());
}

template<typename T, typename>
Object Object::MakeDefault()
{
	Object object;
	object.Create<T>(kDefaultConstruct);
	return object;
}

template<typename T, typename>
Object Object::MakeValue()
{
	Object object;
	object.Create<T>(kValueConstruct);
	return object;
}

template<typename T, typename>
Object Object::MakeCopy(T const& t_other)
{
	Object object;
	object.Create<T>(kCopyConstruct, t_other);
	return object;
}

template<typename T, typename>
Object Object::MakeMove(T&& t_other)
{
	Object object;
	object.Create<T>(kMoveConstruct, std::move(t_other));
	return object;
}

template<typename T>
Object Object::MakeReference(T& t_object)
{
	Object object;
	object.Create<T>(kReferenceConstruct, t_object);
	return object;
}

template<typename T>
Object Object::MakeConstReference(T const& t_object)
{
	Object object;
	object.Create<T>(kConstReferenceConstruct, t_object);
	return object;
}

template<typename T>
Object Object::MakeVolatileReference(T volatile& t_object)
{
	Object object;
	object.Create<T>(kVolatileReferenceConstruct, t_object);
	return object;
}

template<typename T>
Object Object::MakeConstVolatileReference(T const volatile& t_object)
{
	Object object;
	object.Create<T>(kConstVolatileReferenceConstruct, t_object);
	return object;
}

inline bool Object::IsLocal() const
{
	if constexpr (HasLocalStorage())
	{
		return m_traits & ETrait::Local;
	}
	else
	{
		// Local storage is disabled.
		// Code invoking this function can be optimized.
		return false;
	}
}
}
