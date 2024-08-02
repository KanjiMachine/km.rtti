//!
//! \file   km/rtti/vector.h
//! \author KanjiMachine
//! \brief  Type-erased dynamic array (RTTI vector).
//!

#pragma once

// C++
#include <cstddef>

// km.common
#include <km/bit_mask.h>
#include <km/class_utils.h>
#include <km/span.h>
#include <km/traits.h>

#include "tags.h"
#include "type.h"
#include "object.h"

namespace km::rtti
{

namespace traits
{

using namespace km::traits;

//! \brief Trait class that determines if objects of a specific type can be stored inside an RTTI vector (km::rtti::vector).
//! \tparam T The type to check; reference qualifiers are ignored.
template<typename T>
struct vector_can_hold_value : std::conjunction<
	object_can_hold_value<T>,
	// No padding allowed between adjacent objects of the same type.
	// Standard-compliant C++ object types are always properly aligned.
	std::bool_constant<((sizeof(std::remove_reference_t<T>) % alignof(std::remove_reference_t<T>)) == 0)>,
	std::conditional_t<
		std::is_array_v<std::remove_reference_t<T>>,
		// Array types aren't move constructible in C++; but in RTTI they are as long as their element type is move constructible.
		std::is_move_constructible<std::remove_all_extents_t<std::remove_reference_t<T>>>,
		std::is_move_constructible<std::remove_reference_t<T>>
	>
> {};

//! \brief Compile-time constant equal to true iff objects of a specific type can be stored inside an RTTI vector (km::rtti::vector).
//! \tparam T The type to check.
template<typename T>
constexpr bool vector_can_hold_value_v = vector_can_hold_value<T>::value;

}

//! \brief Dynamic array of type-erased values of the same actual type (RTTI vector).
//! \details An RTTI vector stores its element contiguously and provides an API similar to 'std::vector'.
//! Only aligned move-constructible object types can be stored in an RTTI vector (they're called vector-friendly types).
//! This class is non-copyable in the C++ sense because its element type may be non-copyable; it's still possible to copy an RTTI vector by using the 'copy()' method.
//! An RTTI vector isn't equivalent to a vector of RTTI objects (e.g. std::vector<km::rtti::object>), for many reasons:
//! - In a vector of RTTI objects, the object themselves are contiguous, but their values might not (if their memory is dynamically allocated, then each value is allocated independently);
//! - An RTTI vector holds values of the same actual type; a vector of RTTI objects can hold objects with different value types, or even empty objects.
//! - An RTTI vector can only hold values; a vector of RTTI objects can also hold references.
class vector : no_copy
{
	//! \brief Values traits.
	enum class values_trait
	{
		//! \brief No traits.
		none = 0,
		//! \brief The values in the vector are const.
		is_const = bit_sz(0)
	};
	KM_DEFINE_CLASS_BIT_MASK_TYPE(values_traits, (values_trait))

public:
	class iterator;
	class const_iterator;
	using reverse_iterator = std::reverse_iterator<iterator>;
	using const_reverse_iterator = std::reverse_iterator<const_iterator>;

public:
	//! \brief Create an invalid vector.
	KM_RTTI_API vector() noexcept;

	//! \brief Create an empty vector.
	//! \param t_element_type The vector's element type.
	KM_RTTI_API explicit vector(type t_element_type) noexcept;

	//! \brief Create an empty vector.
	//! \param t_element_type The vector's element type.
	KM_RTTI_API explicit vector(cvr_type t_element_type) noexcept;

	//! \brief Create an empty vector.
	//! \tparam T The vector's element type.
	template<typename T, std::enable_if_t<traits::vector_can_hold_value_v<T>>* = nullptr>
	explicit vector(traits::type_identity<T>);

	KM_RTTI_API vector(vector&&) noexcept;
	KM_RTTI_API ~vector();

	//! \brief Check if this vector is valid or not.
	//! \note A valid vector has a valid element type.
	//! \return true if it's valid; false otherwise.
	bool is_valid() const noexcept;

