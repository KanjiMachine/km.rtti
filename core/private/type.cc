//!
//! @file   type.cc
//! @author KanjiMachine
//! @brief  Lightweight reference to a type info object.
//!

#include "type.h"

// C++
#include <cstring>
#include <vector>

// km.common
#include <km/span_utils.h>

#include "assert.h"
#include "formal_argument.h"
#include "function.h"
#include "object.h"
#include "variable.h"
#include "details/allocation.h"
#include "details/function_info_helpers.h"
#include "details/function_invocation.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"
#include "info/type_info.h"
#include "info/variable_info.h"

namespace km::rtti
{

KM_RTTI_API KM_GLOBAL_SIGNAL(signal_type_removed, (type /*t_type*/));

type::type(info::type_info* t_info) noexcept :
	m_info{ t_info }
{
}

type::type(type&& t_other) noexcept :
	m_info{ std::exchange(t_other.m_info, nullptr) }
{
}

type& type::operator=(type&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_info = std::exchange(t_other.m_info, nullptr);
	}
	return *this;
}

bool type::is_void() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::void_type);
}

bool type::is_arithmetic() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::arithmetic_type);
}

bool type::is_pointer() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::pointer_type);
}

bool type::is_object_pointer() const noexcept
{
	return is_pointer() && !m_info->get_pointee_type().get_unqualified_type().is_function();
}

bool type::is_function_pointer() const noexcept
{
	return is_pointer() && m_info->get_pointee_type().get_unqualified_type().is_function();
}

bool type::is_enum() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::enumeration_type);
}

bool type::is_class() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::class_type);
}

bool type::is_union() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::union_type);
}

bool type::is_function() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::function_type);
}

bool type::is_array() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::array_type);
}

bool type::is_bounded_array() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::array_type) && (m_info->get_size() > 0);
}

bool type::is_unbounded_array() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::array_type) && (m_info->get_size() == 0);
}

bool type::is_member_pointer() const noexcept
{
	return m_info && ((m_info->get_category() == info::type_category::member_object_pointer_type) || (m_info->get_category() == info::type_category::member_function_pointer_type));
}

bool type::is_member_object_pointer() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::member_object_pointer_type);
}

bool type::is_member_function_pointer() const noexcept
{
	return m_info && (m_info->get_category() == info::type_category::member_function_pointer_type);
}

bool type::is_object() const noexcept
{
	return m_info && m_info->get_traits().has(info::type_trait::object_type);
}

bool type::is_aligned() const noexcept
{
	return m_info && m_info->get_traits().has_all(info::type_trait::object_type | info::type_trait::aligned_type);
}

bool type::can_use_object_local_storage() const noexcept
{
	if constexpr (object::has_local_storage())
	{
		// An object can be stored in local storage if the following conditions are met:
		// - The type doesn't have the trait always_allocated_in_objects set (it disables the use of local storage for the type);
		// - The storage satisfies the size and alignment requirements of the type;
		// - The type is a destructible and move-constructible object type (moving object via std::move() requires local values to be move-constructed into the new object).
		return
			m_info &&
			m_info->get_traits().has_all(info::type_trait::object_type | info::type_trait::destructible | info::type_trait::move_constructible) &&
			!m_info->get_traits().has(info::type_trait::always_allocated_in_objects) &&
			(m_info->get_size() <= object::local_storage_size) &&
			(m_info->get_alignment() <= object::local_storage_alignment);
	}
	else
	{
		// Local storage is disabled.
		return false;
	}
}

const_string_view type::get_name() const noexcept
{
	if (m_info)
	{
		return m_info->get_name();
	}

	return {};
}

std::size_t type::get_size() const noexcept
{
	if (m_info)
	{
		return m_info->get_size();
	}

	return 0;
}

std::size_t type::get_alignment() const noexcept
{
	if (m_info)
	{
		return m_info->get_alignment();
	}

	return 0;
}

bool type::is_default_constructible() const noexcept
{
	return m_info && m_info->get_traits().has_all(info::type_trait::object_type | info::type_trait::default_constructible);
}

bool type::is_copy_constructible() const noexcept
{
	return m_info && m_info->get_traits().has_all(info::type_trait::object_type | info::type_trait::copy_constructible);
}

bool type::is_move_constructible() const noexcept
{
	return m_info && m_info->get_traits().has_all(info::type_trait::object_type | info::type_trait::move_constructible);
}

bool type::is_destructible() const noexcept
{
	return m_info && m_info->get_traits().has_all(info::type_trait::object_type | info::type_trait::destructible);
}

bool type::is_copy_assignable() const noexcept
{
	return m_info && m_info->get_traits().has_all(info::type_trait::object_type | info::type_trait::copy_assignable);
}

bool type::is_move_assignable() const noexcept
{
	return m_info && m_info->get_traits().has_all(info::type_trait::object_type | info::type_trait::move_assignable);
}

void* type::allocate() const
{
	if (is_destructible())
	{
		return type_helpers::allocate(*m_info, 1);
	}
	return nullptr;
}

void* type::allocate(std::size_t t_count) const
{
	if (t_count > 0)
	{
		info::type_traits const required_traits =
			info::type_trait::object_type |
			info::type_trait::destructible |
			(info::type_trait::aligned_type * (t_count > 1));
		if (m_info && m_info->get_traits().has_all(required_traits))
		{
			return type_helpers::allocate(*m_info, t_count);
		}
	}
	return nullptr;
}

bool type::deallocate(void* t_memory_block) const noexcept
{
	if (t_memory_block && is_destructible())
	{
		type_helpers::deallocate(*m_info, t_memory_block, 1);
		return true;
	}
	return false;
}

bool type::deallocate(void* t_memory_block, std::size_t t_count) const noexcept
{
	if (t_memory_block && (t_count > 0))
	{
		info::type_traits const required_traits =
			info::type_trait::object_type |
			info::type_trait::destructible |
			(info::type_trait::aligned_type * (t_count > 1));
		if (m_info && m_info->get_traits().has_all(required_traits))
		{
			type_helpers::deallocate(*m_info, t_memory_block, t_count);
			return true;
		}
	}
	return false;
}

