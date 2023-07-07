//!
//! @file   object.cc
//! @author KanjiMachine
//! @brief  Type-erased object container.
//!

#include "object.h"

#include "assert_helper.h"
#include "variable.h"
#include "details/allocation.h"
#include "details/function_invocation.h"
#include "info/type_info.h"

// KM.Common
#include <KM/SpanUtils.h>

// C++
#include <algorithm>
#include <cstring>
#include <vector>

namespace km::rtti
{
Object::Object() :
	m_type(),
	m_traits(ETrait::None)
{
	m_storage.pData = nullptr;
}

Object::Object(Object const& t_other) :
	Object()
{
	CopyFrom(t_other);
}

Object::Object(Object&& t_other) :
	Object()
{
	MoveFrom(std::move(t_other));
}

Object::~Object()
{
	Destroy();
}

Object& Object::operator=(Object const& t_other)
{
	if (this != &t_other)
	{
		CopyFrom(t_other);
	}

	return *this;
}

Object& Object::operator=(Object&& t_other)
{
	if (this != &t_other)
	{
		MoveFrom(std::move(t_other));
	}

	return *this;
}

void* Object::Cast(Type t_type) const
{
	// Prevent cv-qualifiers from being casted away.
	if (IsConst() || IsVolatile())
	{
		return nullptr;
	}

	return const_cast<void*>(ConstVolatileCast(t_type));
}

void const* Object::ConstCast(Type t_type) const
{
	// Prevent volatile-ness from being casted away.
	if (IsVolatile())
	{
		return nullptr;
	}

	return const_cast<void const*>(ConstVolatileCast(t_type));
}

void volatile* Object::VolatileCast(Type t_type) const
{
	// Prevent const-ness from being casted away.
	if (IsConst())
	{
		return nullptr;
	}

	return const_cast<void volatile*>(ConstVolatileCast(t_type));
}

void const volatile* Object::ConstVolatileCast(Type t_type) const
{
	void const volatile* const pData = GetData();
	if (m_type == t_type)
	{
		// Same type.
		return pData;
	}

	// Go through the type and cast to the base class.
	return m_type.CastToBase(t_type, pData);
}

namespace detail_Object
{
//! @brief Determine whether an object of the given type can be stored in an Object's local storage or not.
//! @return true if it's ok to use the local storage, false otherwise.
static bool canStoreLocally(info::TypeInfo const& t_info)
{
	if constexpr (Object::HasLocalStorage())
	{
		// An object can be stored in local storage if the following conditions are met:
		// - The type doesn't have the AlwaysAllocated trait (it disables the use of local storage for the type);
		// - The storage satisfies the size and alignment requirements of the type;
		// - The type is move-constructible (moving Object via std::move() requires local values to be move-constructed into the new Object).
		return
			!t_info.GetTraits().HasAny(info::ETypeTrait::AlwaysAllocated) &&
			(t_info.GetSize() <= Object::kLocalStorageSize) &&
			(t_info.GetAlignment() <= Object::kLocalStorageAlignment) &&
			t_info.GetTraits().HasAny(info::ETypeTrait::MoveConstructible);
	}
	else
	{
		// Local storage is disabled.
		return false;
	}
}
}

bool Object::Create(DefaultConstructTag, Type t_type)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid())
	{
		return false;
	}

	info::TypeInfo const& info = *(t_type.m_pInfo);
	if (!info.GetTraits().HasAll(info::ETypeTrait::DefaultConstructible | info::ETypeTrait::Destructible))
	{
		// The type is not default constructible or not destructible.
		return false;
	}

	if (!Allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// Invoke the custom default constructor if available.
	// Nothing to do for trivially default constructible types.
	if (info.GetCustomDefaultConstructor())
	{
		info.GetCustomDefaultConstructor()(info, GetData(), false);
	}

	return true;
}

bool Object::Create(ValueConstructTag, Type t_type)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid())
	{
		return false;
	}

	info::TypeInfo const& info = *(t_type.m_pInfo);
	if (!info.GetTraits().HasAll(info::ETypeTrait::DefaultConstructible | info::ETypeTrait::Destructible))
	{
		// The type is not default constructible or not destructible.
		return false;
	}

	if (!Allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// Invoke the custom default constructor if available.
	void* const pData = GetData();
	if (info.GetCustomDefaultConstructor())
	{
		info.GetCustomDefaultConstructor()(info, pData, true);
	}
	else
	{
		// Use std::memset() for trivially default constructible types.
		std::memset(pData, 0, info.GetSize());
	}

	return true;
}

