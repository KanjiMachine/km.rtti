//!
//! \file   km/rtti/info/type_info.h
//! \author KanjiMachine
//! \brief  Description of a type.
//!

#pragma once

// C++
#include <cstddef>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

// km.common
#include <km/span.h>
#include <km/string_view.h>

#include "basic_info.h"
#include "extension.h"
#include "function_info.h"
#include "operations.h"
#include "variable_info.h"
#include "../type.h"

namespace km::rtti::extensions
{
class token;
}

namespace km::rtti::info
{

//! \brief The type's category.
enum class type_category : std::size_t
{
	//! \brief The type is void.
	//! \note Void types can only have a name; no other properties can be set.
	void_type,
	//! \brief The type is an arithmetic type.
	arithmetic_type,
	//! \brief The type is a pointer (not a pointer to non-static member).
	pointer_type,
	//! \brief The type is an enumeration.
	enumeration_type,
	//! \brief The type is a class/struct.
	class_type,
	//! \brief The type is an union.
	union_type,
	//! \brief The type is a function.
	function_type,
	//! \brief The type is an array.
	array_type,
	//! \brief The type is a pointer to non-static member object.
	member_object_pointer_type,
	//! \brief The type is a pointer to non-static member function.
	member_function_pointer_type
};

//! \brief Type traits.
enum class type_trait : std::size_t
{
	//! \brief No traits.
	none = 0,
	//! \brief The type is an object type.
	//! \note Object types can be stored inside an RTTI object.
	//! This trait cannot be modified via type_info::set_traits(); it's set automatically if the type info satisfies specific requirements.
	object_type = bit_sz(0),
	//! \brief The type is an aligned type.
	//! \note Array allocation is possible only for aligned types, because they can be allocated contiguously.
	//! This trait cannot be modified via type_info::set_traits(); it's set automatically if the type info satisfies specific requirements.
	aligned_type = bit_sz(1),
	//! \brief The type fits the requirement for using local storage in RTTI object.
	//! \note This trait cannot be modified via type_info::set_traits(); it's set automatically if the type info satisfies specific requirements.
	can_use_object_local_storage = bit_sz(2),
	//! \brief The type must not use local storage in RTTI object, even if it fits the requirement for it.
	dont_use_object_local_storage = bit_sz(3),
	//! \brief The type is default constructible.
	//! \note If the type has no custom default constructor, then it's trivially default constructible.
	default_constructible = bit_sz(4),
	//! \brief The type is copy constructible.
	//! \note If the type has no custom copy constructor, then it's trivially copy constructible.
	copy_constructible = bit_sz(5),
	//! \brief The type is move constructible.
	//! \note If the type has no custom move constructor, then it's trivially move constructible.
	move_constructible = bit_sz(6),
	//! \brief The type is destructible.
	//! \note If the type has no custom destructor, then it's trivially destructible.
	//! Non-destructible types cannot be created via the RTTI API, although it's possible to create references to such types.
	//! Although C++ abstract types are destructible, they are not as far as RTTI is concerned, so this trait must be omitted in such case.
	destructible = bit_sz(7),
	//! \brief The type is copy assignable.
	//! \note If the type has no custom copy assignment operator, then it's trivially copy assignable.
	copy_assignable = bit_sz(8),
	//! \brief The type is move assignable.
	//! \note If the type has no custom move assignment operator, then it's trivially move assignable.
	move_assignable = bit_sz(9)
};
KM_DEFINE_BIT_MASK_TYPE(type_traits, (type_trait))

//! \brief Low-level class describing a base class relationship in the RTTI system.
struct base_class_info
{
	//! \brief The base class' type.
	type type;
	//! \brief The type cast function for upcasting (derived to base) and downcasting (base to derived).
	operations::type_cast type_cast;
};

//! \brief Low-level class describing a type in the RTTI system.
//! \details The getters provide direct access to the class members (no safety checks for the union fields), in order to be equivalent to a direct member access.
//! Support for unions and pointers to member variables/functions is currently very limited.
class type_info : public basic_info
{
public:
	struct function_data : extension<std::unique_ptr<function_info>> {};
	struct variable_data : extension<std::unique_ptr<variable_info>> {};

public:
	//! \brief Create a type info.
	//! \param t_category The type's category.
	KM_RTTI_API explicit type_info(type_category t_category);