bool type::create(void* t_memory_block, default_initialization_tag) const
{
	if (t_memory_block && is_default_constructible())
	{
		// Invoke the custom default constructor if available.
		if (operations::default_constructor const constructor = m_info->get_default_constructor())
		{
			constructor(*m_info, t_memory_block, false);
		}
		// Nothing to do for trivially default constructible types.
		return true;
	}
	return false;
}

bool type::create(void* t_memory_block, value_initialization_tag) const
{
	if (t_memory_block && is_default_constructible())
	{
		// Invoke the custom default constructor if available.
		if (operations::default_constructor const constructor = m_info->get_default_constructor())
		{
			constructor(*m_info, t_memory_block, true);
		}
		else
		{
			// Use std::memset() for trivially default constructible types.
			std::memset(t_memory_block, 0, m_info->get_size());
		}
		return true;
	}
	return false;
}

bool type::create(void* t_memory_block, copy_initialization_tag, object const& t_other) const
{
	if (t_memory_block && is_copy_constructible())
	{
		object const other_object = t_other.cast(cvr_type::const_lvalue_reference(*this));
		void const* const other_value = other_object.get_raw_const_pointer();
		if (other_value)
		{
			_create_copy(t_memory_block, other_value);
			return true;
		}
	}
	return false;
}

bool type::create(void* t_memory_block, copy_initialization_tag, void const* t_other) const
{
	if (t_memory_block && t_other && is_copy_constructible())
	{
		_create_copy(t_memory_block, t_other);
		return true;
	}
	return false;
}

void type::_create_copy(void* t_memory_block, void const* t_other) const
{
	// Invoke the custom copy constructor if available.
	if (operations::copy_constructor const constructor = m_info->get_copy_constructor())
	{
		constructor(*m_info, t_memory_block, t_other);
	}
	else
	{
		// Use std::memcpy() for trivially copy constructible types.
		std::memcpy(t_memory_block, t_other, m_info->get_size());
	}
}

bool type::create(void* t_memory_block, move_initialization_tag, object const& t_other) const
{
	if (t_memory_block && is_move_constructible())
	{
		object const other_object = t_other.cast(cvr_type::rvalue_reference(*this));
		void* const other_value = other_object.get_raw_pointer();
		if (other_value)
		{
			_create_move(t_memory_block, other_value);
			return true;
		}
	}
	return false;
}

bool type::create(void* t_memory_block, move_initialization_tag, void* t_other) const noexcept
{
	if (t_memory_block && t_other && is_move_constructible())
	{
		_create_move(t_memory_block, t_other);
		return true;
	}
	return false;
}

void type::_create_move(void* t_memory_block, void* t_other) const noexcept
{
	// Invoke the custom move constructor if available.
	if (operations::move_constructor const constructor = m_info->get_move_constructor())
	{
		constructor(*m_info, t_memory_block, t_other);
	}
	else
	{
		// Use std::memcpy() for trivially move constructible types.
		std::memcpy(t_memory_block, t_other, m_info->get_size());
	}
}

bool type::create(void* t_memory_block, custom_initialization_tag, span<object const> t_args) const
{
	if (t_memory_block && is_destructible())
	{
		// Search for a constructor function compatible with the arguments types.
		std::vector<cvr_type> argument_types;
		argument_types.reserve(t_args.get_size());
		std::transform(
			t_args.cbegin(),
			t_args.cend(),
			std::back_inserter(argument_types),
			[](object const& t_object) { return t_object.get_cvr_type(); });

		function const constructor = find_constructor(to_span(argument_types), lookup_option::actual_arguments | lookup_option::default_arguments);
		argument_types.clear();
		if (constructor)
		{
			// Invoke the constructor.
			return function_helpers::invoke(
				*constructor.m_info,
				function_helpers::non_allocating_return_value{ t_memory_block },
				nullptr,
				t_args
			);
		}
		// A suitable constructor was not found.
	}
	return false;
}

bool type::destroy(void* t_object) const noexcept
{
	if (t_object && is_destructible())
	{
		// Invoke the custom destructor if available.
		if (operations::destructor const destructor = m_info->get_destructor())
		{
			destructor(*m_info, t_object);
		}
		// Nothing to do for trivially destructible types.
		return true;
	}
	return false;
}

bool type::assign(void* t_object, copy_initialization_tag, object const& t_other) const
{
	if (t_object && is_copy_assignable())
	{
		object const other_object = t_other.cast(cvr_type::const_lvalue_reference(*this));
		void const* const other_value = other_object.get_raw_const_pointer();
		if (other_value)
		{
			_assign_copy(t_object, other_value);
			return true;
		}
	}
	return false;
}

bool type::assign(void* t_object, copy_initialization_tag, void const* t_other) const
{
	if (t_object && t_other && is_copy_assignable())
	{
		_assign_copy(t_object, t_other);
		return true;
	}
	return false;
}

void type::_assign_copy(void* t_object, void const* t_other) const
{
	if (operations::copy_assignment_operator assignment_operator = m_info->get_copy_assignment_operator())
	{
		// Use copy assignment operator.
		assignment_operator(*m_info, t_object, t_other);
	}
	else
	{
		// The type is trivially copy assignable; use std::memcpy.
		// Guard against self-assignment.
		if (t_object != t_other)
		{
			std::memcpy(t_object, t_other, m_info->get_size());
		}
	}
}

bool type::assign(void* t_object, move_initialization_tag, object const& t_other) const
{
	if (t_object && is_move_assignable())
	{
		object const other_object = t_other.cast(cvr_type::rvalue_reference(*this));
		void* const other_value = other_object.get_raw_pointer();
		if (other_value)
		{
			_assign_move(t_object, other_value);
			return true;
		}
	}
	return false;
}

bool type::assign(void* t_object, move_initialization_tag, void* t_other) const noexcept
{
	if (t_object && t_other && is_move_assignable())
	{
		_assign_move(t_object, t_other);
		return true;
	}
	return false;
}

void type::_assign_move(void* t_object, void* t_other) const noexcept
{
	if (operations::move_assignment_operator assignment_operator = m_info->get_move_assignment_operator())
	{
		// Use move assignment operator.
		assignment_operator(*m_info, t_object, t_other);
	}
	else
	{
		// The type is trivially move assignable; use std::memcpy.
		// Guard against self-assignment.
		if (t_object != t_other)
		{
			std::memcpy(t_object, t_other, m_info->get_size());
		}
	}
}