bool Object::Create(CopyConstructTag, Type t_type, void const* t_pOther)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid() || (t_pOther == nullptr))
	{
		return false;
	}

	info::TypeInfo const& info = *(t_type.m_pInfo);
	if (!info.GetTraits().HasAll(info::ETypeTrait::CopyConstructible | info::ETypeTrait::Destructible))
	{
		// The type is not copy constructible or not destructible.
		return false;
	}

	if (!Allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// Invoke the custom copy constructor if available.
	void* const pData = GetData();
	if (info.GetCustomCopyConstructor())
	{
		info.GetCustomCopyConstructor()(info, pData, t_pOther);
	}
	else
	{
		// Use std::memcpy() for trivially copy constructible types.
		std::memcpy(pData, t_pOther, info.GetSize());
	}

	return true;
}

bool Object::Create(MoveConstructTag, Type t_type, void* t_pOther)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid() || (t_pOther == nullptr))
	{
		return false;
	}

	info::TypeInfo const& info = *(t_type.m_pInfo);
	if (!info.GetTraits().HasAll(info::ETypeTrait::MoveConstructible | info::ETypeTrait::Destructible))
	{
		// The type is not move constructible or not destructible.
		return false;
	}

	if (!Allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// Invoke the custom move constructor if available.
	void* const pData = GetData();
	if (info.GetCustomMoveConstructor())
	{
		info.GetCustomMoveConstructor()(info, pData, t_pOther);
	}
	else
	{
		// Use std::memcpy() for trivially move constructible types.
		std::memcpy(pData, t_pOther, info.GetSize());
	}

	return true;
}

bool Object::Create(CustomConstructTag, Type t_type, km::Span<Object const> t_args)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid())
	{
		return false;
	}

	info::TypeInfo const& info = *(t_type.m_pInfo);
	if (!info.GetTraits().HasAny(info::ETypeTrait::Destructible))
	{
		// The type is not destructible.
		return false;
	}

	// Find a constructor function that accepts the given arguments.
	std::vector<CvrType> argumentsTypes;
	argumentsTypes.reserve(t_args.size());
	std::transform(
		t_args.cbegin(),
		t_args.cend(),
		std::back_inserter(argumentsTypes),
		[](Object const& t_object) { return t_object.GetCvrType(); });

	Function const constructor = m_type.FindConstructor(toSpan(argumentsTypes), ELookupOption::ActualArguments | ELookupOption::DefaultArguments);
	argumentsTypes.clear();
	if (!constructor)
	{
		// Couldn't find a compatible constructor.
		return false;
	}

	// Invoke the constructor.
	detail_rtti::ObjectReturnValue returnValue(*this, CvrType{ t_type });
	return detail_rtti::invoke(*constructor.m_pInfo, returnValue, nullptr, t_args);
}

bool Object::Create(ReferenceConstructTag, Type t_type, void* t_pObject)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid() || (t_pObject == nullptr))
	{
		return false;
	}

	m_storage.pData = t_pObject;
	m_traits = ETrait::Reference;
	m_type = t_type;
	return true;
}

bool Object::Create(ConstReferenceConstructTag, Type t_type, void const* t_pObject)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid() || (t_pObject == nullptr))
	{
		return false;
	}

	m_storage.pData = const_cast<void*>(t_pObject);
	m_traits = ETrait::Const | ETrait::Reference;
	m_type = t_type;
	return true;
}

bool Object::Create(VolatileReferenceConstructTag, Type t_type, void volatile* t_pObject)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid() || (t_pObject == nullptr))
	{
		return false;
	}

	m_storage.pData = const_cast<void*>(t_pObject);
	m_traits = ETrait::Volatile | ETrait::Reference;
	m_type = t_type;
	return true;
}

bool Object::Create(ConstVolatileReferenceConstructTag, Type t_type, void const volatile* t_pObject)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid() || (t_pObject == nullptr))
	{
		return false;
	}

	m_storage.pData = const_cast<void*>(t_pObject);
	m_traits = ETrait::Const | ETrait::Volatile | ETrait::Reference;
	m_type = t_type;
	return true;
}

