//!
//! @file   Details/FunctionInvocation.inl
//! @author KanjiMachine
//! @brief  Function invocation wrappers.
//!

#pragma once

#include "FunctionInvocation.h"

#include "Allocation.h"

#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"
#include "Info/TypeInfo.h"
#include "Object.h"
#include "Type.h"

// KM.Common
#include <KM/SpanUtils.h>

// C++
#include <array>
#include <vector>

namespace km::rtti::detail_rtti
{
namespace
{
//! @brief Wrapper around a container type that abstracts away some operations on it.
//! Specializations of this class must provide the following 2 member functions:
//! - void Reserve(std::size_t t_count);
//!     Reserve space in the container for the given amount of elements.
//!     Some containers (e.g. std::array) don't support this operation because they have a fixed size.
//! - ElementType& EmplaceBack();
//!     Emplace a new element in the container and return a non-const reference to it.
//!     ElementType is the type of the container's elements.
	template<typename TContainer>
class ContainerOps
{
	// If static_assert depends on the template parameter then it's not evaluated until template instantiation (where the general version should never be used).
	static_assert(std::is_same_v<TContainer, TContainer>, "ArgumentsContainer must be specialized in order to be used.");
};

//! @brief Specialization of ContainerOps for std::array.
template<typename TElement, std::size_t KSize>
class ContainerOps<std::array<TElement, KSize>>
{
public:
	using ElementType = TElement;
	using ArrayType   = std::array<TElement, KSize>;

public:
	ContainerOps(ArrayType& t_array) :
		m_array(t_array),
		m_currentIndex(0)
	{
	}

	void Reserve(std::size_t /*t_count*/)
	{
		// No op for arrays.
	}

	ElementType& EmplaceBack()
	{
		return m_array[m_currentIndex++];
	}

private:
	ArrayType&  m_array;
	std::size_t m_currentIndex;
};

//! @brief Specialization of ContainerOps for std::vector.
template<typename TElement, typename TAllocator>
class ContainerOps<std::vector<TElement, TAllocator>>
{
public:
	using ElementType = TElement;
	using VectorType  = std::vector<TElement, TAllocator>;

public:
	ContainerOps(VectorType& t_vector) :
		m_vector(t_vector)
	{
	}

	void Reserve(std::size_t t_count)
	{
		m_vector.reserve(t_count);
	}

