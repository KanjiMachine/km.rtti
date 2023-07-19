//!
//! @file   details/allocation.h
//! @author KanjiMachine
//! @brief  Memory (de)allocation functions for types.
//!

#pragma once

// C++
#include <new>

#include "info/type_info.h"

namespace km::rtti::type_helpers
{

//! @brief Allocate memory for an object.
//! @param t_info The type info of the object to allocate memory for.
//! @return A pointer to the memory allocated for the object on success; nullptr otherwise.
static void* allocate(info::type_info const& t_info)
{
	if (t_info.get_allocator())
	{
		// Use the custom allocator.
		return t_info.get_allocator()(t_info, t_info.get_size(), t_info.get_alignment());
	}
	else if (t_info.get_alignment() <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global new operator with default alignment.
		return ::operator new(t_info.get_size());
	}
	else
	{
		// Use the global new operator with custom alignment.
		return ::operator new(t_info.get_size(), std::align_val_t{ t_info.get_alignment() });
	}
}

//! @brief Deallocate memory previously allocated with allocate().
//! @param t_info The type info of the object whose memory will be dellocated.
//! @param t_data Pointer to the memory to deallocate.
static void deallocate(info::type_info const& t_info, void* t_data)
{
	if (t_info.get_deallocator())
	{
		// Use the custom deallocator.
		t_info.get_deallocator()(t_info, t_data, t_info.get_alignment());
	}
	else if (t_info.get_alignment() <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global delete operator with default alignment.
		return ::operator delete(t_data);
	}
	else
	{
		// Use the global delete operator with custom alignment.
		return ::operator delete(t_data, std::align_val_t{ t_info.get_alignment() });
	}
}

}
