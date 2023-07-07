//!
//! @file   details/allocation.h
//! @author KanjiMachine
//! @brief  Memory (de)allocation functions.
//!

#pragma once

#include "info/type_info.h"

// C++
#include <new>

namespace km::rtti::detail_rtti
{
//! @brief Allocate memory for an object.
//! @param t_info The type info of the object to allocate memory for.
//! @return A pointer to the memory allocated for the object on success; nullptr otherwise.
static void* Allocate(info::TypeInfo const& t_info)
{
	if (t_info.GetCustomAllocator())
	{
		// Use the custom allocator.
		return t_info.GetCustomAllocator()(t_info, t_info.GetSize(), t_info.GetAlignment());
	}
	else if (t_info.GetAlignment() <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global new operator with default alignment.
		return ::operator new(t_info.GetSize());
	}
	else
	{
		// Use the global new operator with custom alignment.
		return ::operator new(t_info.GetSize(), std::align_val_t{ t_info.GetAlignment() });
	}
}

//! @brief Deallocate memory previously allocated with Allocate().
//! @param t_info The type info of the object whose memory will be dellocated.
//! @param t_pData Pointer to the memory to deallocate.
static void Deallocate(info::TypeInfo const& t_info, void* t_pData)
{
	if (t_info.GetCustomDeallocator())
	{
		// Use the custom deallocator.
		t_info.GetCustomDeallocator()(t_info, t_pData, t_info.GetAlignment());
	}
	else if (t_info.GetAlignment() <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global delete operator with default alignment.
		return ::operator delete(t_pData);
	}
	else
	{
		// Use the global delete operator with custom alignment.
		return ::operator delete(t_pData, std::align_val_t{ t_info.GetAlignment() });
	}
}
}