cvr_type type::get_pointee_type() const noexcept
{
	if (is_pointer())
	{
		return m_info->get_pointee_type();
	}

	return {};
}

bool type::can_be_dereferenced() const noexcept
{
	return is_pointer() && m_info->get_pointee_type().is_valid() && (m_info->get_dereference_operator() != nullptr);
}

void* type::dereference(void const* t_pointer) const
{
	if (can_be_dereferenced() && !m_info->get_pointee_type().is_const() && !m_info->get_pointee_type().is_volatile())
	{
		return const_cast<void*>(m_info->get_dereference_operator()(*m_info, t_pointer));
	}

	return nullptr;
}

void const* type::dereference_const(void const* t_pointer) const
{
	if (can_be_dereferenced() && !m_info->get_pointee_type().is_volatile())
	{
		return const_cast<void const*>(m_info->get_dereference_operator()(*m_info, t_pointer));
	}

	return nullptr;
}

void volatile* type::dereference_volatile(void const* t_pointer) const
{
	if (can_be_dereferenced() && !m_info->get_pointee_type().is_const())
	{
		return const_cast<void volatile*>(m_info->get_dereference_operator()(*m_info, t_pointer));
	}

	return nullptr;
}

void const volatile* type::dereference_const_volatile(void const* t_pointer) const
{
	if (can_be_dereferenced())
	{
		return m_info->get_dereference_operator()(*m_info, t_pointer);
	}

	return nullptr;
}

type type::get_underlying_type() const noexcept
{
	if (is_enum())
	{
		return m_info->get_underlying_type();
	}

	return {};
}

std::size_t type::get_enumerators_count() const
{
	if (is_enum() && m_info->get_enumerator_properties_function())
	{
		std::size_t size{};
		if (m_info->get_enumerator_properties_function()(*m_info, operations::enum_property::count, 0, &size))
		{
			return size;
		}
	}

	return 0;
}

object type::get_enumerator_value(std::size_t t_index) const
{
	if (is_enum() && m_info->get_enumerator_properties_function())
	{
		object value;
		if (value.create(default_initialization, *this))
		{
			void* const value_data = value.get_raw_pointer();
			if (value_data && m_info->get_enumerator_properties_function()(*m_info, operations::enum_property::value, t_index, value_data))
			{
				return value;
			}
		}
	}

	return {};
}

const_string_view type::get_enumerator_name(std::size_t t_index) const
{
	if (is_enum() && m_info->get_enumerator_properties_function())
	{
		const_string_view name;
		if (m_info->get_enumerator_properties_function()(*m_info, operations::enum_property::name, t_index, &name))
		{
			return name;
		}
	}

	return {};
}

bool type::is_base_of(type t_type) const noexcept
{
	return t_type.is_derived_of(*this);
}

bool type::is_derived_of(type t_type) const noexcept
{
	if (is_class() && t_type.is_class())
	{
		if (*this == t_type)
		{
			// Same class.
			return true;
		}

		// Try with each base class.
		for (auto const& [base_class, type_cast] : m_info->get_base_classes())
		{
			if (base_class.is_derived_of(t_type))
			{
				return true;
			}
		}
	}

	// Not a base class.
	return false;
}

std::size_t type::get_base_classes_count() const noexcept
{
	if (is_class())
	{
		return m_info->get_base_classes().size();
	}

	return 0;
}

type type::get_base_class(std::size_t t_index) const noexcept
{
	if (is_class() && (t_index < m_info->get_base_classes().size()))
	{
		return m_info->get_base_classes()[t_index].type;
	}

	return {};
}

void* type::upcast(type t_type, void* t_object, bool t_direct_cast_only) const
{
	return const_cast<void*>(upcast(t_type, const_cast<void const*>(t_object), t_direct_cast_only));
}

void const* type::upcast(type t_type, void const* t_object, bool t_direct_cast_only) const
{
	void const* result = nullptr;
	if (_upcast(result, t_type, t_object, t_direct_cast_only))
	{
		return result;
	}

	return nullptr;
}

bool type::_upcast(void const*& t_result, type t_type, void const* t_object, bool t_direct_cast_only) const
{
	if (is_object())
	{
		if (*this == t_type)
		{
			// Upcast to same type is supported for any object type.
			t_result = t_object;
			return true;
		}
		if (is_class() && t_type.is_class())
		{
			// Try with direct base classes.
			for (auto const& [base_class, type_cast] : m_info->get_base_classes())
			{
				if (t_type == base_class)
				{
					if (type_cast)
					{
						t_result = type_cast(*m_info, t_type, false, t_object);
					}
					return true;
				}
			}

			if (!t_direct_cast_only)
			{
				// Try also with non-direct base classes.
				for (auto const& [base_class, type_cast] : m_info->get_base_classes())
				{
					if (type_cast)
					{
						if (base_class._upcast(t_result, t_type, type_cast(*m_info, base_class, false, t_object), true))
						{
							return true;
						}
					}
				}
			}

			// Not a base class.
		}
	}

	return false;
}

void* type::downcast(type t_type, void* t_object, bool t_direct_cast_only) const
{
	return const_cast<void*>(downcast(t_type, const_cast<void const*>(t_object), t_direct_cast_only));
}

void const* type::downcast(type t_type, void const* t_object, bool t_direct_cast_only) const
{
	void const* result = nullptr;
	if (_downcast(result, t_type, t_object, t_direct_cast_only))
	{
		return result;
	}

	return nullptr;
}

bool type::_downcast(void const*& t_result, type t_type, void const* t_object, bool t_direct_cast_only) const
{
	if (is_object())
	{
		if (*this == t_type)
		{
			// Downcast to same type is supported for any object type.
			t_result = t_object;
			return true;
		}
		else if (is_class() && t_type.is_class())
		{
			// Try with direct base classes of the derived type.
			for (auto const& [base_class, type_cast] : t_type.m_info->get_base_classes())
			{
				if (*this == base_class)
				{
					if (type_cast)
					{
						t_result = type_cast(*t_type.m_info, *this, true, t_object);
					}
					return true;
				}
			}

			if (!t_direct_cast_only)
			{
				// Try also with non-direct base classes of the derived type.
				for (auto const& [base_class, type_cast] : t_type.m_info->get_base_classes())
				{
					if (type_cast)
					{
						if (base_class._upcast(t_result, *this, t_object, true))
						{
							t_result = type_cast(*t_type.m_info, base_class, true, t_result);
							return true;
						}
					}
				}
			}

			// Not a derived class.
		}
	}

	return false;
}