	//! \brief Get the vector's element type.
	//! \return The vector's element type.
	type get_element_type() const noexcept;

	//! \brief Get the vector's element type, including cvr-qualifiers.
	//! \return The vector's element type with cvr-qualifiers.
	cvr_type get_element_cvr_type() const noexcept;

	//! \brief Change the vector's element type.
	//! \details If this operation changes the vector's element type, then it will clear the vector as well.
	//! This operation fails if:
	//! - The new element type is not a vector-friendly type.
	//! \param t_element_type The vector's new element type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_element_type(type t_element_type) noexcept;

	//! \brief Change the vector's element type.
	//! \details If this operation changes the vector's element type, then it will clear the vector as well.
	//! This operation fails if:
	//! - The new element type is not a vector-friendly type.
	//! \tparam T The vector's new element type.
	//! \return true on success; false otherwise.
	template<typename T, std::enable_if_t<traits::vector_can_hold_value_v<T>>* = nullptr>
	bool set_element_type();

	//! \brief Change the vector's element type.
	//! \details If this operation changes the vector's element type or removes its constness, then it will clear the vector as well.
	//! This operation fails if:
	//! - The new element type is not a vector-friendly type.
	//! - The new element type is volatile-qualified or it's a reference type.
	//! \param t_element_type The vector's new element type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_element_cvr_type(cvr_type t_element_type) noexcept;

	//! \brief Change the vector's element type.
	//! \details If this operation changes the vector's element type or removes its constness, then it will clear the vector as well.
	//! This operation fails if:
	//! - The new element type is not a vector-friendly type.
	//! - The new element type is volatile-qualified or it's a reference type.
	//! \tparam T The vector's new element type.
	//! \return true on success; false otherwise.
	template<typename T, std::enable_if_t<traits::vector_can_hold_value_v<T>>* = nullptr>
	bool set_element_cvr_type();

	//! \brief Check whether the vector's elements are const or not.
	//! \return true if they're const; false otherwise.
	bool is_const() const noexcept;

	//! \brief Set the elements in this vector to be const.
	//! \details This operation fails if:
	//! - The vector is invalid.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_const() noexcept;

	//! \brief Check if this vector is empty or not.
	//! \return true if it's empty; false otherwise.
	bool is_empty() const noexcept;

	//! \brief Check if this vector is empty or not.
	//! \return true if it's empty; false otherwise.
	bool empty() const noexcept;

	//! \brief Get the size of this vector.
	//! \return This vector's size.
	std::size_t get_size() const noexcept;

	//! \brief Get the size of this vector.
	//! \return This vector's size.
	std::size_t size() const noexcept;

	//! \brief Get the capacity of this vector (the amount of objects that can fit in the vector without the need to reallocate memory).
	//! \return This vector's capacity.
	std::size_t get_capacity() const noexcept;

	//! \brief Get the capacity of this vector (the amount of objects that can fit in the vector without the need to reallocate memory).
	//! \return This vector's capacity.
	std::size_t capacity() const noexcept;

	//! \brief Erase all the elements from this vector.
	//! \details This operation fails if:
	//! - The vector is invalid.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool clear() noexcept;

	//! \brief Resize this vector.
	//! \details New elements are default-initialized.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The new size is greater than the current size and the vector's element type is not default-constructible.
	//! \param t_count The amount of elements that the vector will contain.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool resize(std::size_t t_count, default_initialization_tag);

	//! \brief Resize this vector.
	//! \details New elements are value-initialized.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The new size is greater than the current size and the vector's element type is not default-constructible.
	//! \param t_count The amount of elements that the vector will contain.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool resize(std::size_t t_count, value_initialization_tag);

	//! \brief Resize this vector.
	//! \details New elements are copy-initialized from the argument object.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The new size is greater than the current size and the vector's element type is not copy-constructible from the argument object.
	//! \param t_count The amount of elements that the vector will contain.
	//! \param t_value Object from which the new elements will be copy-constructed.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool resize(std::size_t t_count, copy_initialization_tag, object const& t_value);

