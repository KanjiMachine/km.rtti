//!
//! \file   km/rtti/_cpp/extensions.h
//! \author KanjiMachine
//! \brief  Extension nodes for C++ RTTI.
//!

#pragma once

#include "common.h"

namespace km::rtti::_cpp
{

//! \brief Signature of the callback invoked by an extension node.
using extension_function = void(*)();

//! \brief Special RTTI node that executes an extension function during initialization.
//! \details Extension nodes don't do anything during finalization.
class extension_node final : public basic_node
{
public:
	//! \brief Create an extension node.
	//! \param t_extension_function The node's extension function; it must be a valid function.
	KM_RTTI_API extension_node(extension_function t_extension_function);

	//! \brief Destroy the extension node.
	KM_RTTI_API ~extension_node();

protected:
	// basic_node
	virtual void init() override;
	virtual void fini() override;
	// ~basic_node

private:
	extension_function m_extension_function;
};

}