namespace detail_type
{

// Types declared inside anonymous namespaces have internal linkage, hiding them from outside the translation unit.
namespace
{

// The functions search_variables() and search_functions() accept a "Search Result" argument (template parameter SearchResult).
// This type determines how the search results are stored and whether the search can continue or not.
// Any class that implements the "Search Result" concept must provide the following member functions:
// - void process(T const&);
//     Process a new result.
//     Element is the type being searched (either variable or function).
// - bool check_next_candidate() const;
//     This method should return true if the search should continue and evaluate the next candidate from the same class.
// - bool check_next_base_class() const;
//     This method should return true if the search should continue and evaluate the candidates in the next base class.

//! @brief Implementation of the "Search Result" concept that accepts the first candidate, then ends the search immediately.
//! @tparam T The result type.
template<typename T>
class first_result
{
public:
	first_result(T& t_value) :
		m_value{ t_value },
		m_has_value{ false }
	{
	}

	void process(T const& t_value)
	{
		m_value = t_value;
		m_has_value = true;
	}

	bool check_next_candidate() const noexcept { return !m_has_value; }

	bool check_next_base_class() const noexcept { return !m_has_value; }

private:
	T& m_value;
	bool m_has_value;
};

//! @brief Implementation of the "Search Result" concept that accepts the best value in the current class, according to a Strategy functor.
//! If a candidate is found in a class, then its base classes won't be considered.
//! @tparam Strategy A callable type compatible with the following signature: 'bool(T const& t_candidate, T const& t_best)'.
//! @tparam T The result type.
template<typename Strategy, typename T>
class best_result : private Strategy
{
public:
	template<typename ...Args>
	best_result(T& t_value, Args&& ...t_args) :
		Strategy{ std::forward<Args>(t_args)... },
		m_value{ t_value },
		m_has_value{ false }
	{
	}

	void process(T const& t_value)
	{
		if (!m_has_value || Strategy::operator()(t_value, static_cast<T const&>(m_value)))
		{
			m_value = t_value;
			m_has_value = true;
		}
	}

	constexpr bool check_next_candidate() const noexcept { return true; }

	bool check_next_base_class() const noexcept { return !m_has_value; }

private:
	T& m_value;
	bool m_has_value;
};

//! @brief Implementation of the "Search Result" concept that can accepts all the valid candidates.
//! The search is never interrupted.
//! @tparam T The result type.
template<typename T>
class multiple_result
{
public:
	multiple_result(std::vector<T>& t_values) :
		m_values{ t_values }
	{
	}

	void process(T const& t_value)
	{
		m_values.emplace_back(t_value);
	}

	constexpr bool check_next_candidate() const noexcept { return true; }

	constexpr bool check_next_base_class() const noexcept { return true; }

private:
	std::vector<T>& m_values;
};

//! @brief Less-than comparison function for cvr-qualified types.
//! This function establishes a partial order for cvr-qualified types, using the following criteria:
//! - Non-reference < reference.
//! - Non-reference types are not comparable (the function always returns false).
//! - Reference types are compared by counting their cv-qualifiers, then order them based on that.
//! @param t_left The first type to compare.
//! @param t_right The second type to compare.
//! @return true if t_left < t_right according to the described criteria; false otherwise.
static bool _cvr_less(cvr_type t_left, cvr_type t_right) noexcept
{
	if (t_right.is_reference())
	{
		if (t_left.is_reference())
		{
			auto const count_qualifiers =
				[](cvr_type const& t_type) noexcept
				{
					return static_cast<std::size_t>(t_type.is_const()) + static_cast<std::size_t>(t_type.is_volatile());
				};

			return count_qualifiers(t_left) < count_qualifiers(t_right);
		}

		return true;
	}

	return false;
}

//! @brief Strategy class that selects the function with the least qualified object type.
class least_qualified_function
{
public:
	least_qualified_function() noexcept {}

	bool operator()(function const& t_candidate, function const& t_best) const noexcept
	{
		return _cvr_less(t_candidate.get_object_cv_type(), t_best.get_object_cv_type());
	}
};

//! @brief Strategy class that selects the function with the least qualified object type and first N argument types.
class least_qualified_function_and_arguments : private least_qualified_function
{
public:
	least_qualified_function_and_arguments(span<cvr_type const> t_arguments_to_check) noexcept :
		least_qualified_function{},
		m_arguments_to_check{ t_arguments_to_check }
	{
	}

	bool operator()(function const& t_candidate, function const& t_best) const noexcept
	{
		// Check function qualifiers first.
		if (least_qualified_function::operator()(t_candidate, t_best))
		{
			return true;
		}

		if (!least_qualified_function::operator()(t_best, t_candidate))
		{
			// Check the first m_arguments_to_check arguments, and the first different argument will establish the order.
			std::size_t const count = m_arguments_to_check.get_size();
			for (std::size_t i = 0; i < count; ++i)
			{
				cvr_type const candidate_argument_type = t_candidate.get_formal_argument(i).get_type();
				cvr_type const best_argument_type = t_best.get_formal_argument(i).get_type();
				if (candidate_argument_type != best_argument_type)
				{
					type const argument_type = m_arguments_to_check[i].get_unqualified_type();
					bool const candidate_argument_type_matches = (argument_type == candidate_argument_type.get_unqualified_type());
					bool const best_argument_type_matches = (argument_type == best_argument_type.get_unqualified_type());
					if (candidate_argument_type_matches == best_argument_type_matches)
					{
						return _cvr_less(candidate_argument_type, best_argument_type);
					}
					else
					{
						// One of the two argument types requires an upcast or a conversion, while the other doesn't.
						// Select the candidate that doesn't require it.
						return candidate_argument_type_matches;
					}
				}
			}
		}

		// It's not possible to compare the two functions. Keep the current best.
		return false;
	}

private:
	span<cvr_type const> m_arguments_to_check;
};

//! @brief Strategy class that selects the converting constructor with the least qualified argument type.
class least_qualified_converting_constructor
{
public:
	least_qualified_converting_constructor() noexcept {}

