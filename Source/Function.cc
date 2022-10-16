//!
//! @file   Function.cc
//! @author KanjiMachine
//! @brief  Lightweight reference to a function info object and with a safer API.
//!

#include "Function.h"

#include "Object.h"
#include "Type.h"

#include "Info/FormalArgumentInfo.h"
#include "Info/FunctionInfo.h"

// KM.Common
#include <KM/SpanUtils.h>

// C++
#include <algorithm>
#include <array>
#include <vector>

namespace km::rtti
{
Function::Function(info::FunctionInfo* t_pInfo) noexcept :
	m_pInfo(t_pInfo)
{
}

Function::Function(Function&& t_other) noexcept :
	m_pInfo(std::exchange(t_other.m_pInfo, nullptr))
{
}

Function& Function::operator=(Function&& t_other) noexcept
{
	if (this != &t_other)
	{
		m_pInfo = std::exchange(t_other.m_pInfo, nullptr);
	}

	return *this;
}

bool Function::IsInvokable() const
{
	return IsValid() &&
		(m_pInfo->fnInvoke != nullptr) &&
		m_pInfo->returnType.IsValid() &&
		// All the formal arguments must be valid.
		std::all_of(
			m_pInfo->formalArguments.cbegin(),
			m_pInfo->formalArguments.cend(),
			[](std::unique_ptr<info::FormalArgumentInfo> const& t_pValue)
			{
				return (t_pValue && t_pValue->GetType().IsValid());
			});
}

bool Function::IsGlobal() const
{
	return IsValid() && !m_pInfo->objectType.IsValid();
}

bool Function::IsMember() const
{
	return IsValid() && m_pInfo->objectType.IsValid();
}

bool Function::IsStaticMember() const
{
	return IsMember() && m_pInfo->traits.HasAny(info::FunctionInfo::ETrait::Static);
}

bool Function::IsNonStaticMember() const
{
	return IsMember() && !m_pInfo->traits.HasAny(info::FunctionInfo::ETrait::Static);
}

bool Function::IsConst() const
{
	return IsNonStaticMember() && m_pInfo->traits.HasAny(info::FunctionInfo::ETrait::Const);
}

std::string_view Function::GetName() const
{
	if (m_pInfo)
	{
		return m_pInfo->name;
	}

	return {};
}

Type Function::GetObjectType() const
{
	if (m_pInfo)
	{
		return m_pInfo->objectType;
	}

	return {};
}

CvrType Function::GetObjectCvrType() const
{
	if (m_pInfo)
	{
		if (!(m_pInfo->traits & info::FunctionInfo::ETrait::Static))
		{
			return CvrType(m_pInfo->objectType, m_pInfo->traits & info::FunctionInfo::ETrait::Const);
		}
		else
		{
			return CvrType(m_pInfo->objectType);
		}
	}

	return {};
}

CvrType Function::GetReturnType() const
{
	if (m_pInfo)
	{
		return m_pInfo->returnType;
	}

	return {};
}

std::size_t Function::GetFormalArgumentsCount() const
{
	if (m_pInfo)
	{
		return m_pInfo->formalArguments.size();
	}

	return 0;
}

CvrType Function::GetFormalArgumentType(std::size_t t_index) const
{
	if (m_pInfo && (t_index < m_pInfo->formalArguments.size()))
	{
		info::FormalArgumentInfo const* const pArgumentInfo = m_pInfo->formalArguments[t_index].get();
		if (pArgumentInfo)
		{
			return pArgumentInfo->GetType();
		}
	}

	return {};
}

std::string_view Function::GetFormalArgumentName(std::size_t t_index) const
{
	if (m_pInfo && (t_index < m_pInfo->formalArguments.size()))
	{
		info::FormalArgumentInfo const* const pArgumentInfo = m_pInfo->formalArguments[t_index].get();
		if (pArgumentInfo)
		{
			return pArgumentInfo->GetName();
		}
	}

	return {};
}

Object Function::GetFormalArgumentDefaultValue(std::size_t t_index) const
{
	if (m_pInfo && (t_index < m_pInfo->formalArguments.size()))
	{
		info::FormalArgumentInfo const* const pArgumentInfo = m_pInfo->formalArguments[t_index].get();
		if (pArgumentInfo)
		{
			return pArgumentInfo->GetDefaultValue().Reference();
		}
	}

	return {};
}

namespace detail_Function
{
template<typename TContainer>
class ContainerOps
{
	// If static_assert depends on the template parameter then it's not evaluated until template instantiation (where the general version should never be used).
	static_assert(std::is_same_v<TContainer, TContainer>, "ArgumentsContainer must be specialized in order to be used.");
};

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

std::optional<Object> Call(info::FunctionInfo const& t_info, void* t_pThis, Span<void* const> t_arguments)
{
	// How we call the function proxy depends on whether the function returns by value or reference.
	if (t_info.returnType.GetUnqualifiedType().IsVoid())
	{
		// Function has no return value; invoke the function and return an empty object (it's NOT the same as an empty optional).
		t_info.fnInvoke(t_info, nullptr, t_pThis, t_arguments);
		return std::make_optional<Object>();
	}
	else if (t_info.returnType.IsLValueReference())
	{
		// Function returns by reference.
		void const* const pResultReference = t_info.fnInvoke(t_info, nullptr, t_pThis, t_arguments);
		if (pResultReference)
		{
			// Function call succeeded.
			// Construct a reference Object out of the returned value.
			auto result = std::make_optional<Object>();
			if (t_info.returnType.IsConst())
			{
				result->Create(kConstReferenceConstruct, t_info.returnType.GetUnqualifiedType(), pResultReference);
			}
			else
			{
				result->Create(kReferenceConstruct, t_info.returnType.GetUnqualifiedType(), const_cast<void*>(pResultReference));
			}

			return result;
		}
	}
	else
	{
		// Function returns by value.
		// Allocate uninitialized storage for the return value.
		Type const returnType = t_info.returnType.GetUnqualifiedType();
		auto result = std::make_optional<Object>();
		if (result->Create(kUninitializedConstruct, returnType) && t_info.fnInvoke(t_info, result->Cast(returnType), t_pThis, t_arguments))
		{
			// Function call succeeded.
			result->SetInitialized();
			return result;
		}
	}

	return std::nullopt;
}

std::optional<Object> Invoke(info::FunctionInfo const& t_functionInfo, void* t_pThis, Span<Object const> t_arguments)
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
			return Call(t_functionInfo, t_pThis, ToSpan(arguments));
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
			return Call(t_functionInfo, t_pThis, ToSpan(arguments));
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
			return Call(t_functionInfo, t_pThis, ToSpan(arguments));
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
			return Call(t_functionInfo, t_pThis, ToSpan(arguments));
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
			return Call(t_functionInfo, t_pThis, ToSpan(arguments));
		}
#if KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
		break;
	}
