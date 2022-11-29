//!
//! @file   System.cc
//! @author KanjiMachine
//! @brief  RTTI system and global registry API.
//!

#include "System.h"

#include "SystemPrivate.h"

// C++
#include <vector>
#include <iostream>

namespace km::rtti
{
namespace detail_rtti
{
static System* s_pSystem = nullptr;

SystemPrivate::StaticNode* SystemPrivate::StaticNode::s_pStaticNodeList = nullptr;

SystemPrivate::StaticNode::StaticNode() :
  m_pInfo(),
  m_pNext(s_pStaticNodeList),
  m_pPrevious(nullptr)
{
  // Add this entry to the static list.
  s_pStaticNodeList = this;
  if (m_pNext)
  {
    m_pNext->m_pPrevious = this;
  }
}

SystemPrivate::StaticNode::~StaticNode()
{
  // Destroy the info object if still there.
  DeleteInfo();
  
  // Remove this entry from the static list.
  if (m_pPrevious == nullptr)
  {
    // This was the first object in the list.
    s_pStaticNodeList = m_pNext;
  }
  else
  {
    m_pPrevious->m_pNext = m_pNext;
  }

  if (m_pNext)
  {
    m_pNext->m_pPrevious = m_pPrevious;
  }
}

info::BaseInfo* SystemPrivate::StaticNode::GetOrCreateInfo()
{
  //! Query calls are temporarily disabled inside a safe info handler, since this might cause an accidental re-creation
  //! of an already destroyed info object, which might lead to a crash when the StaticNode is destroyed.
  if (s_isInsideInfoCleanupHandler)
  {
    return nullptr;
  }

  // Don't initialize the info object if the global registry is not available yet.
  if (m_pInfo || (s_pGlobalRegistry == nullptr))
  {
    return m_pInfo.get();
  }

  // Create and initialize the info object.
  CreateInfo(m_pInfo);
  return m_pInfo.get();
}

void SystemPrivate::StaticNode::DeleteInfo()
{
  m_pInfo.reset();
}

ExtenderNode::ExtenderNode(Callback t_fnCallback) :
	m_fnCallback(t_fnCallback),
	m_pNext(nullptr),
	m_pPrevious(nullptr)
{
}

ExtenderNode::~ExtenderNode()
{
}

void ExtenderNode::Execute() const
{
	if (m_fnCallback)
	{
		m_fnCallback();
	}
}

void ExtenderNode::AddToNodeList(ExtenderNode*& t_pNodeList)
{
	// Insert this at the beginning of the node list.
	m_pNext = t_pNodeList;
	t_pNodeList = this;
	if (m_pNext)
	{
		m_pNext->m_pPrevious = this;
	}
}

void ExtenderNode::RemoveFromNodeList(ExtenderNode*& t_pNodeList)
{
	// Remove this from the node list.
	if (m_pPrevious == nullptr)
	{
		// This was the first object in the list.
		t_pNodeList = m_pNext;
	}
	else
	{
		m_pPrevious->m_pNext = m_pNext;
	}

	if (m_pNext)
	{
		m_pNext->m_pPrevious = m_pPrevious;
	}

	m_pPrevious = nullptr;
	m_pNext = nullptr;
}
}

struct System::Private
{
  Registry globalRegistry;
};

System::System() :
  m_pPrivate(new Private)
{
  // Only one system object can be used at a time.
  if (detail_rtti::s_pSystem == nullptr)
  {
    detail_rtti::s_pSystem = this;
    detail_rtti::s_pGlobalRegistry = &m_pPrivate->globalRegistry;

    // Process the static node list and create the info objects.
    for (detail_rtti::SystemPrivate::StaticNode* pNode = detail_rtti::SystemPrivate::StaticNode::s_pStaticNodeList; pNode != nullptr; pNode = pNode->m_pNext)
    {
      pNode->GetOrCreateInfo();
    }
  }
}

System::~System()
{
  // Don't do anything if this wasn't the actual system object.
  if (detail_rtti::s_pSystem == this)
  {
    // Unregister all the types from the global registry.
    m_pPrivate->globalRegistry.Clear();

    // Process the static list.
    // Destroy the info objects.
    for (detail_rtti::SystemPrivate::StaticNode* pNode = detail_rtti::SystemPrivate::StaticNode::s_pStaticNodeList; pNode != nullptr; pNode = pNode->m_pNext)
    {
      pNode->DeleteInfo();
    }

    detail_rtti::s_pGlobalRegistry = nullptr;
    detail_rtti::s_pSystem = nullptr;
  }

  delete m_pPrivate;
}

bool isSystemReady()
{
  return (detail_rtti::s_pSystem != nullptr);
}

namespace global_registry
{
Registry const& get()
{
  return *detail_rtti::s_pGlobalRegistry;
}

Span<Type const> getTypes()
{
  return get().GetTypes();
}

Span<Variable const> getVariables()
{
  return get().GetVariables();
}

Span<Function const> getFunctions()
{
  return get().GetFunctions();
}
}
}