	bool operator()(function const& t_candidate, function const& t_best) const noexcept
	{
		return _cvr_less(t_candidate.get_formal_argument(0).get_type(), t_best.get_formal_argument(0).get_type());
	}
};

//! @brief Strategy class that selects the conversion operator with the least qualified object type and return value type.
class least_qualified_conversion_operator : private least_qualified_function
{
public:
	least_qualified_conversion_operator() noexcept :
		least_qualified_function{}
	{
	}

	bool operator()(function const& t_candidate, function const& t_best) const noexcept
	{
		// Object type first, then return type.
		return
			least_qualified_function::operator()(t_candidate, t_best) ||
			(
				!least_qualified_function::operator()(t_best, t_candidate) &&
				_cvr_less(t_candidate.get_return_type(), t_best.get_return_type())
			);
	}
};

// The function search_functions() accepts a "Function Lookup Policy" argument (template parameter FunctionLookupPolicy).
// This type determines which values are "acceptable" for the search.
// Any class that implements the "Function Lookup Policy" concept must provide the following member function:
// - bool is_ok(info::function_info const& t_info, lookup_options t_lookup_options) const;
//     This method should return true if the function identified by t_info is "acceptable".
//     t_lookup_options can be used to customize the search even further.

//! @brief Implementation of the "Function Lookup Policy" concept that accepts functions with a specific name.
class lookup_by_name
{
public:
	explicit lookup_by_name(const_string_view t_name) noexcept :
		m_name{ t_name }
	{
	}

	bool is_ok(info::function_info const& t_info, lookup_options /*t_lookup_options*/) const noexcept
	{
		return t_info.get_name() == m_name;
	}

private:
	const_string_view m_name;
};

//! @brief Implementation of the "Function Lookup Policy" concept that accepts function with a compatible signature.
class lookup_by_arguments
{
public:
	explicit lookup_by_arguments(span<cvr_type const> t_argument_types) noexcept :
		m_argument_types{ t_argument_types }
	{
	}

	bool is_ok(info::function_info const& t_info, lookup_options t_lookup_options) const
	{
		// Check compatibility on number of arguments.
		std::size_t const arguments_count = m_argument_types.get_size();
		std::size_t const formal_arguments_count = t_info.get_formal_arguments().size();
		if (t_lookup_options & lookup_option::default_arguments)
		{
			if (arguments_count > formal_arguments_count)
			{
				// Too many arguments.
				return false;
			}

			// Make sure that default arguments are available for potentially missing arguments.
			for (std::size_t i = arguments_count; i < formal_arguments_count; ++i)
			{
				info::formal_argument_info const* const argument_info = t_info.get_formal_arguments()[i].data.get();
				KM_RTTI_ASSERT(argument_info);
				if (argument_info->get_default_value().is_empty())
				{
					// Not enough default values.
					return false;
				}
			}
		}
		else // No default arguments.
		{
			if (arguments_count != formal_arguments_count)
			{
				return false;
			}
		}

		// Check compatibility on arguments types.
		if (t_lookup_options & lookup_option::actual_arguments)
		{
			for (std::size_t i = 0; i < arguments_count; ++i)
			{
				cvr_type const argument_type = m_argument_types[i];
				cvr_type const formal_argument_type = t_info.get_formal_arguments()[i].data->get_type();
				if (!argument_type.can_cast(formal_argument_type))
				{
					return false;
				}
			}
		}
		else // Search by formal arguments type.
		{
			for (std::size_t i = 0; i < arguments_count; ++i)
			{
				cvr_type const argument_type = m_argument_types[i];
				cvr_type const formal_argument_type = t_info.get_formal_arguments()[i].data->get_type();
				// Search by formal arguments type requires an exact match.
				if (argument_type != formal_argument_type)
				{
					return false;
				}
			}
		}

		return true;
	}

private:
	span<cvr_type const> m_argument_types;
};

//! @brief Implementation of the "Function Lookup Policy" concept that accepts all the functions except non-static ones that aren't cv-compatible with 'this'.
class lookup_this
{
public:
	bool is_ok(info::function_info const& t_info, lookup_options t_lookup_options) const noexcept
	{
		return
			// Static member functions ignore const_this and volatile_this.
			(t_info.get_traits() & info::function_trait::is_static) ||
			(
				// If const_this is set, then the method must be const.
				(!(t_lookup_options & lookup_option::const_this) || (t_info.get_traits() & info::function_trait::is_const)) &&
				// If volatile_this is set, then the method must be volatile.
				(!(t_lookup_options & lookup_option::volatile_this) || (t_info.get_traits() & info::function_trait::is_volatile))
			);
	}
};

//! @brief Implementation of the "Function Lookup Policy" concept that accepts only constructor functions.
class lookup_constructor
{
public:
	bool is_ok(info::function_info const& t_info, lookup_options /*t_lookup_options*/) const noexcept
	{
		return function_info_helpers::is_constructor(t_info);
	}
};

//! @brief Implementation of the "Function Lookup Policy" concept that accepts only converting constructor functions.
class lookup_converting_constructor
{
public:
	bool is_ok(info::function_info const& t_info, lookup_options /*t_lookup_options*/) const noexcept
	{
		return function_info_helpers::is_converting_constructor(t_info);
	}
};

//! @brief Implementation of the "Function Lookup Policy" concept that accepts only conversion operator functions.
class lookup_conversion_operator
{
public:
	bool is_ok(info::function_info const& t_info, lookup_options /*t_lookup_options*/) const noexcept
	{
		return function_info_helpers::is_conversion_operator(t_info);
	}
};

//! @brief Implementation of the "Function Lookup Policy" concept that combines lookup_this and lookup_by_name.
class lookup_this_by_name : private lookup_this, private lookup_by_name
{
public:
	explicit lookup_this_by_name(const_string_view t_name) noexcept :
		lookup_this{},
		lookup_by_name{ t_name }
	{
	}

	bool is_ok(info::function_info const& t_info, lookup_options t_lookup_options) const noexcept
	{
		return
			lookup_this::is_ok(t_info, t_lookup_options) &&
			lookup_by_name::is_ok(t_info, t_lookup_options);
	}
};

//! @brief Implementation of the "Function Lookup Policy" concept that combines lookup_this_by_name and lookup_by_arguments.
class lookup_this_by_name_and_arguments : private lookup_this_by_name, private lookup_by_arguments
{
public:
	explicit lookup_this_by_name_and_arguments(const_string_view t_name, span<cvr_type const> t_argument_types) noexcept :
		lookup_this_by_name{ t_name },
		lookup_by_arguments{ t_argument_types }
	{
	}

