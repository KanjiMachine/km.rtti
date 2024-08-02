//!
//! \file   km/rtti/function.h
//! \author KanjiMachine
//! \brief  Function identifier.
//!

#pragma once

// C++
#include <functional>
#include <optional>

// km.common
#include <km/hashing/fnv1a.h>
#include <km/hashing/functions.h>
#include <km/signal.h>
#include <km/span.h>
#include <km/string_view.h>
#include <km/uuid.h>

namespace km::rtti
{
class cvr_type;
class formal_argument;
class object;
class registry;
class type;
class vector;
}

namespace km::rtti::info
{
class formal_argument_info;
class function_info;
}

namespace km::rtti
{

//! \brief RTTI function identifier.
//! \details It's a lightweight reference to the underlying function info object, and it provides a safe, read-only API to access the information stored within.
class function
{
	friend class info::formal_argument_info;
	friend class type;

public:
	//! \brief Create a function identifier.
	//! \param t_info The function info object that the identifier refers to.
	KM_RTTI_API function(info::function_info* t_info = nullptr) noexcept;

	function(function const&) noexcept = default;
	KM_RTTI_API function(function&&) noexcept;
	~function() noexcept = default;

	//! \brief Create an invalid identifier.
	//! \return An invalid identifier.
	static function invalid() noexcept { return {}; }

	//! \brief Check whether this identifier is valid or not.
	//! \return true if it's valid; false otherwise.
	bool is_valid() const noexcept { return (m_info != nullptr); }

	//! \brief Check whether this function is invocable or not.
	//! \return true if it's invocable; false otherwise.
	KM_RTTI_API bool is_invocable() const noexcept;

	//! \brief Check whether this function is a global function or not.
	//! \return true if it's a global function; false otherwise.
	KM_RTTI_API bool is_global() const noexcept;

	//! \brief Check whether this function is a member function or not.
	//! \return true if it's a member function; false otherwise.
	KM_RTTI_API bool is_member() const noexcept;

	//! \brief Check whether this function is a static member or not.
	//! \return true if it's a static member function; false otherwise.
	KM_RTTI_API bool is_static_member() const noexcept;

	//! \brief Check whether this function is a non-static member or not.
	//! \return true if it's a non-static member function; false otherwise.
	KM_RTTI_API bool is_non_static_member() const noexcept;

	//! \brief Check whether this function is a const non-static member or not.
	//! \details Const non-static member functions can be invoked also on const-qualified objects.
	//! \return true if it's a const non-static member function; false otherwise.
	KM_RTTI_API bool is_const() const noexcept;

	//! \brief Check whether this function is a volatile non-static member or not.
	//! \details Volatile non-static member functions can be invoked also on volatile-qualified objects.
	//! \return true if it's a volatile non-static member function; false otherwise.
	KM_RTTI_API bool is_volatile() const noexcept;

	//! \brief Check whether this function is a noexcept function.
	//! \details Noexcept functions don't throw exceptions.
	//! \return true if it's a noexcept member function; false otherwise.
	KM_RTTI_API bool is_noexcept() const noexcept;

	//! \brief Check whether this function is a constructor.
	//! \details Constructor functions are special static member functions that create an object of a specific type.
	//! \return true if it's a constructor; false otherwise.
	KM_RTTI_API bool is_constructor() const noexcept;

	//! \brief Check whether this function is a converter.
	//! \details Converters are member functions that convert values of a certain type to another type.
	//! Converters are automatically selected and invoked by 'object::convert()' and 'object::cast()' to convert or cast objects to the desired target type.
	//! \return true if it's a converter; false otherwise.
	KM_RTTI_API bool is_converter() const noexcept;

	//! \brief Check whether this function is a converting constructor.
	//! \details A converting constructor is a constructor that is also a converter.
	//! \return true if it's a converting constructor; false otherwise.
	KM_RTTI_API bool is_converting_constructor() const noexcept;

	//! \brief Check whether this function is a conversion operator.
	//! \details A conversion operator is a non-static member function that is also a converter.
	//! \return true if it's a conversion operator; false otherwise.
	KM_RTTI_API bool is_conversion_operator() const noexcept;

	//! \brief Get the function's name.
	//! \return The function's name.
	KM_RTTI_API const_string_view get_name() const noexcept;

	//! \brief Get the type of the class owning this function.
	//! \return The owner class' type.
	KM_RTTI_API type get_object_type() const noexcept;

	//! \brief Get the type of the class owning this function.
	//! \details If this function is const or volatile, then those qualifiers are applied to the type.
	//! \return The owner class' type with cvr qualifiers.
	KM_RTTI_API cvr_type get_object_cv_type() const noexcept;

	//! \brief Get the function's return type.
	//! \return The function's return type.
	KM_RTTI_API cvr_type get_return_type() const noexcept;

	//! \brief Get the number of formal arguments of this function.
	//! \return The amount of formal arguments of this function.
	KM_RTTI_API std::size_t get_formal_arguments_count() const noexcept;

	//! \brief Access a formal argument.
	//! \param t_index Index of the formal argument to access.
	//! \return An identifier for of the formal argument at index t_index on success; an invalid identifier otherwise.
	KM_RTTI_API formal_argument get_formal_argument(std::size_t t_index) const noexcept;

	//! \brief Invoke this global or static member function using the provided arguments.
	//! \details Invocation fails if:
	//! - The function is not invocable with the given arguments.
	//! - The function is a non-static member function.
	//! \param t_arguments The function's arguments.
	//! \return An optional containing the function's return value as object (an empty object if this function's return type is void) on success; an empty optional otherwise.
	KM_RTTI_API std::optional<object> invoke(span<object const> t_arguments) const;

