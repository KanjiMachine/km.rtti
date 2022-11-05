//!
//! @file   Info/TypeInfo.cc
//! @author KanjiMachine
//! @brief  Type info object.
//!

#include "Info/TypeInfo.h"

#include "Object.h"
#include "Registry.h"
#include "System.h"
#include "SystemPrivate.h"
#include "Type.h"
#include "Info/VariableInfo.h"

// C++
#include <new>

namespace km::rtti::info
{
namespace detail_TypeInfo
{
//! @brief Perform in-place value initialization of t_object.
template<typename T>
static void Initialize(T& t_object)
{
	::new (&t_object) T{};
}

//! @brief Perform in-place destruction of t_object.
template<typename T>
static void Destroy(T& t_object)
{
	t_object.~T();
}

static bool TypeInfoDataHandler(ExtendableInfo& t_info, DataHandler const& t_handler, Object const& t_data, bool t_isAdded)
{
	if (t_handler.fnHandlerType)
	{
		return t_handler.fnHandlerType({ &static_cast<TypeInfo&>(t_info) }, t_data, t_isAdded);
	}

	return true;
}
}

TypeInfo::TypeInfo(ECategory t_category) :
	SafeInfo(),
	ExtendableInfo(&detail_TypeInfo::TypeInfoDataHandler),
	category(t_category),
	traits(ETrait::None),
	name(),
	size(0),
	alignment(0),
	fnAllocator(nullptr),
	fnDeallocator(nullptr),
	fnDefaultConstructor(nullptr),
	fnCopyConstructor(nullptr),
	fnMoveConstructor(nullptr),
	fnDestructor(nullptr),
	fnCopyAssignmentOperator(nullptr),
	fnMoveAssignmentOperator(nullptr),
	functions()
{
	// Initialize the union members according to the category.
	switch (category)
	{
	case TypeInfo::ECategory::Pointer:
		detail_TypeInfo::Initialize(pointerSpecific.pointeeType);
		detail_TypeInfo::Initialize(pointerSpecific.fnDereferenceOperator);
		break;

	case TypeInfo::ECategory::Enum:
		detail_TypeInfo::Initialize(enumSpecific.underlyingType);
		detail_TypeInfo::Initialize(enumSpecific.fnGetEnumeratorsProperties);
		break;

	case TypeInfo::ECategory::Class:
		detail_TypeInfo::Initialize(classSpecific.baseClasses);
		detail_TypeInfo::Initialize(classSpecific.variables);
		break;

	case TypeInfo::ECategory::Function:
		detail_TypeInfo::Initialize(functionSpecific.returnType);
		detail_TypeInfo::Initialize(functionSpecific.argumentsTypes);
		break;

	default:
		break;
	}

	// Register this type with the global registry.
	detail::s_pGlobalRegistry->AddType({ this });
}

TypeInfo::~TypeInfo()
{
	// Unregister this type from the global registry.
	detail::s_pGlobalRegistry->RemoveType({ this });

	// Destroy the union members according to the category.
	switch (category)
	{
	case TypeInfo::ECategory::Pointer:
		detail_TypeInfo::Destroy(pointerSpecific.fnDereferenceOperator);
		detail_TypeInfo::Destroy(pointerSpecific.pointeeType);
		break;

	case TypeInfo::ECategory::Enum:
		detail_TypeInfo::Destroy(enumSpecific.fnGetEnumeratorsProperties);
		detail_TypeInfo::Destroy(enumSpecific.underlyingType);
		break;

	case TypeInfo::ECategory::Class:
		detail_TypeInfo::Destroy(classSpecific.variables);
		detail_TypeInfo::Destroy(classSpecific.baseClasses);
		break;

	case TypeInfo::ECategory::Function:
		detail_TypeInfo::Destroy(functionSpecific.returnType);
		detail_TypeInfo::Destroy(functionSpecific.argumentsTypes);
		break;

	default:
		break;
	}
}
}