	bool is_ok(info::function_info const& t_info, lookup_options t_lookup_options) const
	{
		return lookup_this_by_name::is_ok(t_info, t_lookup_options)
			&& lookup_by_arguments::is_ok(t_info, t_lookup_options);
	}
};


//! @brief Implementation of the "Function Lookup Policy" concept that combines lookup_constructor and lookup_by_arguments.
class lookup_constructor_by_arguments : private lookup_constructor, private lookup_by_arguments
{
public:
	explicit lookup_constructor_by_arguments(span<cvr_type const> t_argument_types) noexcept :
		lookup_constructor{},
		lookup_by_arguments{ t_argument_types }
	{
	}

	bool is_ok(info::function_info const& t_info, lookup_options t_lookup_options) const
	{
		return lookup_constructor::is_ok(t_info, t_lookup_options)
			&& lookup_by_arguments::is_ok(t_info, t_lookup_options);
	}
};

//! @brief Check if a value of a given type (the actual type) can bind to a value or reference of another type (the static type) without casting (upcasting or conversion).
//! @todo This could be a public method of 'cvr_type' (e.g. can_bind_without_cast_to()).
//! @param t_static_type The static type.
//! @param t_actual_type The actual type.
//! @return true if it can bind; false otherwise.
static bool can_bind_without_cast(cvr_type t_static_type, cvr_type t_actual_type) noexcept
{
	if (t_static_type.get_unqualified_type() == t_actual_type.get_unqualified_type())
	{
		if (t_static_type.is_reference())
		{
			// Binding to reference requires compatible cv-qualifiers.
			// In addition, non-const lvalue reference requires the actual type to be a lvalue reference as well.
			return
				(t_static_type.is_const() || (!t_actual_type.is_const() && (!t_static_type.is_lvalue_reference() || t_actual_type.is_lvalue_reference()))) &&
				(t_static_type.is_volatile() || !t_actual_type.is_volatile());
		}
		else
		{
			// Binding to value requires a copy or move.
			// This is supported only for non-volatile values (both static and actual).
			return !t_static_type.is_volatile() && !t_actual_type.is_volatile();
		}
	}

	return false;
}

//! @brief Implementation of the "Function Lookup Policy" concept that accepts only converting constructor functions that convert from a specific cvr-qualified type.
class lookup_converting_constructor_by_type : private lookup_converting_constructor
{
public:
	explicit lookup_converting_constructor_by_type(cvr_type t_type) noexcept :
		lookup_converting_constructor{},
		m_source_type{ t_type }
	{
	}

	bool is_ok(info::function_info const& t_info, lookup_options t_lookup_options) const noexcept
	{
		return
			lookup_converting_constructor::is_ok(t_info, t_lookup_options) &&
			can_bind_without_cast(t_info.get_formal_arguments()[0].data->get_type(), m_source_type);
	}

private:
	cvr_type m_source_type;
};

//! @brief Implementation of the "Function Lookup Policy" concept that accepts only conversion operator functions that are cv-compatible with 'this' and convert to a specific cvr-qualified type.
class lookup_conversion_operator_by_type : private lookup_this, private lookup_conversion_operator
{
public:
	explicit lookup_conversion_operator_by_type(cvr_type t_type) :
		lookup_this{},
		lookup_conversion_operator{},
		m_destination_type{ t_type }
	{
	}

	bool is_ok(info::function_info const& t_info, lookup_options t_lookup_options) const
	{
		return
			lookup_this::is_ok(t_info, t_lookup_options) &&
			lookup_conversion_operator::is_ok(t_info, t_lookup_options) &&
			can_bind_without_cast(m_destination_type, t_info.get_return_type());
	}

private:
	cvr_type m_destination_type;
};

//! @brief Signature of a function that extracts the type_info object from a type.
//! A pointer to the type_info object is stored inside type and it's not accessible to non-member functions.
//! This mechanism allows selected non-friend functions to access the private info.
using get_type_info_t = info::type_info const& (*)(type) noexcept;

}

//! @brief Search variables with the given name.
//! @param t_result The result object that will store the search results; different result types implement different continuation behaviours.
//! @param t_type_info The class type where the variables will be searched.
//! @param t_get_type_info A function that allows to access the type_info object pointed by a type.
//! @param t_member_variable_name The name of the function to search.
//! @param t_lookup_options Options that affect the search process.
template<typename SearchResult>
static void search_variables(SearchResult&& t_result, info::type_info const& t_type_info, get_type_info_t t_get_type_info, const_string_view t_member_variable_name, lookup_options t_lookup_options)
{
	for (auto const& [ variable_info, _ ] : t_type_info.get_variables())
	{
		if (t_result.check_next_candidate())
		{
			if (variable_info->get_name() == t_member_variable_name)
			{
				// The variable is a valid candidate.
				t_result.process(variable{ variable_info.get() });
			}
		}
		else
		{
			// Stop here.
			return;
		}
	}

	if (t_lookup_options & lookup_option::base_classes)
	{
		// Recurse into base classes.
		for (auto const& [ base_class, _ ] : t_type_info.get_base_classes())
		{
			if (t_result.check_next_base_class())
			{
				search_variables(std::forward<SearchResult>(t_result), t_get_type_info(base_class), t_get_type_info, t_member_variable_name, t_lookup_options);
			}
			else
			{
				// Stop here.
				return;
			}
		}
	}
}

//! @brief Search functions according to a lookup policy.
//! @param t_result The result object that will store the search results; different result types implement different continuation behaviours.
//! @param t_type_info The class type where the functions will be searched.
//! @param t_get_type_info A function that allows to access the type_info object pointed by a type.
//! @param t_function_lookup_policy A policy object that determines which functions will be accepted; different policy types implement different search behaviours.
//! @param t_lookup_options Options that affect the search process.
template<typename SearchResult, typename FunctionLookupPolicy>
static void search_functions(SearchResult&& t_result, info::type_info const& t_type_info, get_type_info_t t_get_type_info, FunctionLookupPolicy const& t_function_lookup_policy, lookup_options t_lookup_options)
{
	for (auto const& [ function_info, _ ] : t_type_info.get_functions())
	{
		if (t_result.check_next_candidate())
		{
			if (t_function_lookup_policy.is_ok(*function_info, t_lookup_options))
			{
				// The function is a valid candidate.
				t_result.process(function{ function_info.get() });
			}
		}
		else
		{
			// Stop here.
			return;
		}
	}

	if ((t_lookup_options & lookup_option::base_classes) && (t_type_info.get_category() == info::type_category::class_type))
	{
		// Recurse into base classes (class types only).
		for (auto const& [ base_class, _ ] : t_type_info.get_base_classes())
		{
			if (t_result.check_next_base_class())
			{
				search_functions(std::forward<SearchResult>(t_result), t_get_type_info(base_class), t_get_type_info, t_function_lookup_policy, t_lookup_options);
			}
			else
			{
				// Stop here.
				return;
			}
		}
	}
}

}

