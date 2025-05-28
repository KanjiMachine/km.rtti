//!
//! \file   km/rtti/_cpp/common.h
//! \author KanjiMachine
//! \brief  Shared implementation details for C++ RTTI.
//!

#pragma once

// km.common
#include <km/macro_utils.h>
#include <km/traits.h>

namespace km::rtti
{
class system;
}

//! \brief Private namespace containing implementation details for static C++ RTTI.
namespace km::rtti::_cpp
{

//! \brief Base class for C++ RTTI nodes.
//! \details RTTI nodes form a global list that is processed by the RTTI system on startup and shutdown.
//! RTTI nodes can do various things, from registering info objects to extending them.
class basic_node
{
	KM_NO_COPY_NO_MOVE(basic_node)

public:
	//! \brief Create an RTTI node.
	//! \details The node is added automatically to the global list.
	KM_RTTI_API basic_node();

	//! \brief Destroy an RTTI node.
	//! \details The node is removed automatically from the global list.
	KM_RTTI_API virtual ~basic_node();

protected:
	//! \brief Execute the initialization logic associated to this node.
	//! \details This function is executed during the RTTI system startup.
	//! This function won't be executed if the node is created after the RTTI system.
	virtual void init() = 0;

	//! \brief Execute the finalization logic associated to this node.
	//! \details This function is executed during the RTTI system shutdown.
	//! This function won't be executed if the node is destroyed before the RTTI system.
	virtual void fini() = 0;

private:
	basic_node* m_next;
	basic_node* m_previous;
};

}