	//! \brief Resize this vector.
	//! \details New elements are copy-initialized from the argument value.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The new size is greater than the current size and the vector's element type is not copy-constructible.
	//! - The new size is greater than the current size and the argument value is nullptr.
	//! \param t_count The amount of elements that the vector will contain.
	//! \param t_value Pointer to an object of the same type as this vector's element type, from which the new elements will be copy-constructed.
	//! \return true on success; false otherwise (e.g. the vector would grow and t_value is nullptr).
	KM_RTTI_API bool resize(std::size_t t_count, copy_initialization_tag, void const* t_value);

	//! \brief Resize this vector.
	//! \details New elements are initialized by invoking a suitable constructor function that accepts the provided arguments.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The new size is greater than the current size and the vector's element type is not constructible from the provided arguments.
	//! \param t_count The amount of elements that the vector will contain.
	//! \param t_arguments Span containing the argument objects to forward to the constructor function.
	//! \return true on success; false otherwise (e.g. the vector would grow and no suitable constructor was found).
	KM_RTTI_API bool resize(std::size_t t_count, custom_initialization_tag, span<object const> t_arguments);

	//! \brief Increase the capacity of this vector.
	//! \details If a value less than the current capacity is provided, then nothing happens.
	//! This operation fails if:
	//! - The vector is invalid.
	//! \param t_count The new capacity value.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool reserve(std::size_t t_count);

	//! \brief Reduce the vector's capacity to match its current size.
	//! \details If this vector's capacity is equal to its size, then nothing happens.
	//! This operation fails if:
	//! - The vector is invalid.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool shrink_to_fit();

	//! \brief Push a new element at the end of this vector.
	//! \details The new element is copy-initialized from the argument object.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not copy-constructible from the argument object.
	//! \param t_value Object from which the new element will be copy-constructed.
	//! \return true on success; false otherwise (e.g. t_value is not convertible (via object::cast()) to this vector's element type).
	KM_RTTI_API bool push_back(copy_initialization_tag, object const& t_value);

	//! \brief Push a new element at the end of this vector.
	//! \details The new element is copy-initialized from the argument value.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not copy-constructible.
	//! - The argument value is nullptr.
	//! \param t_value Pointer to an object of the same type as this vector's element type, from which the new elements will be copy-constructed.
	//! \return true on success; false otherwise (e.g. t_value is nullptr).
	KM_RTTI_API bool push_back(copy_initialization_tag, void const* t_value);

	//! \brief Push a new element at the end of this vector.
	//! \details The new element is move-initialized from the argument object.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not move-constructible from the argument object.
	//! \param t_value Object from which the new element will be move-constructed.
	//! \return true on success; false otherwise (e.g. t_value is not convertible (via object::cast()) to this vector's element type).
	KM_RTTI_API bool push_back(move_initialization_tag, object const& t_value);

	//! \brief Push a new element at the end of this vector.
	//! \details The new element is move-initialized from the argument value.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not move-constructible.
	//! - The argument value is nullptr.
	//! \param t_value Pointer to an object of the same type as this vector's element type, from which the new element will be move-constructed.
	//! \return true on success; false otherwise (e.g. t_value is nullptr).
	KM_RTTI_API bool push_back(move_initialization_tag, void* t_value);

	//! \brief Append a new element to this vector.
	//! \details The new element is default-initialized.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not default-constructible.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool emplace_back(default_initialization_tag);

	//! \brief Append a new element to this vector.
	//! \details The new element is value-initialized.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not default-constructible.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool emplace_back(value_initialization_tag);

	//! \brief Append a new element to this vector.
	//! \details The new element is copy-initialized from the argument object.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not copy-constructible from the argument object.
	//! \param t_value Object from which the new element will be copy-constructed.
	//! \return true on success; false otherwise (e.g. t_value is not convertible (via object::cast()) to this vector's element type).
	KM_RTTI_API bool emplace_back(copy_initialization_tag, object const& t_element);