	KM_RTTI_API ~type_info();

	//! \brief Get the type's category.
	//! \return The type's category.
	type_category const& get_category() const noexcept { return m_category_specific_info.category; }

	//! \brief Get the type's traits.
	//! \return The type's traits.
	type_traits const& get_traits() const noexcept { return m_traits; }

	//! \brief Set the type's traits.
	//! \param t_traits The new traits.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_traits(type_traits t_traits);

	//! \brief Get the type's name.
	//! \return The type's name.
	const_string_view const& get_name() const noexcept { return m_name; }

	//! \brief Set the type's name.
	//! \param t_name The new name.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_name(const_string_view t_name);

	//! \brief Get the type's size in bytes.
	//! \return The type's size.
	std::size_t const& get_size() const noexcept { return m_size; }

	//! \brief Set the type's size property.
	//! \param t_size The new size.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_size(std::size_t t_size);

	//! \brief Get the type's alignment in bytes.
	//! \return The type's alignment.
	std::size_t const& get_alignment() const  noexcept{ return m_alignment; }

	//! \brief Set the type's alignment property.
	//! \param t_alignment The new alignment; it must be either 0 or a power of 2.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_alignment(std::size_t t_alignment);

	//! \brief Get the type's allocator function.
	//! \details If it's nullptr, then the standard global allocator function will be used (::operator new).
	//! \return The type's allocator function.
	operations::allocator const& get_allocator() const noexcept { return m_allocator; }

	//! \brief Set the allocator function for the type.
	//! \param t_allocator The new allocator function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_allocator(operations::allocator t_allocator);

	//! \brief Get the type's deallocator function.
	//! \details If it's nullptr, then the standard global deallocator function will be used (::operator delete).
	//! \return The type's deallocator function.
	operations::deallocator const& get_deallocator() const noexcept { return m_deallocator; }

	//! \brief Set the deallocator function for the type.
	//! \param t_deallocator The new deallocator function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_deallocator(operations::deallocator t_deallocator);

	//! \brief Get the type's default constructor function.
	//! \note If it's nullptr and the type is default constructible, then it's considered trivially default-constructible (no op for default initialization, std::memset() to 0 for value initialization).
	//! \return The type's default constructor function.
	operations::default_constructor const& get_default_constructor() const noexcept { return m_default_constructor; }

	//! \brief Set the default constructor function for the type.
	//! \note Setting a valid function will also set the default constructible trait.
	//! \param t_default_constructor The new default constructor function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_default_constructor(operations::default_constructor t_default_constructor);

	//! \brief Get the type's constructor function.
	//! \note If it's nullptr and the type is copy constructible, then it's considered trivially copy-constructible (std::memcpy() will be used).
	//! \return The type's copy constructor function.
	operations::copy_constructor const& get_copy_constructor() const noexcept { return m_copy_constructor; }

	//! \brief Set the copy constructor function for the type.
	//! \note Setting a valid function will also set the copy constructible trait.
	//! \param t_copy_constructor The new copy constructor function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_copy_constructor(operations::copy_constructor t_copy_constructor);

	//! \brief Get the type's move constructor function.
	//! \note If it's nullptr and the type is move constructible, then it's considered trivially move-constructible (std::memcpy() will be used).
	//! \return The type's move constructor function.
	operations::move_constructor const& get_move_constructor() const noexcept { return m_move_constructor; }

	//! \brief Set the move constructor function for the type.
	//! \note Setting a valid function will also set the move constructible trait.
	//! \param t_move_constructor The new move constructor function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_move_constructor(operations::move_constructor t_move_constructor);

	//! \brief Get the type's destructor function.
	//! \note If it's nullptr and the type is destructible, then it's considered trivially destructible (no op).
	//! \return The type's destructor function.
	operations::destructor const& get_destructor() const noexcept { return m_destructor; }

	//! \brief Set the destructor function for the type.
	//! \note Setting a valid function will also set the destructible trait.
	//! \param t_destructor The new destructor function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_destructor(operations::destructor t_destructor);

	//! \brief Get the type's copy assignment operator function.
	//! \note If it's nullptr and the type is copy-assignable, then it's considered trivially copy-assignable (std::memcpy() will be used).
	//! \return The type's copy assignment operator function.
	operations::copy_assignment_operator const& get_copy_assignment_operator() const noexcept { return m_copy_assignment_operator; }