#endif

	return std::nullopt;
}
}

std::optional<Object> Function::Invoke(Span<Object const> t_arguments) const
{
	if ((IsGlobal() || IsStaticMember()) && IsInvokable())
	{
		return detail_Function::Invoke(*m_pInfo, nullptr, t_arguments);
	}

	return std::nullopt;
}

std::optional<Object> Function::Invoke(Object const& t_thisObject, Span<Object const> t_arguments) const
{
	if (!IsNonStaticMember())
	{
		// t_thisObject doesn't matter.
		return Invoke(t_arguments);
	}

	if (IsInvokable())
	{
		// Extract 'this' from t_thisObject.
		void* pThis = nullptr;
		if (m_pInfo->traits.HasAny(info::FunctionInfo::ETrait::Const))
		{
			pThis = const_cast<void*>(t_thisObject.ConstCast(m_pInfo->objectType));
		}
		else
		{
			// Non-const member functions can be invoked only on non-const objects.
			pThis = t_thisObject.Cast(m_pInfo->objectType);
		}

		if (pThis)
		{
			// The 'this' object is compatible.
			return detail_Function::Invoke(*m_pInfo, pThis, t_arguments);
		}
	}

	return std::nullopt;
}

Object Function::GetData(km::Uuid t_dataUuid) const
{
	if (m_pInfo)
	{
		return m_pInfo->GetData(t_dataUuid);
	}

	return {};
}

Object Function::GetFormalArgumentData(std::size_t t_index, km::Uuid t_dataUuid) const
{
	if (m_pInfo && (t_index < m_pInfo->formalArguments.size()))
	{
		info::FormalArgumentInfo const* const pArgumentInfo = m_pInfo->formalArguments[t_index].get();
		if (pArgumentInfo)
		{
			return pArgumentInfo->GetData(t_dataUuid);
		}
	}

	return {};
}
}