	//! \brief Append a new element to this vector.
	//! \details The new element is copy-initialized from the argument value.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not copy-constructible.
	//! - The argument value is nullptr.
	//! \param t_value Pointer to an object of the same type as this vector's element type, from which the new elements will be copy-constructed.
	//! \return true on success; false otherwise (e.g. t_value is nullptr).
	KM_RTTI_API bool emplace_back(copy_initialization_tag, void const* t_element);

	//! \brief Append a new element to this vector.
	//! \details The new element is move-initialized from the argument object.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not move-constructible from the argument object.
	//! \param t_value Object from which the new element will be move-constructed.
	//! \return true on success; false otherwise (e.g. t_value is not convertible (via object::cast()) to this vector's element type).
	KM_RTTI_API bool emplace_back(move_initialization_tag, object const& t_element);

	//! \brief Append a new element to this vector.
	//! \details The new element is move-initialized from the argument value.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not move-constructible.
	//! - The argument value is nullptr.
	//! \param t_value Pointer to an object of the same type as this vector's element type, from which the new element will be move-constructed.
	//! \return true on success; false otherwise (e.g. t_value is nullptr).
	KM_RTTI_API bool emplace_back(move_initialization_tag, void* t_element);

	//! \brief Append a new element to this vector.
	//! \details The new element is initialized by invoking a suitable constructor function that accepts the provided arguments.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not constructible from the provided arguments.
	//! \param t_arguments Span containing the argument objects to forward to the constructor function.
	//! \return true on success; false otherwise (e.g. no suitable constructor found).
	KM_RTTI_API bool emplace_back(custom_initialization_tag, span<object const> t_arguments);

	//! \brief Remove the last element from this vector.
	//! \details This operation fails if:
	//! - The vector is invalid or empty.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool pop_back() noexcept;

	//! \brief Access an element in this vector.
	//! \details This operation fails if:
	//! - The vector is invalid or empty.
	//! - The requested index is out of range for this vector.
	//! \param t_index The index of the element to access.
	//! \return A (potentially const) reference object that refers to the element on success; an empty object otherwise.
	KM_RTTI_API object access_element(std::size_t t_index) const noexcept;

	//! \brief Access the first element of this vector.
	//! \details This operation fails if:
	//! - The vector is invalid or empty.
	//! \return A (potentially const) reference object that refers to the first element on success; an empty object otherwise.
	KM_RTTI_API object get_front() const noexcept;

	//! \brief Access the first element of this vector.
	//! \details This operation fails if:
	//! - The vector is invalid or empty.
	//! \return A (potentially const) reference object that refers to the first element on success; an empty object otherwise.
	KM_RTTI_API object front() const noexcept;

	//! \brief Access the last element of this vector.
	//! \details This operation fails if:
	//! - The vector is invalid or empty.
	//! \return A (potentially const) reference object that refers to the last element on success; an empty object otherwise.
	KM_RTTI_API object get_back() const noexcept;

	//! \brief Access the last element of this vector.
	//! \details This operation fails if:
	//! - The vector is invalid or empty.
	//! \return A (potentially const) reference object that refers to the last element on success; an empty object otherwise (e.g. empty or invalid vector).
	KM_RTTI_API object back() const noexcept;

	//! \brief Create a copy of this vector.
	//! \details The new vector's elements will be copy-constructed from this vector's elements.
	//! The new vector's element type will be non-const, regardless of the constness of this vector's element type.
	//! This operation fails if:
	//! - The vector is invalid.
	//! - The vector's element type is not copy-constructible.
	//! \return A copy of this vector with non-const elements on success; an invalid vector otherwise.
	KM_RTTI_API vector copy() const;