	//! \brief Set the copy assignment operator function for the type.
	//! \note Setting a valid function will also set the copy assignable trait.
	//! \param t_copy_assignment_operator The new copy assignment operator function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_copy_assignment_operator(operations::copy_assignment_operator t_copy_assignment_operator);

	//! \brief Get the type's move assignment operator function.
	//! \note If it's nullptr and the type is move-assignable, then it's considered trivially move-assignable (std::memcpy() will be used).
	//! \return The type's move assignment operator function.
	operations::move_assignment_operator const& get_move_assignment_operator() const noexcept { return m_move_assignment_operator; }

	//! \brief Set the move assignment operator function for the type.
	//! \note Setting a valid function will also set the move assignable trait.
	//! \param t_move_assignment_operator The new move assignment operator function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_move_assignment_operator(operations::move_assignment_operator t_move_assignment_operator);

	//! \brief Get the type's functions.
	//! \note Default/copy/move constructors, destructors and copy/move assignment operators are not in the list unless explicitly added with add_functions().
	//! \return A vector containing this type's functions.
	std::vector<function_data> const& get_functions() const noexcept { return m_functions; }

	//! \brief Add member functions to this type.
	//! \details On success, the function pointers will be moved into the functions vector, so they won't be valid anymore; on failure, the pointers will be left untouched.
	//! Void and function types cannot have member functions.
	//! \param t_functions A span containing the functions to add; the functions must be member functions of this type.
	//! \param t_token The extension token that owns the new functions.
	//! \param t_begin_index Where to insert the new functions; if the value exceeds the current function count then the functions will be added at the end.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool add_functions(span<std::unique_ptr<function_info>> t_functions, extensions::token const* t_token = nullptr, std::size_t t_begin_index = std::numeric_limits<std::size_t>::max());

	//! \brief Remove member functions from this type.
	//! \param t_begin_index Low end of the range of functions to remove.
	//! \param t_count How many functions to remove.
	//! \return true if at least one function has been removed; false otherwise.
	KM_RTTI_API bool remove_functions(std::size_t t_begin_index = 0, std::size_t t_count = std::numeric_limits<std::size_t>::max());

	// Pointer-specific methods.

	//! \brief Get the pointee's type for this pointer type.
	//! \warning Access to this property is not guarded; call this method only if this type is a pointer type.
	//! \return The pointee's type.
	cvr_type get_pointee_type() const noexcept { return m_category_specific_info.pointer_specific.pointee_type; }

	//! \brief Set the pointee's type for this pointer type.
	//! \param t_pointee_type The new pointee's type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_pointee_type(cvr_type t_pointee_type);

	//! \brief Get the dereference operator function for this pointer type.
	//! \warning Access to this property is not guarded; call this method only if this type is a pointer type.
	//! \return The dereference operator function.
	operations::dereference_operator get_dereference_operator() const noexcept { return m_category_specific_info.pointer_specific.dereference_operator; }

	//! \brief Set the dereference operator function for this pointer type.
	//! \param t_dereference_operator The new dereference operator function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_dereference_operator(operations::dereference_operator t_dereference_operator);

	// Enumeration-specific methods.

	//! \brief Get the underlying type for this enumeration type.
	//! \warning Access to this property is not guarded; call this method only if this type is an enumeration type.
	//! \return The underlying type.
	type get_underlying_type() const noexcept { return m_category_specific_info.enumeration_specific.underlying_type; }

	//! \brief Set the underlying type for this enumeration type.
	//! \param t_underlying_type The new underlying type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_underlying_type(type t_underlying_type);

	//! \brief Get the enumerator properties function for this enumeration type, if present.
	//! \details If the function is not available, then no info about enumerators can be retrieved.
	//! \warning Access to this property is not guarded; call this method only if this type is an enumeration type.
	//! \return The enumerator properties function.
	operations::enumerator_properties get_enumerator_properties_function() const noexcept { return m_category_specific_info.enumeration_specific.enumerator_properties; }

	//! \brief Set the enumerator properties function for this pointer type.
	//! \param t_enumerator_properties The new enumerator properties function.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_enumerator_properties_function(operations::enumerator_properties t_enumerator_properties);

	// Class-specific methods.