bool Object::Create(UninitializedConstructTag, Type t_type)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid())
	{
		return false;
	}

	info::TypeInfo const& info = *(t_type.m_pInfo);
	if (!info.GetTraits().HasAny(info::ETypeTrait::Destructible))
	{
		// The type is not destructible.
		return false;
	}

	if (!Allocate(t_type))
	{
		// Memory allocation for value failed.
		return false;
	}

	// The object is considered uninitialized until SetInitialized() is called.
	m_traits.Add(ETrait::Uninitialized);

	return true;
}

bool Object::Destroy()
{
	if (!m_type.IsValid())
	{
		// Nothing to destroy.
		return false;
	}

	if (!IsReference())
	{
		info::TypeInfo const& info = *(m_type.m_pInfo);

		if (!IsUninitialized() && info.GetCustomDestructor())
		{
			// Invoke the custom destructor if available.
			// Nothing to do for trivially destructible types.
			info.GetCustomDestructor()(info, GetData());
		}

		if (!IsLocal())
		{
			// Deallocate the object's memory.
			detail_rtti::Deallocate(info, m_storage.pData);
		}
	}

	m_type = {};
	m_storage.pData = nullptr;
	m_traits = ETrait::None;

	return true;
}

Object Object::Convert(Type t_destinationType) const
{
	// Empty objects cannot be converted.
	if (IsEmpty() || !t_destinationType.IsValid())
	{
		return {};
	}

	// This is not supported for volatile values; a converter function is required for those.
	if (!IsVolatile() && (t_destinationType == m_type))
	{
		// Conversion to the same type is trivial. Return a copy.
		return Copy();
	}

	LookupOptions const options =
		(ELookupOption::ConstThis * IsConst()) |
		(ELookupOption::VolatileThis * IsVolatile());

	// Try with converting constructors first.
	Function converter = t_destinationType.FindConvertingConstructor(m_type, options);
	if (converter.IsValid())
	{
		// Invoke the constructor.
		// If the invocation fails then result object will remain empty.
		Object result;
		detail_rtti::ObjectReturnValue returnValue(result, CvrType{ t_destinationType });
		detail_rtti::invoke(*converter.m_pInfo, returnValue, nullptr, { this, 1 });
		return result;
	}

	// Try with conversion operators.
	converter = m_type.FindConversionOperator(t_destinationType, options);
	if (converter.IsValid())
	{
		// Invoke the conversion operator.
		// If the invocation fails then result object will remain empty.
		Object result;
		detail_rtti::ObjectReturnValue returnValue(result, CvrType{ t_destinationType });
		detail_rtti::invoke(*converter.m_pInfo, returnValue, GetData(), {});
		return result;
	}

	// No conversion path to the destination type.
	return {};
}

bool Object::Assign(CopyConstructTag, Object const& t_other) const
{
	// The types must be the same, no slicing allowed.
	if (IsEmpty() || IsConst() || IsVolatile() || t_other.IsVolatile() || (m_type != t_other.m_type))
	{
		return false;
	}

	info::TypeInfo const& info = *(m_type.m_pInfo);
	if (!info.GetTraits().HasAny(info::ETypeTrait::CopyAssignable))
	{
		// Not copy assignable.
		return false;
	}

	void* const pData = GetData();
	void const* const pOther = t_other.GetData();
	if (info.GetCustomCopyAssignmentOperator())
	{
		// Use copy assignment operator.
		info.GetCustomCopyAssignmentOperator()(info, pData, pOther);
	}
	else
	{
		// The type is trivially copy assignable; use std::memcpy.
		// Guard against self-assignment.
		if (pData != pOther)
		{
			std::memcpy(pData, pOther, info.GetSize());
		}
	}

	return true;
}