	iterator begin() const noexcept;
	iterator end() const noexcept;
	const_iterator cbegin() const noexcept;
	const_iterator cend() const noexcept;
	reverse_iterator rbegin() const noexcept;
	reverse_iterator rend() const noexcept;
	const_reverse_iterator crbegin() const noexcept;
	const_reverse_iterator crend() const noexcept;
	KM_RTTI_API vector& operator=(vector&&) noexcept;

	//! \brief Access an element in this vector.
	//! \details This operation fails if:
	//! - The vector is invalid or empty.
	//! - The requested index is out of range for this vector.
	//! \param t_index The index of the element to access.
	//! \return A (potentially const) reference object that refers to the element on success; an empty object otherwise.
	KM_RTTI_API object operator[](std::size_t t_index) const noexcept;

private:
	std::byte* _get_element(std::size_t t_index) const noexcept;
	std::byte* _get_first_element() const noexcept;
	void _set_element_type(type t_type) noexcept;
	void _set_const() noexcept;
	template<typename InitializationTag, typename ...Args>
	void _create(std::size_t t_from, std::size_t t_to, InitializationTag, Args&& ...t_type_create_args);
	void _destroy(std::size_t t_from, std::size_t t_to) noexcept;
	void _grow(std::size_t t_size);
	void _shrink(std::size_t t_size) noexcept;
	void _reserve(std::size_t t_count);
	void* _allocate_storage(std::size_t t_size);
	void _reallocate_storage(std::size_t t_size);
	void _release_storage() noexcept;
	void _clear_and_release_storage() noexcept;

private:
	void* m_data;
	type m_type;
	values_traits m_traits;
	std::size_t m_size;
	std::size_t m_capacity;
};

//! \brief RTTI vector iterator.
class vector::iterator
{
public:
	using iterator_category = std::bidirectional_iterator_tag;
	using value_type = object;
	using difference_type = std::ptrdiff_t;
	using pointer = object;
	using reference = object;

public:
	iterator(vector const& t_vector, std::size_t t_index) noexcept;
	iterator(iterator const&) noexcept = default;
	iterator(iterator&&) noexcept;
	~iterator() noexcept = default;

	iterator& operator=(iterator const&) noexcept = default;
	iterator& operator=(iterator&&) noexcept;
	bool operator==(iterator const&) const noexcept;
	bool operator!=(iterator const&) const noexcept;
	iterator operator+(difference_type) const noexcept;
	iterator& operator++() noexcept;
	iterator operator++(int) noexcept;
	iterator& operator+=(difference_type) noexcept;
	difference_type operator-(iterator) const noexcept;
	iterator operator-(difference_type) const noexcept;
	iterator& operator--() noexcept;
	iterator operator--(int) noexcept;
	iterator& operator-=(difference_type) noexcept;
	reference operator*() const noexcept;
	pointer operator->() const noexcept;

private:
	vector const* m_vector;
	std::size_t m_index;
};

//! \brief RTTI vector const iterator.
class vector::const_iterator : private iterator
{
public:
	using iterator_category = iterator::iterator_category;
	using value_type = iterator::value_type;
	using difference_type = iterator::difference_type;
	using pointer = iterator::pointer;
	using reference = iterator::reference;

public:
	using iterator::iterator;
	const_iterator(iterator const& t_it) noexcept;
	const_iterator(iterator&& t_it) noexcept;
	const_iterator(const_iterator const&) noexcept = default;
	const_iterator(const_iterator&&) noexcept;

	const_iterator& operator=(const_iterator const&) noexcept = default;
	const_iterator& operator=(const_iterator&&) noexcept;
	const_iterator& operator=(iterator const&) noexcept;
	const_iterator& operator=(iterator&&) noexcept;
	bool operator==(const_iterator const&) const noexcept;
	bool operator!=(const_iterator const&) const noexcept;
	using iterator::operator=;
	using iterator::operator+;
	using iterator::operator++;
	using iterator::operator+=;
	using iterator::operator-;
	using iterator::operator--;
	using iterator::operator-=;

	pointer operator*() const noexcept;
	reference operator->() const noexcept;
};

}

#include "vector.inl"