	ElementType& EmplaceBack()
	{
		m_vector.emplace_back();
		return m_vector.back();
	}

private:
	VectorType& m_vector;
};

//! @brief Convert the actual arguments to match the formal arguments types.
//! @param t_outArguments Container that will store the converted arguments as void*.
//! @param t_outArgumentsPassedByValue Container that will store arguments passed by value as Object (arguments passed by value must to be copied).
//! @param t_formalArgumentsTypes The formal arguments types for the function that will be invoked.
//! @param t_actualArguments The actual arguments that will be passed to the function.
//! @return true if the actual arguments are compatible with the function signature and the function can be invoked; false otherwise.
template<typename TOutVector, typename TValuesVector>
bool GetArgumentsSpan(TOutVector& t_outArguments, TValuesVector& t_outArgumentsPassedByValue, std::vector<std::unique_ptr<info::FormalArgumentInfo>> const& t_formalArgumentsTypes, Span<Object const> t_actualArguments)
{
	// No need for SFINAE here.
	static_assert(std::is_same_v<void*, typename TOutVector::value_type>, "t_outArguments must contain elements of type 'void*'.");
	static_assert(std::is_same_v<Object, typename TValuesVector::value_type>, "t_outArgumentsPassedByValue must contain elements of type 'Object'.");

	size_t const formalArgumentsCount = t_formalArgumentsTypes.size();
	size_t const actualArgumentsCount = t_actualArguments.size();
	if (actualArgumentsCount > formalArgumentsCount)
	{
		// Too many arguments for this function call.
		return false;
	}

	ContainerOps<TOutVector> outArguments(t_outArguments);
	ContainerOps<TValuesVector> outArgumentsPassedByValue(t_outArgumentsPassedByValue);

	// Reserve space for output arguments if supported by the container type.
	outArguments.Reserve(formalArgumentsCount);

	for (std::size_t i = 0; i < formalArgumentsCount; ++i)
	{
		info::FormalArgumentInfo const* const pArgumentInfo = t_formalArgumentsTypes[i].get();
		if (pArgumentInfo == nullptr)
		{
			// @todo Assert.
			return false;
		}

		CvrType const formalArgumentType = pArgumentInfo->GetType();
		if (!formalArgumentType.IsValid())
		{
			// @todo Assert.
			return false;
		}
		Type const formalArgumentUnqualifiedType = formalArgumentType.GetUnqualifiedType();

		// Use the default value if there's no actual value for this formal argument.
		Object const& argumentValue = (i < actualArgumentsCount) ? t_actualArguments[i] : pArgumentInfo->GetDefaultValue();
		if (argumentValue.IsEmpty())
		{
			// Not enough arguments for this function call.
			return false;
		}

		void* pArgument = nullptr;
		if (formalArgumentType.IsReference())
		{
			// Argument passed by reference.
			if (formalArgumentType.IsConst())
			{
				pArgument = const_cast<void*>(argumentValue.ConstCast(formalArgumentUnqualifiedType));
			}
			else
			{
				// The object must be non-const too.
				pArgument = argumentValue.Cast(formalArgumentUnqualifiedType);
			}
		}
		else
		{
			// Argument passed by value.
			// Create a copy of the object and pass the copy to the function.
			void const* const pValueToCopy = argumentValue.ConstCast(formalArgumentUnqualifiedType);
			if (pValueToCopy == nullptr)
			{
				// Not compatible.
				return false;
			}

			Object& argumentByValue = outArgumentsPassedByValue.EmplaceBack();
			argumentByValue.Create(kCopyConstruct, formalArgumentUnqualifiedType, pValueToCopy);
			pArgument = argumentByValue.Cast(formalArgumentUnqualifiedType);
		}

		if (pArgument == nullptr)
		{
			// Argument not compatible.
			return false;
		}

		outArguments.EmplaceBack() = pArgument;
	}

	// All the arguments are compatible.
	return true;
}

//! @brief Call the function with the given (type-erased) arguments.
//! @param t_info The function to invoke.
//! @param t_returnValue An "Return Value Storage" object where the function's return value will be stored.
//! @param t_pThis The 'this' object.
//! @param t_arguments Span of type-erased arguments.
//! @return true if the function call succeeded; false otherwise.
template<typename TReturnValueStorage>
bool Invoke_Internal(info::FunctionInfo const& t_info, TReturnValueStorage& t_returnValue, void* t_pThis, Span<void* const> t_arguments)
{
	// How we call the function proxy depends on whether the function returns by value or reference.
	if (t_info.returnType.GetUnqualifiedType().IsVoid())
	{
		// Function has no return value.
		t_info.fnInvoke(t_info, nullptr, t_pThis, t_arguments);
		return true;
	}
	else if (t_info.returnType.IsLValueReference())
	{
		// Function returns by reference.
		void const volatile* const pResultReference = t_info.fnInvoke(t_info, nullptr, t_pThis, t_arguments);
		if (pResultReference)
		{
			// Function call succeeded.
			return t_returnValue.InitAsReference(const_cast<void*>(pResultReference));
		}
	}
	else
	{
		// Function returns by value.
		if (t_returnValue.InitAsValue() && t_info.fnInvoke(t_info, t_returnValue.GetPointer(), t_pThis, t_arguments))
		{
			// Function call succeeded.
			t_returnValue.FinalizeValue();
			return true;
		}
	}

	// Function call failed.
	return false;
}

inline ObjectReturnValue::ObjectReturnValue(Object& t_object, CvrType t_type) :
	m_object(t_object),
	m_type(t_type),
	m_destroyOnDestructor(true)
{
}

inline ObjectReturnValue::~ObjectReturnValue()
{
	if (m_destroyOnDestructor)
	{
		m_object.Destroy();
	}
}

inline void* ObjectReturnValue::GetPointer() const
{
	return m_object.Cast(m_type.GetUnqualifiedType());
}

inline bool ObjectReturnValue::InitAsReference(void* t_pValue)
{
	if (m_type.IsConst())
	{
		m_destroyOnDestructor = !m_object.Create(kConstReferenceConstruct, m_type.GetUnqualifiedType(), t_pValue);
	}
	else
	{
		m_destroyOnDestructor = !m_object.Create(kReferenceConstruct, m_type.GetUnqualifiedType(), t_pValue);
	}

	return !m_destroyOnDestructor;
}

inline bool ObjectReturnValue::InitAsValue()
{
	if (!m_object.IsEmpty())
	{
		return false;
	}

	m_destroyOnDestructor = true;
	return m_object.Create(kUninitializedConstruct, m_type.GetUnqualifiedType());
}

inline void ObjectReturnValue::FinalizeValue()
{
	m_destroyOnDestructor = false;
	m_object.SetInitialized();
	// Fix constness now.
	if (m_type.IsConst())
	{
		m_object.SetConst();
	}
}

inline AllocatingReturnValue::AllocatingReturnValue(info::TypeInfo const& t_typeInfo) :
	m_pValue(nullptr),
	m_typeInfo(t_typeInfo),
	m_deallocateOnDestructor(true)
{
}

inline AllocatingReturnValue::~AllocatingReturnValue()
{
	if (m_pValue && m_deallocateOnDestructor)
	{
		Deallocate(m_typeInfo, m_pValue);
	}
}

inline void* AllocatingReturnValue::GetPointer() const
{
	return m_pValue;
}

inline bool AllocatingReturnValue::InitAsReference(void* t_pValue)
{
	if (m_pValue)
	{
		return false;
	}

	m_pValue = t_pValue;
	m_deallocateOnDestructor = false;
	return true;
}

inline bool AllocatingReturnValue::InitAsValue()
{
	if (m_pValue)
	{
		return false;
	}

	m_pValue = Allocate(m_typeInfo);
	m_deallocateOnDestructor = true;
	return (m_pValue != nullptr);
}

inline void AllocatingReturnValue::FinalizeValue()
{
	m_deallocateOnDestructor = false;
}
}

template<typename TReturnValueStorage>
bool Invoke(info::FunctionInfo const& t_functionInfo, TReturnValueStorage& t_returnValue, void* t_pThis, Span<Object const> t_arguments)
{
#if KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
	// The purpose of this function is to optimize function calls by avoiding dynamic allocations when possible.
	// For function calls with 4 or less arguments we use std::array<> to store everything in the stack (the Object's
	// values might still be stored in the heap, but that's something we can't change). In case of 5 or more arguments
	// we fall back to dynamic std::vector<>.
	// The price we pay for this is:
	// - At compile time: an increased executable size due to the multiple template instances (although it shouldn't be a big problem);
	// - At run time: higher stack memory usage due to the arrays (the main reason why we should limit this optimization to very small values).
	switch (t_functionInfo.formalArguments.size())
	{
	case 1:
	{
		// Function call with 1 argument.
		std::array<void*, 1> arguments;
		std::array<Object, 1> argumentsByValue;
		if (GetArgumentsSpan(arguments, argumentsByValue, t_functionInfo.formalArguments, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return Invoke_Internal(t_functionInfo, t_returnValue, t_pThis, ToSpan(arguments));
		}
	}

	case 2:
	{
		// Function call with 2 arguments.
		std::array<void*, 2> arguments;
		std::array<Object, 2> argumentsByValue;
		if (GetArgumentsSpan(arguments, argumentsByValue, t_functionInfo.formalArguments, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return Invoke_Internal(t_functionInfo, t_returnValue, t_pThis, ToSpan(arguments));
		}
	}

	case 3:
	{
		// Function call with 3 arguments.
		std::array<void*, 3> arguments;
		std::array<Object, 3> argumentsByValue;
		if (GetArgumentsSpan(arguments, argumentsByValue, t_functionInfo.formalArguments, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return Invoke_Internal(t_functionInfo, t_returnValue, t_pThis, ToSpan(arguments));
		}
	}

	case 4:
	{
		// Function call with 4 arguments.
		std::array<void*, 4> arguments;
		std::array<Object, 4> argumentsByValue;
		if (GetArgumentsSpan(arguments, argumentsByValue, t_functionInfo.formalArguments, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return Invoke_Internal(t_functionInfo, t_returnValue, t_pThis, ToSpan(arguments));
		}
	}

	default:
		// Function call with 5 or more arguments, or no arguments at all.
#endif
		// We use dynamically allocated vectors to store arguments and copies for pass-by-value.
		std::vector<void*> arguments;
		std::vector<Object> argumentsByValue;
		if (GetArgumentsSpan(arguments, argumentsByValue, t_functionInfo.formalArguments, t_arguments))
		{
			// The actual arguments are compatible with the formal arguments.
			return Invoke_Internal(t_functionInfo, t_returnValue, t_pThis, ToSpan(arguments));
		}
#if KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
		break;
	}
#endif

	return false;
}
}