std::size_t type::get_variables_count() const noexcept
{
	if (is_class())
	{
		return m_info->get_variables().size();
	}

	return 0;
}

variable type::get_variable(std::size_t t_index) const noexcept
{
	if (is_class() && (t_index < m_info->get_variables().size()))
	{
		return { m_info->get_variables()[t_index].data.get() };
	}

	return {};
}

variable type::find_variable(const_string_view t_member_variable_name, lookup_options t_lookup_options) const
{
	variable result;
	if (is_class())
	{
		detail_type::search_variables(
			detail_type::first_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			t_member_variable_name,
			t_lookup_options);
	}
	return result;
}

std::vector<variable> type::find_variables(const_string_view t_member_variable_name, lookup_options t_lookup_options) const
{
	std::vector<variable> result;
	if (is_class())
	{
		detail_type::search_variables(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			t_member_variable_name,
			t_lookup_options);
	}
	return result;
}

std::size_t type::get_functions_count() const noexcept
{
	if (is_valid())
	{
		return m_info->get_functions().size();
	}

	return 0;
}

function type::get_function(std::size_t t_index) const noexcept
{
	if (is_valid() && (t_index < m_info->get_functions().size()))
	{
		return { m_info->get_functions()[t_index].data.get() };
	}

	return {};
}

std::vector<function> type::get_constructors() const
{
	std::vector<function> result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_constructor{},
			lookup_option::none
		);
	}
	return result;
}

std::vector<function> type::get_converting_constructors() const
{
	std::vector<function> result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_converting_constructor{},
			lookup_option::none
		);
	}
	return result;
}

std::vector<function> type::get_conversion_operators() const
{
	std::vector<function> result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_conversion_operator{},
			lookup_option::none
		);
	}
	return result;
}

function type::find_function(const_string_view t_member_function_name, lookup_options t_lookup_options) const
{
	function result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::best_result<detail_type::least_qualified_function, function>{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_this_by_name{ t_member_function_name },
			t_lookup_options
		);
	}
	return result;
}

function type::find_function(const_string_view t_member_function_name, span<cvr_type const> t_argument_types, lookup_options t_lookup_options) const
{
	function result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::best_result<detail_type::least_qualified_function_and_arguments, function>{ result, t_argument_types },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_this_by_name_and_arguments{ t_member_function_name, t_argument_types },
			t_lookup_options
		);
	}
	return result;
}

std::vector<function> type::find_functions(const_string_view t_member_function_name, lookup_options t_lookup_options) const
{
	std::vector<function> result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_this_by_name{ t_member_function_name },
			t_lookup_options
		);
	}
	return result;
}

std::vector<function> type::find_functions(const_string_view t_member_function_name, span<cvr_type const> t_argument_types, lookup_options t_lookup_options) const
{
	std::vector<function> result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_this_by_name_and_arguments{ t_member_function_name, t_argument_types },
			t_lookup_options
		);
	}
	return result;
}

function type::find_constructor(span<cvr_type const> t_argument_types, lookup_options t_lookup_options) const
{
	function result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::best_result<detail_type::least_qualified_function_and_arguments, function>{ result, t_argument_types },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_constructor_by_arguments{ t_argument_types },
			t_lookup_options.without(lookup_option::base_classes)
		);
	}
	return result;
}

std::vector<function> type::find_constructors(span<cvr_type const> t_argument_types, lookup_options t_lookup_options) const
{
	std::vector<function> result;
	if (is_valid())
	{
		detail_type::search_functions(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_constructor_by_arguments{ t_argument_types },
			t_lookup_options.without(lookup_option::base_classes)
		);
	}
	return result;
}