bool Object::Assign(MoveConstructTag, Object const& t_other) const
{
	// The types must be the same, no slicing allowed.
	if (IsEmpty() || IsConst() || t_other.IsConst() || IsVolatile() || t_other.IsVolatile() || (m_type != t_other.m_type))
	{
		return false;
	}

	info::TypeInfo const& info = *(m_type.m_pInfo);
	if (!info.GetTraits().HasAny(info::ETypeTrait::MoveAssignable))
	{
		// Not move assignable.
		return false;
	}

	void* const pData = GetData();
	void* const pOther = t_other.GetData();
	if (info.GetCustomMoveAssignmentOperator())
	{
		// Use move assignment operator.
		info.GetCustomMoveAssignmentOperator()(info, pData, pOther);
	}
	else
	{
		// The type is trivially move assignable; use std::memcpy.
		// Guard against self-assignment.
		if (pData != pOther)
		{
			std::memcpy(pData, pOther, info.GetSize());
		}
	}

	return true;
}

Object Object::Copy() const
{
	if (IsVolatile())
	{
		return {};
	}

	Object reference;
	reference.Create(kCopyConstruct, m_type, GetData());
	return reference;
}

Object Object::Move() const
{
	if (IsVolatile())
	{
		return {};
	}

	Object reference;
	reference.Create(kMoveConstruct, m_type, GetData());
	return reference;
}

Object Object::Reference() const
{
	void* const pData = GetData();
	Object reference;
	if (IsVolatile())
	{
		if (IsConst())
		{
			reference.Create(kConstVolatileReferenceConstruct, m_type, pData);
		}
		else
		{
			reference.Create(kVolatileReferenceConstruct, m_type, pData);
		}
	}
	else
	{
		if (IsConst())
		{
			reference.Create(kConstReferenceConstruct, m_type, pData);
		}
		else
		{
			reference.Create(kReferenceConstruct, m_type, pData);
		}
	}
	return reference;
}

Object Object::ConstReference() const
{
	void* const pData = GetData();
	Object reference;
	if (IsVolatile())
	{
		reference.Create(kConstVolatileReferenceConstruct, m_type, pData);
	}
	else
	{
		reference.Create(kConstReferenceConstruct, m_type, pData);
	}
	return reference;
}

Object Object::VolatileReference() const
{
	void* const pData = GetData();
	Object reference;
	if (IsConst())
	{
		reference.Create(kConstVolatileReferenceConstruct, m_type, pData);
	}
	else
	{
		reference.Create(kVolatileReferenceConstruct, m_type, pData);
	}
	return reference;
}

Object Object::ConstVolatileReference() const
{
	Object reference;
	reference.Create(kConstVolatileReferenceConstruct, m_type, GetData());
	return reference;
}

Object Object::Dereference() const
{
	if (!m_type.CanBeDereferenced())
	{
		// Not a dereferenceable pointer.
		return {};
	}

	void* const pData = GetData();
	void const volatile* pPointee;
	if (IsVolatile())
	{
		// Pass the pointer in the "volatile slot".
		pPointee = m_type.m_pInfo->GetDereferenceOperator()(*m_type.m_pInfo, nullptr, pData);
	}
	else
	{
		// Pass the pointer in the "non-volatile slot".
		pPointee = m_type.m_pInfo->GetDereferenceOperator()(*m_type.m_pInfo, pData, nullptr);
	}
	if (pPointee == nullptr)
	{
		// A null pointer has been dereferenced.
		// Contrary to native C++ code, this is a valid scenario that produces an empty object.
		return {};
	}

	Object result;
	CvrType const& pointeeType = m_type.m_pInfo->GetPointeeType();
	Type const pointeeUnqualifiedType = pointeeType.GetUnqualifiedType();
	if (pointeeType.IsVolatile())
	{
		if (pointeeType.IsConst())
		{
			result.Create(kConstVolatileReferenceConstruct, pointeeUnqualifiedType, pPointee);
		}
		else
		{
			result.Create(kVolatileReferenceConstruct, pointeeUnqualifiedType, const_cast<void volatile*>(pPointee));
		}
	}
	else
	{
		if (pointeeType.IsConst())
		{
			result.Create(kConstReferenceConstruct, pointeeUnqualifiedType, const_cast<void const*>(pPointee));
		}
		else
		{
			result.Create(kReferenceConstruct, pointeeUnqualifiedType, const_cast<void*>(pPointee));
		}
	}
	return result;
}

Object Object::Access(std::string_view t_memberVariableName) const
{
	if (IsEmpty())
	{
		return {};
	}

	return m_type
		.FindVariable(t_memberVariableName, ELookupOption::BaseClasses)
		.Access(*this);
}