	//! \brief Get the base classes of this class type.
	//! \warning Access to this property is not guarded; call this method only if this type is a class type.
	//! \return A vector containing the base classes of this class type.
	std::vector<base_class_info> const& get_base_classes() const noexcept { return m_category_specific_info.class_specific.base_classes; }

	//! \brief Set the base classes of this class type.
	//! \param t_base_classes The new base classes.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_base_classes(span<base_class_info const> t_base_classes);

	//! \brief Get the variables of this class type.
	//! \warning Access to this property is not guarded; call this method only if this type is a class type.
	//! \return A vector containing the variables of this class type.
	std::vector<variable_data> const& get_variables() const noexcept { return m_category_specific_info.class_specific.variables; }

	//! \brief Add variables to this class type.
	//! \details On success, the variable pointers will be moved into the variables vector, so they won't be valid anymore; on failure, the pointers will be left untouched.
	//! \param t_variables A span containing the variables to add; the variables must be member variables of this type.
	//! \param t_token The extension token that owns the new variables.
	//! \param t_begin_index Where to insert the new variables; if the value exceeds the current variable count then the variables will be added at the end.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool add_variables(span<std::unique_ptr<variable_info>> t_variables, extensions::token const* t_token = nullptr, std::size_t t_begin_index = std::numeric_limits<std::size_t>::max());

	//! \brief Remove variables from this type.
	//! \param t_begin_index Low end of the range of variables to remove.
	//! \param t_count How many variables to remove.
	//! \return true if at least one variable has been removed; false otherwise.
	KM_RTTI_API bool remove_variables(std::size_t t_begin_index = 0, std::size_t t_count = std::numeric_limits<std::size_t>::max());

	// Function-specific methods.

	//! \brief Get the return type of this function type.
	//! \warning Access to this property is not guarded; call this method only if this type is a function type.
	//! \return The return type of this function type.
	cvr_type const& get_return_type() const noexcept { return m_category_specific_info.function_specific.return_type; }

	//! \brief Set the return type of this function type.
	//! \param t_return_type The new return type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_return_type(cvr_type t_return_type);

	//! \brief Get the argument types of this function type.
	//! \warning Access to this property is not guarded; call this method only if this type is a function type.
	//! \return The vector containing the arguments types of this function type.
	std::vector<cvr_type> const& get_arguments_types() const noexcept { return m_category_specific_info.function_specific.arguments_types; }

	//! \brief Set the argument types of this function type.
	//! \param t_arguments_types The new arguments types.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_arguments_types(span<cvr_type const> t_arguments_types);

	// Array-specific methods.

	//! \brief Get the element type of this array type.
	//! \warning Access to this property is not guarded; call this method only if this type is an array type.
	//! \return The element type of this array type.
	type const& get_array_element_type() const noexcept { return m_category_specific_info.array_specific.element_type; }

	//! \brief Set the element type of this array type.
	//! \param t_element_type The new element type.
	//! \return true on success; false otherwise.
	KM_RTTI_API bool set_array_element_type(type t_element_type);

private:
	void _update_automatic_traits();
	void on_token_removed(extensions::token const* t_token);

private:
	// Category-specific info.
	// The union fields are active depending on the type's category and are mutually exclusive.
	struct _category_specific_info
	{
		type_category category;
		union
		{
			struct
			{
				cvr_type pointee_type;
				operations::dereference_operator dereference_operator;
			} pointer_specific;

			struct
			{
				type underlying_type;
				operations::enumerator_properties enumerator_properties;
			} enumeration_specific;

			struct
			{
				std::vector<base_class_info> base_classes;
				std::vector<variable_data> variables;
			} class_specific;

			struct
			{
				cvr_type return_type;
				std::vector<cvr_type> arguments_types;
			} function_specific;

			struct
			{
				type element_type;
			} array_specific;
		};

		_category_specific_info(type_category t_category);
		~_category_specific_info();
	} m_category_specific_info;

	type_traits m_traits;
	const_string_view m_name;
	std::size_t m_size;
	std::size_t m_alignment;
	operations::allocator m_allocator;
	operations::deallocator m_deallocator;
	operations::default_constructor m_default_constructor;
	operations::copy_constructor m_copy_constructor;
	operations::move_constructor m_move_constructor;
	operations::destructor m_destructor;
	operations::copy_assignment_operator m_copy_assignment_operator;
	operations::move_assignment_operator m_move_assignment_operator;
	std::vector<function_data> m_functions;
};

}
