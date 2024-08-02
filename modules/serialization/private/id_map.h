//!
//! \file   id_map.h
//! \author KanjiMachine
//! \brief  ID -> RTTI identifier map for input serialization.
//!

// C++
#include <unordered_map>

// km.common
#include <km/uuid.h>

// km.rtti
#include <km/rtti/function.h>
#include <km/rtti/type.h>
#include <km/rtti/variable.h>

namespace km::serialization {}

namespace km::rtti::serialization
{

using namespace km::serialization;

//! \brief Class that maintains the mapping from serialization IDs to RTTI identifiers.
//! \details Serialization IDs must be unique among the same RTTI identifier category.
class id_map
{
public:
	//! \brief Get the global serialization ID map instance.
	//! \return The global serialization ID map instance.
	static id_map& get_instance() noexcept;

	//! \brief Find an RTTI type given its serialization ID.
	//! \param t_serialization_id The type's serialization ID.
	//! \return The type matching the serialization ID on success; an invalid type otherwise.
	type find_type(uuid const& t_serialization_id);

	//! \brief Find an RTTI variable given its serialization ID.
	//! \param t_serialization_id The variable's serialization ID.
	//! \return The variable matching the serialization ID on success; an invalid variable otherwise.
	variable find_variable(uuid const& t_serialization_id);

	//! \brief Find an RTTI function given its serialization ID.
	//! \param t_serialization_id The function's serialization ID.
	//! \return The function matching the serialization ID on success; an invalid function otherwise.
	function find_function(uuid const& t_serialization_id);

	//! \brief Invalidate the ID map.
	void invalidate() noexcept;

	//! \brief Rebuild the ID map.
	void rebuild();

private:
	id_map() noexcept;
	void _add_type(type t_type);
	void _add_variable(variable t_variable);
	void _add_function(function t_function);

private:
	bool m_is_valid;
	std::unordered_map<uuid, type> m_types_by_id;
	std::unordered_map<uuid, variable> m_variables_by_id;
	std::unordered_map<uuid, function> m_functions_by_id;
};

}
