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

//! @brief Allocate memory for an object or an array of objects.
//! @param t_info The type info of the object to allocate memory for.
//! @param t_count How many objects to allocate memory for.
//! @return A pointer to the allocated memory block on success; nullptr otherwise.
static void* allocate(info::type_info const& t_info, std::size_t t_count)
{
	std::size_t const block_size = t_info.get_size() * t_count;
	if (t_info.get_allocator())
	{
		// Use the custom allocator.
		return t_info.get_allocator()(t_info, block_size, t_info.get_alignment());
	}
	else if (t_info.get_alignment() <= __STDCPP_DEFAULT_NEW_ALIGNMENT__)
	{
		// Use the global new operator with default alignment.
		return ::operator new(block_size);
	}
	else
	{
		// Use the global new operator with custom alignment.
		return ::operator new(block_size, std::align_val_t{ t_info.get_alignment() });
	}
}

//! @brief Deallocate memory previously allocated with allocate().
//! @param t_info The type info of the object whose memory will be dellocated.
//! @param t_data Pointer to the memory to deallocate.
//! @param t_count How many objects the memory was allocated for.
static void deallocate(info::type_info const& t_info, void* t_data, std::size_t t_count) noexcept
{
	if (t_info.get_deallocator())
	{
		// Use the custom deallocator.
		std::size_t const block_size = t_info.get_size() * t_count;
		t_info.get_deallocator()(t_info, t_data, block_size, t_info.get_alignment());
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
