//!
//! @file   Allocation.h
//! @author KanjiMachine
//! @brief  Memory (de)allocation functions used by Object and Type.
//!

#pragma once

#include "Info/TypeInfo.h"

// C++
#include <new>

namespace km::rtti::detail_rtti
{
//! @brief Allocate memory for an object.
//! @param t_info The type info of the object to allocate memory for.
//! @return A pointer to the memory allocated for the object on success; nullptr otherwise.
static void* Allocate(info::TypeInfo const& t_info)
{
	if (t_info.fnAllocator)
	{
		// Use the custom allocator.
		return t_info.fnAllocator(t_info, t_info.size, t_info.alignment);
	}
	else if (t_info.alignment <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global new operator with default alignment.
		return ::operator new(t_info.size);
	}
	else
	{
		// Use the global new operator with custom alignment.
		return ::operator new(t_info.size, std::align_val_t{ t_info.alignment });
	}
}

//! @brief Deallocate memory previously allocated with Allocate().
//! @param t_info The type info of the object whose memory will be dellocated.
//! @param t_pData Pointer to the memory to deallocate.
static void Deallocate(info::TypeInfo const& t_info, void* t_pData)
{
	if (t_info.fnDeallocator)
	{
		// Use the custom deallocator.
		t_info.fnDeallocator(t_info, t_pData, t_info.alignment);
	}
	else if (t_info.alignment <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global delete operator with default alignment.
		return ::operator delete(t_pData);
	}
	else
	{
		// Use the global delete operator with custom alignment.
		return ::operator delete(t_pData, std::align_val_t{ t_info.alignment });
	}
}
}
