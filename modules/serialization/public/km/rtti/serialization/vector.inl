//!
//! @file   km/rtti/serialization/vector.inl
//! @author KanjiMachine
//! @brief  Serialization of RTTI vectors.
//!

#pragma once

#include "vector.h"

// km.serialization
#include <km/serialization/traits.h>

namespace km::rtti::serialization
{

namespace detail_vector
{

//! @brief Decorator class that serializes the size and content of an RTTI vector.
class _size_and_content
{
public:
	explicit _size_and_content(vector& t_vector) noexcept :
		m_vector{ t_vector },
		m_allow_input{ true }
	{
	}

	explicit _size_and_content(vector const& t_vector) noexcept :
		m_vector{ const_cast<vector&>(t_vector) },
		m_allow_input{ false }
	{
	}

	KM_RTTI_SERIALIZATION_API void serialize(archive& t_archive);

private:
	vector& m_vector;
	bool m_allow_input;
};

//! @brief Decorator class that serializes only the content of an RTTI vector.
class _content_only
{
public:
	explicit _content_only(vector& t_vector, std::size_t t_expected_size) noexcept :
		m_vector{ t_vector },
		m_allow_input{ true },
		m_expected_size{ t_expected_size }
	{
	}

	explicit _content_only(vector const& t_vector, std::size_t t_expected_size) noexcept :
		m_vector{ const_cast<vector&>(t_vector) },
		m_allow_input{ false },
		m_expected_size{ t_expected_size }
	{
	}

	explicit _content_only(vector const& t_vector) noexcept :
		m_vector{ const_cast<vector&>(t_vector) },
		m_allow_input{ true }, // The vector won't be resized, so input serialization is safe.
		m_expected_size{ t_vector.get_size() }
	{
	}

	KM_RTTI_SERIALIZATION_API void serialize(archive& t_archive);

private:
	vector& m_vector;
	bool m_allow_input;
	std::size_t m_expected_size;
};

}

inline auto size_and_content(vector& t_object) noexcept
{
	return detail_vector::_size_and_content{ t_object };
}

inline auto size_and_content(vector const& t_object) noexcept
{
	return detail_vector::_size_and_content{ t_object };
}

inline auto size_and_content(vector&& t_object) noexcept
{
	return detail_vector::_size_and_content{ t_object };
}

inline auto content_only(vector& t_object, std::size_t t_expected_size) noexcept
{
	return detail_vector::_content_only{ t_object, t_expected_size };
}

inline auto content_only(vector const& t_object, std::size_t t_expected_size) noexcept
{
	return detail_vector::_content_only{ t_object, t_expected_size };
}

inline auto content_only(vector&& t_object, std::size_t t_expected_size) noexcept
{
	return detail_vector::_content_only{ t_object, t_expected_size };
}

inline auto content_only(vector const& t_object) noexcept
{
	return detail_vector::_content_only{ t_object };
}

}

KM_SERIALIZATION_TRANSPARENT_DECORATOR((km::rtti::serialization::detail_vector::_size_and_content))
KM_SERIALIZATION_TRANSPARENT_DECORATOR((km::rtti::serialization::detail_vector::_content_only))
