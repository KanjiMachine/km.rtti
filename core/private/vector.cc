//!
//! \file   vector.cc
//! \author KanjiMachine
//! \brief  Type-erased dynamic array (RTTI vector).
//!

#include "vector.h"

#include "assert.h"
#include "function.h"

// km.common
#include <km/format_string.h>
#include <km/span_utils.h>

namespace km::rtti
{

vector::vector() noexcept :
	m_data{},
	m_type{},
	m_traits{},
	m_size{},
	m_capacity{}
{
}

vector::vector(type t_element_type) noexcept :
	vector{}
{
	set_element_type(t_element_type);
}

vector::vector(cvr_type t_element_type) noexcept :
	vector{}
{
	set_element_cvr_type(t_element_type);
}

vector::vector(vector&& t_other) noexcept :
	m_data{ std::exchange(t_other.m_data, nullptr) },
	m_type{ std::move(t_other.m_type) },
	m_traits{ std::move(t_other.m_traits) },
	m_size{ std::exchange(t_other.m_size, 0) },
	m_capacity{ std::exchange(t_other.m_capacity, 0) }
{
}

vector::~vector()
{
	_clear_and_release_storage();
	m_type.down();
}

vector& vector::operator=(vector&& t_other) noexcept
{
	if (this != &t_other)
	{
		_clear_and_release_storage();
		m_type.down();

		m_data = std::exchange(t_other.m_data, nullptr);
		m_type = std::move(t_other.m_type);
		m_traits = std::move(t_other.m_traits);
		m_size = std::exchange(t_other.m_size, 0);
		m_capacity = std::exchange(t_other.m_capacity, 0);
	}
	return *this;
}

bool vector::set_element_type(type t_element_type) noexcept
{
	if (m_type == t_element_type)
	{
		return true;
	}

	if ((t_element_type.is_aligned() && t_element_type.is_move_constructible() && t_element_type.is_destructible()) || !t_element_type.is_valid())
	{
		_clear_and_release_storage();
		m_data = nullptr;
		m_capacity = 0;
		m_size = 0;
		_set_element_type(t_element_type);
		m_traits = values_trait::none;
		return true;
	}

	return false;
}

bool vector::set_element_cvr_type(cvr_type t_element_type) noexcept
{
	if (!t_element_type.is_volatile() && !t_element_type.is_reference())
	{
		bool const was_const = is_const();
		if (set_element_type(t_element_type.get_unqualified_type()))
		{
			if (t_element_type.is_const())
			{
				_set_const();
			}
			else if (was_const)
			{
				// Force clear the vector because we're removing constness.
				clear();
				m_traits.remove(values_trait::is_const);
			}
			return true;
		}
	}

	return false;
}

bool vector::set_const() noexcept
{
	if (is_valid())
	{
		_set_const();
		return true;
	}
	return false;
}

bool vector::clear() noexcept
{
	if (is_valid())
	{
		if (!is_empty())
		{
			_shrink(0);
		}
		return true;
	}
	return false;
}

bool vector::resize(std::size_t t_count, default_initialization_tag)
{
	if (t_count > m_size)
	{
		if (m_type.is_default_constructible())
		{
			std::size_t const old_size = m_size;
			_grow(t_count);
			_create(old_size, m_size, default_initialization);
			return true;
		}
		return false;
	}
	else if (t_count < m_size)
	{
		_shrink(t_count);
		return true;
	}
	else
	{
		return true;
	}
}

bool vector::resize(std::size_t t_count, value_initialization_tag)
{
	if (t_count > m_size)
	{
		if (m_type.is_default_constructible())
		{
			std::size_t const old_size = m_size;
			_grow(t_count);
			_create(old_size, m_size, value_initialization);
			return true;
		}
		return false;
	}
	else if (t_count < m_size)
	{
		_shrink(t_count);
		return true;
	}
	else
	{
		return true;
	}
}

bool vector::resize(std::size_t t_count, copy_initialization_tag, object const& t_value)
{
	if (t_count > m_size)
	{
		if (m_type.is_copy_constructible())
		{
			object const other_object = t_value.cast(cvr_type::const_lvalue_reference(m_type));
			void const* const other_value = other_object.get_raw_const_pointer();
			if (other_value)
			{
				std::size_t const old_size = m_size;
				_grow(t_count);
				_create(old_size, m_size, copy_initialization, other_value);
				return true;
			}
		}
		return false;
	}
	else if (t_count < m_size)
	{
		_shrink(t_count);
		return true;
	}
	else
	{
		return true;
	}
}

bool vector::resize(std::size_t t_count, copy_initialization_tag, void const* t_value)
{
	if (t_count > m_size)
	{
		if (m_type.is_copy_constructible() && t_value)
		{
			std::size_t const old_size = m_size;
			_grow(t_count);
			_create(old_size, m_size, copy_initialization, t_value);
			return true;
		}
		return false;
	}
	else if (t_count < m_size)
	{
		_shrink(t_count);
		return true;
	}
	else
	{
		return true;
	}
}

bool vector::resize(std::size_t t_count, custom_initialization_tag, span<object const> t_arguments)
{
	if (t_count > m_size)
	{
		// Find a constructor function that accepts the given arguments.
		std::vector<cvr_type> arguments_types;
		arguments_types.reserve(t_arguments.get_size());
		std::transform(
			t_arguments.cbegin(),
			t_arguments.cend(),
			std::back_inserter(arguments_types),
			[](object const& t_object) { return t_object.get_cvr_type(); }
		);

		lookup_options constexpr options = lookup_option::actual_arguments | lookup_option::default_arguments;
		function const constructor = m_type.find_constructor(to_span(arguments_types), options);
		if (constructor.is_invocable())
		{
			std::size_t const old_size = m_size;
			_grow(t_count);
			_create(old_size, m_size, custom_initialization, constructor, t_arguments);
			return true;
		}
		return false;
	}
	else if (t_count < m_size)
	{
		_shrink(t_count);
		return true;
	}
	else
	{
		return true;
	}
}

bool vector::reserve(std::size_t t_count)
{
	if (is_valid())
	{
		_reserve(t_count);
		return true;
	}
	return false;
}

bool vector::shrink_to_fit()
{
	if (m_size < m_capacity)
	{
		_reallocate_storage(m_size);
		return true;
	}
	return false;
}

bool vector::push_back(copy_initialization_tag, object const& t_value)
{
	return emplace_back(copy_initialization, t_value);
}

bool vector::push_back(copy_initialization_tag, void const* t_value)
{
	return emplace_back(copy_initialization, t_value);
}

bool vector::push_back(move_initialization_tag, object const& t_value)
{
	return emplace_back(move_initialization, t_value);
}

bool vector::push_back(move_initialization_tag, void* t_value)
{
	return emplace_back(move_initialization, t_value);
}

bool vector::emplace_back(default_initialization_tag)
{
	if (m_type.is_default_constructible())
	{
		std::size_t const old_size = m_size;
		_grow(m_size + 1);
		_create(old_size, m_size, default_initialization);
		return true;
	}
	return false;
}

bool vector::emplace_back(value_initialization_tag)
{
	if (m_type.is_default_constructible())
	{
		std::size_t const old_size = m_size;
		_grow(m_size + 1);
		_create(old_size, m_size, value_initialization);
		return true;
	}
	return false;
}

bool vector::emplace_back(copy_initialization_tag, object const& t_value)
{
	if (m_type.is_copy_constructible())
	{
		object const other_object = t_value.cast(cvr_type::const_lvalue_reference(m_type));
		void const* const other_value = other_object.get_raw_const_pointer();
		if (other_value)
		{
			std::size_t const old_size = m_size;
			_grow(m_size + 1);
			_create(old_size, m_size, copy_initialization, other_value);
			return true;
		}
	}
	return false;
}

bool vector::emplace_back(copy_initialization_tag, void const* t_value)
{
	if (m_type.is_copy_constructible() && t_value)
	{
		std::size_t const old_size = m_size;
		_grow(m_size + 1);
		_create(old_size, m_size, copy_initialization, t_value);
		return true;
	}
	return false;
}

bool vector::emplace_back(move_initialization_tag, object const& t_value)
{
	if (m_type.is_move_constructible())
	{
		object const other_object = t_value.cast(cvr_type::rvalue_reference(m_type));
		void* const other_value = other_object.get_raw_pointer();
		if (other_value)
		{
			std::size_t const old_size = m_size;
			_grow(m_size + 1);
			_create(old_size, m_size, move_initialization, other_value);
			return true;
		}
	}
	return false;
}

bool vector::emplace_back(move_initialization_tag, void* t_value)
{
	if (m_type.is_move_constructible() && t_value)
	{
		std::size_t const old_size = m_size;
		_grow(m_size + 1);
		_create(old_size, m_size, move_initialization, t_value);
		return true;
	}
	return false;
}

bool vector::emplace_back(custom_initialization_tag, span<object const> t_arguments)
{
	if (m_type.is_valid())
	{
		// Find a constructor function that accepts the given arguments.
		std::vector<cvr_type> arguments_types;
		arguments_types.reserve(t_arguments.get_size());
		std::transform(
			t_arguments.cbegin(),
			t_arguments.cend(),
			std::back_inserter(arguments_types),
			[](object const& t_object) { return t_object.get_cvr_type(); }
		);

		lookup_options constexpr options = lookup_option::actual_arguments | lookup_option::default_arguments;
		function const constructor = m_type.find_constructor(to_span(arguments_types), options);
		if (constructor.is_invocable())
		{
			std::size_t const old_size = m_size;
			_grow(m_size + 1);
			_create(old_size, m_size, custom_initialization, constructor, t_arguments);
			return true;
		}
	}
	return false;
}

bool vector::pop_back() noexcept
{
	if (!is_empty())
	{
		_shrink(m_size - 1);
		return true;
	}
	return false;
}

object vector::access_element(std::size_t t_index) const noexcept
{
	object result;
	if (t_index < m_size)
	{
		KM_RTTI_ASSERT_NOEXCEPT(m_type.is_valid() && m_data);
		void* const element_value = _get_element(t_index);
		result.create(cvr_type{ m_type, is_const() }, reference_initialization, element_value);
	}
	return result;
}

object vector::get_front() const noexcept
{
	object result;
	if (!is_empty())
	{
		KM_RTTI_ASSERT_NOEXCEPT(m_type.is_valid() && m_data);
		void* const element_value = _get_first_element();
		result.create(cvr_type{ m_type, is_const() }, reference_initialization, element_value);
	}
	return result;
}

object vector::front() const noexcept
{
	return get_front();
}

object vector::get_back() const noexcept
{
	object result;
	if (!is_empty())
	{
		KM_RTTI_ASSERT_NOEXCEPT(m_type.is_valid() && m_data);
		void* const element_value = _get_element(m_size - 1);
		result.create(cvr_type{ m_type, is_const() }, reference_initialization, element_value);
	}
	return result;
}

object vector::back() const noexcept
{
	return get_back();
}

namespace detail_vector
{

static constexpr char const* _get_initialization_tag_name(default_initialization_tag) noexcept
{
	return "default";
}

static constexpr char const* _get_initialization_tag_name(value_initialization_tag) noexcept
{
	return "value";
}

static constexpr char const* _get_initialization_tag_name(copy_initialization_tag) noexcept
{
	return "copy";
}

static constexpr char const* _get_initialization_tag_name(move_initialization_tag) noexcept
{
	return "move";
}

static constexpr char const* _get_initialization_tag_name(custom_initialization_tag) noexcept
{
	return "custom";
}

}

vector vector::copy() const
{
	vector result;
	if (m_type.is_copy_constructible())
	{
		result._set_element_type(m_type);
		if (m_size > 0)
		{
			result.m_data = result._allocate_storage(m_size);
			result.m_capacity = m_size;
			result.m_size = m_size;

			std::byte* other_element = result._get_first_element();
			std::byte const* this_element = _get_first_element();
			std::size_t const element_size = m_type.get_size();
			for (std::size_t i = m_size; i > 0; --i)
			{
				[[maybe_unused]] bool const copy_successful = m_type.create(other_element, copy_initialization, this_element);
				KM_RTTI_ASSERT(
					copy_successful,
					"km::rtti::vector: Failed to create object of type '" KM_FMT_STRING_VIEW "' via %s initialization.",
					KM_FMTARG_STRING_VIEW(m_type.get_name()),
					detail_vector::_get_initialization_tag_name(copy_initialization)
				);
				other_element += element_size;
				this_element += element_size;
			}
		}
	}
	return result;
}

object vector::operator[](std::size_t t_index) const noexcept
{
	return access_element(t_index);
}

//! \brief Get a pointer to the memory block occupied by the element at a specific index.
//! \note Precondition: The vector is valid and 0 <= index <= size().
//! \param t_index The element's index.
//! \return A pointer to the memory block of the element at t_index.
std::byte* vector::_get_element(std::size_t t_index) const noexcept
{
	return static_cast<std::byte*>(m_data) + (t_index * m_type.get_size());
}

//! \brief Get a pointer to the memory block occupied by the first element.
//! \note Precondition: The vector is non-empty.
//! \param t_index The element's index.
//! \return A pointer to the first element's memory block.
std::byte* vector::_get_first_element() const noexcept
{
	return static_cast<std::byte*>(m_data);
}

//! \brief Set the vector's element type.
//! \details This method ensures that the type is "up"-ed and "down"-ed correctly, nothing else.
//! \note Precondition: The vector is empty and t_type is a valid element type.
//! \param t_type The new element type.
void vector::_set_element_type(type t_type) noexcept
{
	m_type.down();
	m_type = t_type;
	m_type.up();
}

//! \brief Set the vector's element type to be const.
//! \note Precondition: The vector is valid.
void vector::_set_const() noexcept
{
	m_traits.add(values_trait::is_const);
}

//! \brief Initialize elements in the given index range.
//! \note Precondition: The index range is valid for the vector, and the objects in the range are uninitialized.
//! \tparam InitializationTag The initialization tag to forward to type::create().
//! \param t_from Index of the first object to initialize.
//! \param t_to One past the index of the last object to initialize.
//! \param ...t_type_create_args Additional arguments to forward to type::create() after the initialization tag.
template<typename InitializationTag, typename ...Args>
void vector::_create(std::size_t t_from, std::size_t t_to, InitializationTag, Args&& ...t_type_create_args)
{
	std::byte* element = _get_element(t_from);
	std::size_t const element_size = m_type.get_size();
	for (std::size_t i = (t_to - t_from); i > 0; --i)
	{
		[[maybe_unused]] bool const create_succeeded = m_type.create(element, InitializationTag{}, std::forward<Args>(t_type_create_args)...);
		KM_RTTI_ASSERT(
			create_succeeded,
			"km::rtti::vector: Failed to create object of type '" KM_FMT_STRING_VIEW "' via %s initialization.",
			KM_FMTARG_STRING_VIEW(m_type.get_name()),
			detail_vector::_get_initialization_tag_name(InitializationTag{})
		);
		element += element_size;
	}
}

//! \brief Destroy elements in the given index range.
//! \note Precondition: The index range is valid for the vector, and the objects in the range are initialized.
//! \param t_from Index of the first object to destroy.
//! \param t_to One past the index of the last object to destroy.
void vector::_destroy(std::size_t t_from, std::size_t t_to) noexcept
{
	std::byte* element = _get_element(t_to);
	std::size_t const element_size = m_type.get_size();
	for (std::size_t i = (t_to - t_from); i > 0; --i)
	{
		element -= element_size;
		[[maybe_unused]] bool const destroy_succeeded = m_type.destroy(element);
		KM_RTTI_ASSERT_NOEXCEPT(
			destroy_succeeded,
			"km::rtti::vector: Failed to destroy object of type '" KM_FMT_STRING_VIEW "'",
			KM_FMTARG_STRING_VIEW(m_type.get_name())
		);
	}
}

//! \brief Increase the size of this vector.
//! \note Precondition: The vector is valid, and the new size is greater than the current one.
//! \param t_size The new size.
void vector::_grow(std::size_t t_size)
{
	_reserve(t_size);
	m_size = t_size;
}

//! \brief Reduce the size of this vector.
//! \details The exceeding elements will be destroyed.
//! \note Precondition: The vector is valid, and the new size is smaller than the current one.
//! \param t_size The new size.
void vector::_shrink(std::size_t t_size) noexcept
{
	_destroy(t_size, m_size);
	m_size = t_size;
}

namespace detail_vector
{

static float round_to_even(float t_value) noexcept
{
	return std::nearbyintf(t_value * .5f) * 2.f;
}

}

//! \brief Ensure that the vector's storage can fit enough elements.
//! \details If the storage is too small, then it will be re-allocated to be at least as big as the amount of elements.
//! \note Precondition: The vector is valid.
//! \param t_count The amount of elements that the storage must be able to hold.
void vector::_reserve(std::size_t t_count)
{
	if (m_capacity < t_count)
	{
		float constexpr growth_factor = 1.5f;
		std::size_t const new_capacity = std::max(static_cast<std::size_t>(detail_vector::round_to_even(m_capacity * growth_factor)), t_count);
		_reallocate_storage(new_capacity);
	}
}

//! \brief Allocate storage.
//! \note Precondition: The vector is valid.
//! \param t_size The amount of elements that the storage must hold.
//! \return A pointer to the allocated storage it t_size > 0; nullptr otherwise.
void* vector::_allocate_storage(std::size_t t_size)
{
	void* storage = nullptr;
	if (t_size > 0)
	{
		storage = m_type.allocate(t_size);
		KM_RTTI_ASSERT(
			storage,
			"km::rtti::vector: Failed to allocate storage for %zu elements of type '" KM_FMT_STRING_VIEW "'.",
			t_size,
			KM_FMTARG_STRING_VIEW(m_type.get_name())
		);
	}
	return storage;
}

//! \brief Re-allocate the internal storage.
//! \note Precondition: The vector is valid.
//! \param t_size The amount of elements that the new storage must hold.
void vector::_reallocate_storage(std::size_t t_size)
{
	void* const new_storage = _allocate_storage(t_size);
	if (m_data)
	{
		if (new_storage)
		{
			// Move all the old elements to the new storage.
			std::size_t const element_size = m_type.get_size();
			auto new_element = static_cast<std::byte*>(new_storage);
			std::byte* old_element = _get_first_element();
			for (std::size_t i = std::min(m_size, t_size); i > 0; --i)
			{
				[[maybe_unused]] bool const move_successful = m_type.create(new_element, move_initialization, old_element);
				KM_RTTI_ASSERT(
					move_successful,
					"km::rtti::vector: Failed to create object of type '" KM_FMT_STRING_VIEW "' via %s initialization.",
					KM_FMTARG_STRING_VIEW(m_type.get_name()),
					detail_vector::_get_initialization_tag_name(move_initialization)
				);
				new_element += element_size;
				old_element += element_size;
			}
		}
		_destroy(0, m_size);
		_release_storage();
	}
	m_data = new_storage;
	m_capacity = t_size;
}

//! \brief Release the allocated storage.
//! \note Precondition: The vector must have a valid storage, and all the objects have been already destroyed.
void vector::_release_storage() noexcept
{
	[[maybe_unused]] bool const deallocate_succeeded = m_type.deallocate(m_data);
	KM_RTTI_ASSERT_NOEXCEPT(
		deallocate_succeeded,
		"km::rtti::vector: Failed to de-allocate storage for elements of type '" KM_FMT_STRING_VIEW "'.",
		KM_FMTARG_STRING_VIEW(m_type.get_name())
	);
}

//! \brief Destroy all the objects, then release the allocated storage.
//! \details The pointer to the storage is not reset.
//! \note Precondition: None.
void vector::_clear_and_release_storage() noexcept
{
	if (m_data)
	{
		_destroy(0, m_size);
		_release_storage();
	}
}

}
