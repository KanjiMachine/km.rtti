//!
//! @file   km/rtti/function.h
//! @author KanjiMachine
//! @brief  Function identifier.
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

//! @brief Identifier for a function.
//! It's a lightweight reference to the underlying function info object
//! and provides a read-only API to access the information stored within.
class function
{
	friend class info::formal_argument_info;
	friend class type;
	friend class object;
	friend class vector;

public:
	KM_RTTI_API function(info::function_info* t_info = nullptr) noexcept;
	function(function const&) noexcept = default;
	KM_RTTI_API function(function&&) noexcept;
	~function() noexcept = default;

	static function invalid() noexcept { return {}; }

	bool is_valid() const noexcept { return (m_info != nullptr); }

	KM_RTTI_API bool is_invocable() const noexcept;

	KM_RTTI_API bool is_global() const noexcept;

	KM_RTTI_API bool is_member() const noexcept;

	KM_RTTI_API bool is_static_member() const noexcept;

	KM_RTTI_API bool is_non_static_member() const noexcept;

	KM_RTTI_API bool is_const() const noexcept;

	KM_RTTI_API bool is_volatile() const noexcept;

	KM_RTTI_API bool is_noexcept() const noexcept;

	KM_RTTI_API bool is_constructor() const noexcept;

	KM_RTTI_API bool is_converter() const noexcept;

	KM_RTTI_API bool is_converting_constructor() const noexcept;

	KM_RTTI_API bool is_conversion_operator() const noexcept;

	//! @brief Get the function's name.
	//! @return The function's name.
	KM_RTTI_API const_string_view get_name() const noexcept;

	//! @brief Get the type of the class owning this function.
	//! @return The owner class' type.
	KM_RTTI_API type get_object_type() const noexcept;

	//! @brief Get the type of the class owning this function.
	//! The returned type includes the cv-qualifiers of the function.
	//! @return The owner class' type with cvr qualifiers.
	KM_RTTI_API cvr_type get_object_cv_type() const noexcept;

	//! @brief Get the function's return type.
	//! @return The function's return type.
	KM_RTTI_API cvr_type get_return_type() const noexcept;

	//! @brief Get the amount of formal arguments of this function.
	//! @return The amount of formal arguments of this function.
	KM_RTTI_API std::size_t get_formal_arguments_count() const noexcept;

	//! @brief Get a formal argument.
	//! @param t_index Index of the formal argument.
	//! @return The identifier of the formal argument at t_index on success; an invalid identifier otherwise.
	KM_RTTI_API formal_argument get_formal_argument(std::size_t t_index) const noexcept;

	//! @brief Invoke this global or static member function with the given arguments.
	//! @param t_arguments The function's arguments.
	//! @return An optional containing the function's return value as object (an empty object if this function's return type is void) on success; an empty optional otherwise.
	KM_RTTI_API std::optional<object> invoke(span<object const> t_arguments) const;

	//! @brief Invoke this global or static member function with the given arguments.
	//! @param t_arguments The function's arguments.
	//! @param t_return_value Object that will receive the function's return value on success if the function's return type is non-void; it doesn't have to be empty.
	//! @return true on success; false otherwise (t_return_value is left in unspecified but valid state).
	KM_RTTI_API bool invoke(span<object const> t_arguments, object& t_return_value) const;

	//! @brief Invoke this function with the given arguments.
	//! If the function is a non-static member, then t_this must contain a value that can be casted to this function's object type.
	//! @param t_this The object on which member methods will be invoked; it's ignored for static member methods and global functions.
	//! @param t_arguments The function's arguments.
	//! @return An optional containing the function's return value as object (an empty object if this function's return type is void) on success, an empty optional otherwise.
	KM_RTTI_API std::optional<object> invoke(object const& t_this, span<object const> t_arguments) const;

	//! @brief Invoke this function with the given arguments.
	//! If the function is a non-static member, then t_this must contain a value that can be casted to this function's object type.
	//! @param t_this The object on which member methods will be invoked; it's ignored for static member methods and global functions.
	//! @param t_arguments The function's arguments.
	//! @param t_return_value Object that will receive the function's return value on success if the function's return type is non-void; it doesn't have to be empty.
	//! @return true on success; false otherwise (t_return_value is left in unspecified but valid state).
	KM_RTTI_API bool invoke(object const& t_this, span<object const> t_arguments, object& t_return_value) const;

	//! @brief Invoke this function with the given arguments.
	//! This function is more low-level and faster compared to invoke(), because it doesn't take care of converting arguments to the formal argument type, nor creating the object for the return value.
	//! @param t_arguments Span of pointers to the function's arguments; they must be valid pointers to objects of the same type as the corresponding formal argument.
	//! @param t_return_value Pointer to storage to be initialized with the function's return value; if the function returns by reference, then it must pointer to a "pointer" to initialize with the referenced object's address; if the function has void return type, then it can be nullptr.
	//! @return true on success; false otherwise.
	KM_RTTI_API bool invoke_raw(span<void* const> t_arguments, void* t_return_value) const;

	//! @brief Invoke this function with the given arguments.
	//! This function is more low-level and faster compared to invoke(), because it doesn't take care of converting arguments to the formal argument type, nor creating the object for the return value.
	//! @param t_this Pointer to an object of the same type as the function's object type, on which the member method will be invoked; it can be nullptr for static member methods and global functions.
	//! @param t_arguments Span of pointers to the function's arguments; they must be valid pointers to objects of the same type as the corresponding formal argument.
	//! @param t_return_value Pointer to storage to be initialized with the function's return value; if the function returns by reference, then it must pointer to a "pointer" to initialize with the referenced object's address; if the function has void return type, then it can be nullptr.
	//! @return true on success; false otherwise.
	KM_RTTI_API bool invoke_raw(void* t_this, span<void* const> t_arguments, void* t_return_value) const;

	//! @brief Get custom data attached to this function.
	//! @param t_uuid The UUID of the data object to retrieve.
	//! @return A const reference to the data; an empty object if no data with the given UUID was found.
	KM_RTTI_API object get_data(km::uuid t_uuid) const;

	//! @brief Increase the usage counter of the function info object.
	//! Function info objects with non-zero usage counter cannot be safely deleted, and an error will occur if it happens.
	//! @note This operation is thread-safe.
	KM_RTTI_API void up() const noexcept;

	//! @brief Decrease the usage counter of the function info object.
	//! Calling down() more times than up() is undefined behavior.
	//! @note This operation is thread-safe.
	KM_RTTI_API void down() const noexcept;

	//! @brief Compute the hash for this identifier object.
	//! @param t_hash The hash object to use.
	template<typename Hash, typename = std::enable_if_t<hashing::traits::is_hash_v<Hash>>>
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

//! @brief Signal triggered when a function is removed.
//! @param t_function Identifier of the function being removed.
KM_RTTI_API extern KM_GLOBAL_SIGNAL(signal_function_removed, (function /*t_function*/));

template<typename Hash, typename>
void function::hash(Hash& t_hash) const noexcept
{
	hashing::process(t_hash, hashing::object, m_info);
}

}

// The specialization of std::hash for km::rtti::function is based on FNV-1a.
template<>
struct std::hash<km::rtti::function> : km::hasher<km::rtti::function, km::hashing::fnv1a<std::size_t>> {};
