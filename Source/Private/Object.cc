//!
//! @file   Object.cc
//! @author KanjiMachine
//! @brief  Type-erased object container.
//!

#include "Object.h"

#include "Details/Allocation.h"
#include "Details/FunctionInvocation.h"
#include "Variable.h"

#include "Info/TypeInfo.h"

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
	// Prevent const-ness from being casted away.
	if (IsConst())
	{
		return nullptr;
	}

	return const_cast<void*>(ConstCast(t_type));
}

void const* Object::ConstCast(Type t_type) const
{
	if (m_type == t_type)
	{
		// Same type.
		return GetData();
	}

	// Go through the type info and cast to the base class.
	return m_type.CastToBase(t_type, GetData());
}

namespace detail_Object
{
//! @brief Determine whether an object of the given type can be stored in an Object's local storage or not.
//! @return true if it's ok to use the local storage, false otherwise.
static bool CanStoreLocally(info::TypeInfo const& t_info)
{
	if constexpr (Object::HasLocalStorage())
	{
		// An object can be stored in local storage if the following conditions are met:
		// - The type doesn't have the AlwaysAllocated trait (it disables the use of local storage for the type);
		// - The storage satisfies the size and alignment requirements of the type;
		// - The type is move-constructible (moving Object via std::move() requires local values to be move-constructed into the new Object).
		return
			!t_info.traits.HasAny(info::TypeInfo::ETrait::AlwaysAllocated) &&
			(t_info.size <= Object::kLocalStorageSize) &&
			(t_info.alignment <= Object::kLocalStorageAlignment) &&
			t_info.traits.HasAny(info::TypeInfo::ETrait::MoveConstructible);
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
	if (!info.traits.HasAll(info::TypeInfo::ETrait::DefaultConstructible | info::TypeInfo::ETrait::Destructible))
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
	if (info.fnDefaultConstructor)
	{
		info.fnDefaultConstructor(info, GetData(), false);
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
	if (!info.traits.HasAll(info::TypeInfo::ETrait::DefaultConstructible | info::TypeInfo::ETrait::Destructible))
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
	if (info.fnDefaultConstructor)
	{
		info.fnDefaultConstructor(info, pData, true);
	}
	else
	{
		// Use std::memset() for trivially default constructible types.
		std::memset(pData, 0, info.size);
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
	if (!info.traits.HasAll(info::TypeInfo::ETrait::CopyConstructible | info::TypeInfo::ETrait::Destructible))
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
	if (info.fnCopyConstructor)
	{
		info.fnCopyConstructor(info, pData, t_pOther);
	}
	else
	{
		// Use std::memcpy() for trivially copy constructible types.
		std::memcpy(pData, t_pOther, info.size);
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
	if (!info.traits.HasAll(info::TypeInfo::ETrait::MoveConstructible | info::TypeInfo::ETrait::Destructible))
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
	if (info.fnMoveConstructor)
	{
		info.fnMoveConstructor(info, pData, t_pOther);
	}
	else
	{
		// Use std::memcpy() for trivially move constructible types.
		std::memcpy(pData, t_pOther, info.size);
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
	if (!info.traits.HasAny(info::TypeInfo::ETrait::Destructible))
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

	Function const constructor = m_type.FindConstructor(ToSpan(argumentsTypes), ELookupOption::ActualArguments | ELookupOption::DefaultArguments);
	argumentsTypes.clear();
	if (!constructor)
	{
		// Couldn't find a compatible constructor.
		return false;
	}

	// Invoke the constructor.
	detail_rtti::ObjectReturnValue returnValue(*this, CvrType{ t_type });
	return detail_rtti::Invoke(*constructor.m_pInfo, returnValue, nullptr, t_args);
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

bool Object::Create(UninitializedConstructTag, Type t_type)
{
	// Cannot create another value if there's one already.
	if (m_type.IsValid() || !t_type.IsValid())
	{
		return false;
	}

	info::TypeInfo const& info = *(t_type.m_pInfo);
	if (!info.traits.HasAny(info::TypeInfo::ETrait::Destructible))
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

		if (!IsUninitialized() && info.fnDestructor)
		{
			// Invoke the custom destructor if available.
			// Nothing to do for trivially destructible types.
			info.fnDestructor(info, GetData());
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

	if (t_destinationType == m_type)
	{
		// Conversion to the same type is trivial. Return a copy.
		return Copy();
	}

	// Try with converting constructors first.
	Function converter = t_destinationType.FindConvertingConstructor(m_type);
	if (converter.IsValid())
	{
		// Invoke the constructor.
		// If the invocation fails then result object will remain empty.
		Object result;
		detail_rtti::ObjectReturnValue returnValue(result, CvrType{ t_destinationType });
		detail_rtti::Invoke(*converter.m_pInfo, returnValue, nullptr, { this, 1 });
		return result;
	}

	// Try with conversion operators.
	converter = m_type.FindConversionOperator(t_destinationType);
	if (converter.IsValid())
	{
		// Invoke the conversion operator.
		// If the invocation fails then result object will remain empty.
		Object result;
		detail_rtti::ObjectReturnValue returnValue(result, CvrType{ t_destinationType });
		detail_rtti::Invoke(*converter.m_pInfo, returnValue, GetData(), {});
		return result;
	}

	// No conversion path to the destination type.
	return {};
}

bool Object::Assign(CopyConstructTag, Object const& t_other) const
{
	// The types must be the same, no slicing allowed.
	if (IsEmpty() || IsConst() || (m_type != t_other.m_type))
	{
		return false;
	}

	info::TypeInfo const& info = *(m_type.m_pInfo);
	if (!info.traits.HasAny(info::TypeInfo::ETrait::CopyAssignable))
	{
		// Not copy assignable.
		return false;
	}

	void* const pData = GetData();
	void const* const pOther = t_other.GetData();
	if (info.fnCopyAssignmentOperator)
	{
		// Use copy assignment operator.
		info.fnCopyAssignmentOperator(info, pData, pOther);
	}
	else
	{
		// The type is trivially copy assignable; use std::memcpy.
		// Guard against self-assignment.
		if (pData != pOther)
		{
			std::memcpy(pData, pOther, info.size);
		}
	}

	return true;
}

bool Object::Assign(MoveConstructTag, Object const& t_other) const
{
	// The types must be the same, no slicing allowed.
	if (IsEmpty() || IsConst() || t_other.IsConst() || (m_type != t_other.m_type))
	{
		return false;
	}

	info::TypeInfo const& info = *(m_type.m_pInfo);
	if (!info.traits.HasAny(info::TypeInfo::ETrait::MoveAssignable))
	{
		// Not move assignable.
		return false;
	}

	void* const pData = GetData();
	void* const pOther = t_other.GetData();
	if (info.fnMoveAssignmentOperator)
	{
		// Use move assignment operator.
		info.fnMoveAssignmentOperator(info, pData, pOther);
	}
	else
	{
		// The type is trivially move assignable; use std::memcpy.
		// Guard against self-assignment.
		if (pData != pOther)
		{
			std::memcpy(pData, pOther, info.size);
		}
	}

	return true;
}

Object Object::Copy() const
{
	Object reference;
	reference.Create(kCopyConstruct, m_type, GetData());
	return reference;
}

Object Object::Move() const
{
	Object reference;
	reference.Create(kMoveConstruct, m_type, GetData());
	return reference;
}

Object Object::Reference() const
{
	Object reference;
	reference.Create(kReferenceConstruct, m_type, GetData());
	return reference;
}

Object Object::ConstReference() const
{
	Object constReference;
	constReference.Create(kConstReferenceConstruct, m_type, GetData());
	return constReference;
}


Object Object::Dereference() const
{
	if (!m_type.CanBeDereferenced())
	{
		// Not a dereferenceable pointer.
		return {};
	}

	CvrType const pointeeType = m_type.m_pInfo->pointerSpecific.pointeeType;
	if (pointeeType.IsVolatile())
	{
		// Dereferencing pointers to volatile types is not supported.
		return {};
	}

	void const* const pPointee = m_type.m_pInfo->pointerSpecific.fnDereferenceOperator(*m_type.m_pInfo, GetData());
	if (pPointee == nullptr)
	{
		// A null pointer has been dereferenced.
		// Contrary to native C++ code, this is a valid scenario that produces an empty object.
		return {};
	}

	Object result;
	if (pointeeType.IsConst())
	{
		result.Create(kConstReferenceConstruct, pointeeType.GetUnqualifiedType(), pPointee);
	}
	else
	{
		result.Create(kReferenceConstruct, pointeeType.GetUnqualifiedType(), const_cast<void*>(pPointee));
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

	return m_type
		.FindFunction(t_memberFunctionName, ToSpan(argumentTypes), ELookupOption::BaseClasses | ELookupOption::ActualArguments | ELookupOption::DefaultArguments)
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
	if (detail_Object::CanStoreLocally(info))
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
		else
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
		// We must perform move construction.
		info::TypeInfo const& info = *(t_other.m_type.m_pInfo);
		if (!info.traits.HasAll(info::TypeInfo::ETrait::MoveConstructible | info::TypeInfo::ETrait::Destructible))
		{
			// We can't move the stored object, or its type is not destructible. Refuse the move.
			// This should not happen as values of non-move-constructible types are not stored locally.
			return;
		}

		if (info.fnMoveConstructor)
		{
			// Use the move constructor.
			info.fnMoveConstructor(info, &m_storage.localData, &t_other.m_storage.localData);
		}
		else
		{
			// Type is trivially move constructible; use std::memcpy.
			std::memcpy(&m_storage.localData, &t_other.m_storage.localData, info.size);
		}

		// Destroy the other object.
		// The type is guaranteed to be destructible, otherwise it would not be possible to place it in an Object.
		// Trivially destructible types do not have a destructor.
		if (info.fnDestructor)
		{
			// Use the destructor.
			info.fnDestructor(info, &t_other.m_storage.localData);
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