function type::find_converting_constructor(cvr_type t_type, lookup_options t_lookup_options) const
{
	function result;
	if (t_type.is_valid() && is_valid())
	{
		detail_type::search_functions(
			detail_type::best_result<detail_type::least_qualified_converting_constructor, function>{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_converting_constructor_by_type{ t_type },
			t_lookup_options.without(lookup_option::base_classes)
		);
	}
	return result;
}

std::vector<function> type::find_converting_constructors(cvr_type t_type, lookup_options t_lookup_options) const
{
	std::vector<function> result;
	if (t_type.is_valid() && is_valid())
	{
		detail_type::search_functions(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_converting_constructor_by_type{ t_type },
			t_lookup_options.without(lookup_option::base_classes)
		);
	}
	return result;
}

function type::find_conversion_operator(cvr_type t_type, lookup_options t_lookup_options) const
{
	function result;
	if (t_type.is_valid() && is_valid())
	{
		detail_type::search_functions(
			detail_type::best_result<detail_type::least_qualified_conversion_operator, function>{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_conversion_operator_by_type{ t_type },
			t_lookup_options.without(lookup_option::base_classes)
		);
	}
	return result;
}

std::vector<function> type::find_conversion_operators(cvr_type t_type, lookup_options t_lookup_options) const
{
	std::vector<function> result;
	if (t_type.is_valid() && is_valid())
	{
		detail_type::search_functions(
			detail_type::multiple_result{ result },
			*m_info,
			[](type t_type) noexcept -> info::type_info const& { return *t_type.m_info; },
			detail_type::lookup_conversion_operator_by_type{ t_type },
			t_lookup_options.without(lookup_option::base_classes)
		);
	}
	return result;
}

cvr_type type::get_return_type() const noexcept
{
	if (is_function())
	{
		return m_info->get_return_type();
	}

	return {};
}

span<cvr_type const> type::get_argument_types() const noexcept
{
	if (is_function())
	{
		return to_span(m_info->get_argument_types());
	}

	return {};
}

type type::get_element_type() const noexcept
{
	if (is_array())
	{
		return m_info->get_element_type();
	}
	return {};
}

std::size_t type::get_extent() const noexcept
{
	if (is_array() && (m_info->get_element_type().get_size() > 0))
	{
		return m_info->get_size() / m_info->get_element_type().get_size();
	}
	return 0;
}

std::size_t type::get_rank() const noexcept
{
	if (is_array())
	{
		return 1 + m_info->get_element_type().get_rank();
	}
	return 0;
}

bool type::can_access_elements() const noexcept
{
	return is_bounded_array() && m_info->get_element_type().is_object();
}

void* type::access_element(void* t_array, std::size_t t_index) const
{
	return reinterpret_cast<void*>(_access_element(reinterpret_cast<std::uintptr_t>(t_array), t_index));
}

void const* type::access_element(void const* t_array, std::size_t t_index) const
{
	return reinterpret_cast<void const*>(_access_element(reinterpret_cast<std::uintptr_t>(t_array), t_index));
}

void volatile* type::access_element(void volatile* t_array, std::size_t t_index) const
{
	return reinterpret_cast<void volatile*>(_access_element(reinterpret_cast<std::uintptr_t>(t_array), t_index));
}

void const volatile* type::access_element(void const volatile* t_array, std::size_t t_index) const
{
	return reinterpret_cast<void const volatile*>(_access_element(reinterpret_cast<std::uintptr_t>(t_array), t_index));
}

std::uintptr_t type::_access_element(std::uintptr_t t_first_element_address, std::size_t t_index) const
{
	if (can_access_elements() && (t_index < get_extent()))
	{
		return t_first_element_address + (t_index * m_info->get_element_type().get_size());
	}
	return {};
}

object type::get_data(km::uuid t_uuid) const
{
	if (m_info)
	{
		return m_info->get_data(t_uuid);
	}

	return {};
}

void type::up() const noexcept
{
	if (m_info)
	{
		m_info->up();
	}
}

void type::down() const noexcept
{
	if (m_info)
	{
		m_info->down();
	}
}

cvr_type::cvr_type() noexcept :
	m_unqualified_type{},
	m_traits{ trait::none }
{
}

cvr_type::cvr_type(type t_type, bool t_is_const, bool t_is_volatile, bool t_is_reference, bool t_is_rvalue_reference) noexcept :
	m_unqualified_type{ t_type }
{
	if (m_unqualified_type.is_valid())
	{
		bool const can_be_reference = m_unqualified_type.is_object();
		m_traits =
			(trait::is_const * t_is_const) |
			(trait::is_volatile * t_is_volatile) |
			(trait::is_reference * (can_be_reference && t_is_reference)) |
			(trait::is_rvalue_reference * (can_be_reference && t_is_reference && t_is_rvalue_reference));
	}
	else
	{
		m_traits = trait::none;
	}
}

cvr_type cvr_type::with_const() const noexcept
{
	return cvr_type{ m_unqualified_type, true, is_volatile(), is_reference(), is_rvalue_reference() };
}

cvr_type cvr_type::with_volatile() const noexcept
{
	return cvr_type{ m_unqualified_type, is_const(), true, is_reference(), is_rvalue_reference() };
}

cvr_type cvr_type::with_lvalue_reference() const noexcept
{
	bool const can_be_reference = m_unqualified_type.is_object();
	return cvr_type{ m_unqualified_type, is_const(), is_volatile(), can_be_reference, false };
}

cvr_type cvr_type::with_rvalue_reference() const noexcept
{
	bool const can_be_reference = m_unqualified_type.is_object();
	return cvr_type{ m_unqualified_type, is_const(), is_volatile(), can_be_reference, can_be_reference };
}

cvr_type cvr_type::without_const() const noexcept
{
	return cvr_type{ m_unqualified_type, false, is_volatile(), is_reference(), is_rvalue_reference() };
}

cvr_type cvr_type::without_volatile() const noexcept
{
	return cvr_type{ m_unqualified_type, is_const(), false, is_reference(), is_rvalue_reference() };
}

cvr_type cvr_type::without_reference() const noexcept
{
	return cvr_type{ m_unqualified_type, is_const(), is_volatile(), false, false };
}

bool cvr_type::can_cast(cvr_type t_target_type) const
{
	// This logic block must stay in sync with 'object::cast()'.
	if (m_unqualified_type.is_object() && (t_target_type.is_reference() || !t_target_type.is_volatile()))
	{
		type const target_unqualified_type = t_target_type.get_unqualified_type();
		if (target_unqualified_type.is_object())
		{
			if (m_unqualified_type == target_unqualified_type)
			{
				// This logic block must stay in sync with 'object::_self_cast()'.
				if (t_target_type.is_reference())
				{
					return (t_target_type.is_const() || !is_const()) && (t_target_type.is_volatile() || !is_volatile());
				}
				else
				{
					return !is_volatile() && (m_unqualified_type.is_copy_constructible() || (!is_const() && m_unqualified_type.is_move_constructible()));
				}
			}

			// This logic block must stay in sync with 'object::_upcast()'.
			if (!is_volatile())
			{
				if (t_target_type.is_reference())
				{
					if ((t_target_type.is_const() || !is_const()) && m_unqualified_type.is_derived_of(target_unqualified_type))
					{
						return true;
					}
				}
				else if (m_unqualified_type.is_derived_of(target_unqualified_type))
				{
					return true;
				}
			}

			// This logic block must stay in sync with 'object::_convert()'.
			if (t_target_type.is_const() || !t_target_type.is_lvalue_reference())
			{
				function const converter = target_unqualified_type.find_converting_constructor(*this);
				if (converter.is_valid())
				{
					return true;
				}
			}
			lookup_options const options =
				(lookup_option::const_this * is_const()) |
				(lookup_option::volatile_this * is_volatile());
			function const converter = m_unqualified_type.find_conversion_operator(t_target_type, options);
			if (converter.is_valid())
			{
				return true;
			}
		}
	}

	return false;
}

}
