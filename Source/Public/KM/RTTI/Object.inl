//!
//! @file   KM/RTTI/Object.inl
//! @author KanjiMachine
//! @brief  Type-erased object container.
//!

#pragma once

#include "Object.h"

#include "System.h"

// KM.Common
#include <KM/SpanUtils.h>

// C++
#include <array>

namespace km::rtti
{
template<typename T>
T* Object::Cast() const
{
	Type const type = queryType<T>();
	if constexpr (std::is_const_v<T>)
	{
		return static_cast<T*>(ConstCast(type));
	}
	else
	{
		return static_cast<T*>(Cast(type));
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

template<typename T, typename ...TArgs, typename>
bool Object::Create(CustomConstructTag, TArgs&& ...t_args)
{
	std::array<Object, sizeof...(TArgs)> const arguments{ MakeReference(std::forward<TArgs>(t_args))... };
	return Create(kCustomConstruct, queryType<T>(), ToSpan(arguments));
}

template<typename T>
bool Object::Create(ReferenceConstructTag, T& t_object)
{
	if constexpr (std::is_const_v<T>)
	{
		return Create(kConstReferenceConstruct, queryType<T>(), &t_object);
	}
	else
	{
		return Create(kReferenceConstruct, queryType<T>(), &t_object);
	}
}

template<typename T>
bool Object::Create(ConstReferenceConstructTag, T const& t_object)
{
	return Create(kConstReferenceConstruct, queryType<T>(), &t_object);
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

template<typename T, typename ...TArgs, typename>
Object Object::MakeCustom(TArgs&& ...t_args)
{
	Object object;
	object.Create<T>(kCustomConstruct, std::forward<TArgs>(t_args)...);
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