	//! \brief Invoke this global or static member function using the provided arguments.
	//! \details Invocation fails if:
	//! - The function is not invocable with the given arguments.
	//! - The function is a non-static member function.
	//! \param t_arguments The function's arguments.
	//! \param t_return_value Object where the function's return value will be created on success; if the function's return type is void, then it will be empty on success.
	//! \return true on success; false otherwise (t_return_value is left in unspecified but valid state).
	KM_RTTI_API bool invoke(span<object const> t_arguments, object& t_return_value) const;

	//! \brief Invoke this function using the provided arguments.
	//! \details Invocation fails if:
	//! - The function is not invocable with the given arguments.
	//! - The function is a non-static member function, and t_this cannot be casted to this function's object type.
	//! \param t_this The 'this' argument; if this function is a global or static member function, then it's ignored (it can be empty).
	//! \param t_arguments The function's arguments.
	//! \return An optional containing the function's return value as object (an empty object if this function's return type is void) on success, an empty optional otherwise.
	KM_RTTI_API std::optional<object> invoke(object const& t_this, span<object const> t_arguments) const;

	//! \brief Invoke this function using the provided arguments.
	//! \details Invocation fails if:
	//! - The function is not invocable with the given arguments.
	//! - The function is a non-static member function, and t_this cannot be casted to this function's object type.
	//! \param t_this The object on which member methods will be invoked; it's ignored for static member methods and global functions.
	//! \param t_arguments The function's arguments.
	//! \param t_return_value Object where the function's return value will be created on success; if the function's return type is void, then it will be empty on success.
	//! \return true on success; false otherwise (t_return_value is left in unspecified but valid state).
	KM_RTTI_API bool invoke(object const& t_this, span<object const> t_arguments, object& t_return_value) const;

	//! \brief Invoke this global or static member function using the provided arguments.
	//! \details This is the fastest way to invoke an RTTI function.
	//! Invocation fails if:
	//! - The return value is nullptr.
	//! - The number or arguments is different than the number of formal arguments of this function.
	//! - The function is a non-static member function.
	//! \param t_arguments Span of pointers to the function's arguments; they must be valid pointers to values of the same type as their corresponding formal argument.
	//! \param t_return_value Pointer to storage to be initialized with the function's return value; if this function returns by reference, then it must pointer to a "pointer" to initialize with the referenced value's address; if this function's return type is void, then it's ignored (it can be nullptr).
	//! \return true on success; false otherwise.
	KM_RTTI_API bool invoke_raw(span<void* const> t_arguments, void* t_return_value) const;

	//! \brief Invoke this function using the provided arguments.
	//! \details This is the fastest way to invoke an RTTI function.
	//! Invocation fails if:
	//! - The return value is nullptr.
	//! - The number or arguments is different than the number of formal arguments of this function.
	//! - The function is a non-static member function, and the 'this' argument is nullptr.
	//! \param t_this Pointer to the 'this' argument; it must point to a value of the same type as this function's object type; if this is a global or static member function, then it's ignored (it can be nullptr).
	//! \param t_arguments Span of pointers to the function's arguments; they must be valid pointers to values of the same type as their corresponding formal argument.
	//! \param t_return_value Pointer to storage to be initialized with the function's return value; if this function returns by reference, then it must pointer to a "pointer" to initialize with the referenced value's address; if this function's return type is void, then it's ignored (it can be nullptr).
	//! \return true on success; false otherwise.
	KM_RTTI_API bool invoke_raw(void* t_this, span<void* const> t_arguments, void* t_return_value) const;

	//! \brief Get custom data attached to this function.
	//! \param t_uuid The UUID of the data object to retrieve.
	//! \return A const reference to the data; an empty object if no data with the given UUID was found.
	KM_RTTI_API object get_data(km::uuid t_uuid) const;

	//! \brief Increase the usage counter of the function info object.
	//! \warning Function info objects with non-zero usage counter cannot be safely deleted, and an error will occur if it happens.
	//! \note This operation is thread-safe.
	KM_RTTI_API void up() const noexcept;

	//! \brief Decrease the usage counter of the function info object.
	//! \warning Calling down() more times than up() is undefined behavior.
	//! \note This operation is thread-safe.
	KM_RTTI_API void down() const noexcept;

	//! \brief Compute the hash for this identifier object.
	//! \param t_hash The hash object to use.
	template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>* = nullptr>
	void hash(Hash& t_hash) const noexcept;

	function& operator=(function const&) noexcept = default;
	KM_RTTI_API function& operator=(function&&) noexcept;
	bool operator==(function const& t_other) const { return m_info == t_other.m_info; }
	bool operator!=(function const& t_other) const { return m_info != t_other.m_info; }
	bool operator<(function const& t_other)  const { return m_info < t_other.m_info; }
	bool operator<=(function const& t_other) const { return m_info <= t_other.m_info; }
	bool operator>(function const& t_other)  const { return m_info > t_other.m_info; }
	bool operator>=(function const& t_other) const { return m_info >= t_other.m_info; }
	operator bool() const { return is_valid(); }

private:
	info::function_info* m_info;
};

//! \brief Signal triggered when a function is removed.
//! \param t_function Identifier of the function being removed.
KM_RTTI_API extern KM_GLOBAL_SIGNAL(signal_function_removed, (function /*t_function*/));

template<typename Hash, std::enable_if_t<hashing::traits::is_hash_v<Hash>>*>
void function::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_info);
}

}

// The specialization of std::hash for km::rtti::function is based on FNV-1a.
template<>
struct std::hash<km::rtti::function> : km::hasher<km::rtti::function, km::hashing::fnv1a<std::size_t>> {};