std::optional<Object> Object::Invoke(std::string_view t_memberFunctionName, km::Span<Object const> t_arguments) const
{
	if (IsEmpty())
	{
		return std::nullopt;
	}

	// Find a suitable function by checking against the arguments types.
	std::vector<CvrType> argumentTypes;
	argumentTypes.reserve(t_arguments.size());
	std::transform(
		t_arguments.cbegin(),
		t_arguments.cend(),
		std::back_inserter(argumentTypes),
		[](Object const& t_object) { return t_object.GetCvrType(); });

	LookupOptions const options =
		ELookupOption::BaseClasses |
		ELookupOption::ActualArguments |
		ELookupOption::DefaultArguments |
		(ELookupOption::ConstThis * IsConst()) |
		(ELookupOption::VolatileThis * IsVolatile());

	return m_type
		.FindFunction(t_memberFunctionName, toSpan(argumentTypes), options)
		.Invoke(*this, t_arguments);
}

void Object::SetConst()
{
	m_traits.Add(ETrait::Const);
}

void Object::SetInitialized()
{
	m_traits.Remove(ETrait::Uninitialized);
}

void* Object::GetData() const
{
	if (IsLocal())
	{
		return &m_storage.localData;
	}
	else
	{
		return m_storage.pData;
	}
}

bool Object::Allocate(Type t_type)
{
	info::TypeInfo const& info = *(t_type.m_pInfo);
	if (detail_Object::canStoreLocally(info))
	{
		// Use local storage.
		m_traits.Add(ETrait::Local);
	}
	else
	{
		// Allocate memory for the object.
		m_storage.pData = detail_rtti::Allocate(info);
		if (m_storage.pData == nullptr)
		{
			// Allocation failed.
			return false;
		}
	}

	m_type = t_type;
	return true;
}

void Object::CopyFrom(Object const& t_other)
{
	// Destroy this object first.
	Destroy();

	if (!t_other.IsEmpty())
	{
		if (t_other.IsReference())
		{
			// Clone the reference itself.
			m_storage.pData = t_other.m_storage.pData;
			m_type = t_other.m_type;
			m_traits = t_other.m_traits;
		}
		else if (!t_other.IsVolatile()) // Only references can be volatile so this should not happen.
		{
			// Create a copy.
			Create(kCopyConstruct, t_other.GetType(), t_other.GetData());
		}
	}
}

void Object::MoveFrom(Object&& t_other)
{
	// Destroy this object first.
	Destroy();

	// If the object is not stored in local storage then we "move" the pointer instead of invoking the move constructor,
	// even if the object's value is not a reference.

	if (t_other.IsLocal())
	{
		// Only references can be volatile.
		KM_RTTI_ASSERT(!t_other.IsVolatile(), "Found object with local volatile value. This is not supported and should not happen!");

		// We must perform move construction.
		// This requires the type to be both move-constructible and destructible, which should be guaranteed by detail_Object::canStoreLocally().
		info::TypeInfo const& info = *(t_other.m_type.m_pInfo);
		KM_RTTI_ASSERT(info.GetTraits().HasAll(info::ETypeTrait::MoveConstructible | info::ETypeTrait::Destructible), "Found object with local value that is not move-constructible or destructible. It's not possible to move this object!");

		if (info.GetCustomMoveConstructor())
		{
			// Use the move constructor.
			info.GetCustomMoveConstructor()(info, &m_storage.localData, &t_other.m_storage.localData);
		}
		else
		{
			// Type is trivially move constructible; use std::memcpy.
			std::memcpy(&m_storage.localData, &t_other.m_storage.localData, info.GetSize());
		}

		// Destroy the other object.
		// The type is guaranteed to be destructible, otherwise it would not be possible to place it in an Object.
		// Trivially destructible types do not have a destructor.
		if (info.GetCustomDestructor())
		{
			// Use the destructor.
			info.GetCustomDestructor()(info, &t_other.m_storage.localData);
		}
	}
	else
	{
		// Move the pointer.
		m_storage.pData = std::exchange(t_other.m_storage.pData, nullptr);
	}

	m_type = std::move(t_other.m_type);
	m_traits = std::exchange(t_other.m_traits, ETrait::None);
}
}
