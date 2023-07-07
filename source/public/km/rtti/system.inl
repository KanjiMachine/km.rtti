//!
//! @file   km/rtti/system.inl
//! @author KanjiMachine
//! @brief  RTTI system and global registry API.
//!

#pragma once

#include "system.h"

#include "type.h"

#include "info/basic_info.h"
#include "info/formal_argument_info.h"
#include "info/function_info.h"
#include "info/type_info.h"
#include "info/variable_info.h"

// KM.Common
#include <KM/ConstexprUtils.h>
#include <KM/MacroUtils.h>
#include <KM/SpanUtils.h>
#include <KM/Traits.h>

// C++
#include <array>
#include <memory>
#include <new>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <vector>

namespace km::rtti::extenders
{
template<typename T>
class NativeTypeInfoExtender;
template<auto PVariable>
class NativeVariableInfoExtender;
template<auto PFunction>
class NativeFunctionInfoExtender;
}

namespace km::rtti
{
namespace detail_rtti
{
//! @brief Native type node extender list node.
//! It contains an extender function that will be executed by TypeNode<T>::CreateTypeInfo()
//! at the end of the initialization process.
class KM_RTTI_API ExtenderNode
{
public:
	using Callback = void(*)();

public:
	ExtenderNode(Callback t_fnCallback);
	ExtenderNode(ExtenderNode const&) = delete;
	ExtenderNode(ExtenderNode&&) = delete;
	~ExtenderNode();

	ExtenderNode& operator=(ExtenderNode const&) = delete;
	ExtenderNode& operator=(ExtenderNode&&) = delete;

	void Execute() const;

	ExtenderNode const* GetNext() const { return m_pNext; }

protected:
	void AddToNodeList(ExtenderNode*& t_pNodeList);
	void RemoveFromNodeList(ExtenderNode*& t_pNodeList);

private:
	Callback      m_fnCallback;
	ExtenderNode* m_pNext;
	ExtenderNode* m_pPrevious;
};

//! @brief Extender node for a C++ type.
template<typename T>
class TypeExtenderNode : public ExtenderNode
{
public:
	TypeExtenderNode(Callback t_fnCallback);
	TypeExtenderNode(TypeExtenderNode const&) = delete;
	TypeExtenderNode(TypeExtenderNode&&) = delete;
	~TypeExtenderNode();

	TypeExtenderNode& operator=(TypeExtenderNode const&) = delete;
	TypeExtenderNode& operator=(TypeExtenderNode&&) = delete;
};

//! @brief Extender node for a C++ non-member variable.
template<auto PVariable>
class VariableExtenderNode : public ExtenderNode
{
	static_assert(traits::kIsVariablePointerType<std::remove_reference_t<decltype(PVariable)>>, "PVariable must be a pointer to non-member variable.");

public:
	VariableExtenderNode(Callback t_fnCallback);
	VariableExtenderNode(VariableExtenderNode const&) = delete;
	VariableExtenderNode(VariableExtenderNode&&) = delete;
	~VariableExtenderNode();

	VariableExtenderNode& operator=(VariableExtenderNode const&) = delete;
	VariableExtenderNode& operator=(VariableExtenderNode&&) = delete;
};

//! @brief Extender node for a C++ non-member function.
template<auto PFunction>
class FunctionExtenderNode : public ExtenderNode
{
	static_assert(traits::kIsFunctionPointerType<std::remove_reference_t<decltype(PFunction)>>, "PFunction must be a pointer to non-member function.");

public:
	FunctionExtenderNode(Callback t_fnCallback);
	FunctionExtenderNode(FunctionExtenderNode const&) = delete;
	FunctionExtenderNode(FunctionExtenderNode&&) = delete;
	~FunctionExtenderNode();

	FunctionExtenderNode& operator=(FunctionExtenderNode const&) = delete;
	FunctionExtenderNode& operator=(FunctionExtenderNode&&) = delete;
};

//! @brief Namespace class that provides implementation details for the templated query functions.
struct SystemPrivate
{
	friend class rtti::System;

	// NativeTypeInfoExtender needs access to GetTypeInfo().
	template<typename T>
	friend class extenders::NativeTypeInfoExtender;

	// NativeVariableInfoExtender needs access to GetVariableInfo().
	template<auto PVariable>
	friend class extenders::NativeVariableInfoExtender;

	// NativeFunctionInfoExtender needs access to GetFunctionInfo().
	template<auto PFunction>
	friend class extenders::NativeFunctionInfoExtender;

	// TypeExtenderNode needs access to TypeNode.
	template<typename T>
	friend class TypeExtenderNode;

	// VariableExtenderNode needs access to VariableNode.
	template<auto PVariable>
	friend class VariableExtenderNode;

	// FunctionExtenderNode needs access to FunctionNode.
	template<auto PFunction>
	friend class FunctionExtenderNode;

public:
	template<typename T>
	static Type GetType();

	template<auto PVariable, typename = std::enable_if_t<traits::kIsVariablePointerType<std::remove_reference_t<decltype(PVariable)>>>>
	static Variable GetVariable();

	template<auto PFunction, typename = std::enable_if_t<traits::kIsFunctionPointerType<std::remove_reference_t<decltype(PFunction)>>>>
	static Function GetFunction();

private:
	template<typename T>
	static info::TypeInfo* GetTypeInfo();

	template<auto PVariable>
	static info::VariableInfo* GetVariableInfo();

	template<auto PFunction>
	static info::FunctionInfo* GetFunctionInfo();

	//! @brief Node object that is part of a (static) list built during static initialization.
	//! It provides a way for the System to know all the info being registered statically,
	//! so that their info object can be created and initialized upon system startup.
	class KM_RTTI_API StaticNode
	{
		friend class rtti::System;

	public:
		StaticNode();
		StaticNode(StaticNode const&) = delete;
		StaticNode(StaticNode&&) = delete;
		virtual ~StaticNode();

		StaticNode& operator=(StaticNode const&) = delete;
		StaticNode& operator=(StaticNode&&) = delete;

		info::BaseInfo* GetOrCreateInfo();

	protected:
		virtual void CreateInfo(std::unique_ptr<info::BaseInfo>& t_pInfo) = 0;

	private:
		void DeleteInfo();

	private:
		static StaticNode* s_pStaticNodeList;

	private:
		std::unique_ptr<info::BaseInfo> m_pInfo;
		StaticNode*                     m_pNext;
		StaticNode*                     m_pPrevious;
	};

	template<typename ...TTypes>
	static auto TypeListToCvrTypeArray(traits::TypeList<TTypes...>);

	//! @brief Implementation of a static node for a specific native C++ type.
	template<typename T>
	class TypeNode final : StaticNode
	{
		friend class TypeExtenderNode<T>;

	public:
		static info::TypeInfo* GetTypeInfo();

	protected:
		// StaticNode
		virtual void CreateInfo(std::unique_ptr<info::BaseInfo>&) override;
		// ~StaticNode

	private:
		TypeNode() : StaticNode() {}

		static std::string_view GetName();

	private:
		//! @brief Unused static variable whose only purpose is to enforce initialization of the TypeNode object during
		//! static initialization, which otherwise wouldn't happen until the very first call of TypeNode<T>::GetTypeInfo().
		//! This ensures that all the statically registered types are available immediately upon system startup without the
		//! need to wait for the first queryType<T>() call.
		KM_USED inline static char s_init = (GetTypeInfo(), 0);
		//! @brief List of extenders for this native node.
		inline static ExtenderNode* s_pExtendersList = nullptr;
	};

	//! Custom type info object for native enumerations.
	//! We don't use SFINAE here since it's private API.
	template<typename TEnum>
	class NativeEnumerationTypeInfo : public info::TypeInfo
	{
		static_assert(std::is_enum_v<TEnum>, "NativeEnumerationTypeInfo requires TEnum to be an enum type.");

	public:
		using EnumeratorInfo = std::tuple<TEnum, std::string_view>;

	public:
		NativeEnumerationTypeInfo();

		bool AddEnumerators(Span<EnumeratorInfo const> t_enumerators);

	private:
		static bool EnumeratorsProperties(info::TypeInfo const&, void* t_pOut, operations::EEnumProperty t_property, std::size_t t_index);

	private:
		std::vector<EnumeratorInfo> m_enumeratorsInfo;
	};

	//! @brief Implementation of a static node for a specific native C++ global variable.
	//! Not using SFINAE for private APIs makes the string returned by GetName() a bit shorter.
	template<auto PVariable>
	class VariableNode : StaticNode
	{
		//! If PVariable is a pointer to non-const variable then decltype(PVariable) yields a pointer type (which is expected),
		//! but if PVariable is a pointer to const variable then decltype(PVariable) yields a reference to pointer type when compiling with MSVC;
		//! I think this is a bug in the MSVC compiler; however using std::remove_reference_t<> works as an easy workaround.
		using PointerType = std::remove_reference_t<decltype(PVariable)>;
		static_assert(traits::kIsVariablePointerType<PointerType>, "PVariable must be a pointer to non-member variable.");

		friend class VariableExtenderNode<PVariable>;

	public:
		static info::VariableInfo* GetVariableInfo();

	protected:
		// StaticNode
		virtual void CreateInfo(std::unique_ptr<info::BaseInfo>&) override;
		// ~StaticNode

	private:
		VariableNode() : StaticNode() {}

		static std::string_view GetName();

	private:
		//! @see NativeNode::s_init.
		KM_USED inline static char s_init = (GetVariableInfo(), 0);
		//! @brief List of extenders for this native node.
		inline static ExtenderNode* s_pExtendersList = nullptr;
	};

	template<auto PVariable>
	static void const volatile* VariableAccessProxy(info::VariableInfo const&, void const volatile* t_pObject);

	//! @brief Implementation of a static node for a specific native C++ global function.
	//! Not using SFINAE for private APIs makes the string returned by GetName() a bit shorter.
	template<auto PFunction>
	class FunctionNode : StaticNode
	{
		//! See VariableNode for the reason why we use std::remove_reference_t<> here.
		using PointerType = std::remove_reference_t<decltype(PFunction)>;
		static_assert(traits::kIsFunctionPointerType<PointerType>, "PFunction must be a pointer to non-member function.");

		friend class FunctionExtenderNode<PFunction>;

	public:
		static info::FunctionInfo* GetFunctionInfo();

	protected:
		// StaticNode
		virtual void CreateInfo(std::unique_ptr<info::BaseInfo>&) override;
		// ~StaticNode

	private:
		FunctionNode() : StaticNode() {}

		static std::string_view GetName();

	private:
		//! @see NativeNode::s_init.
		KM_USED inline static char s_init = (GetFunctionInfo(), 0);
		//! @brief List of extenders for this native node.
		inline static ExtenderNode* s_pExtendersList = nullptr;
	};

	template<typename ...TTypes>
	static void InitFormalArgumentsInfo(info::FunctionInfo&, traits::TypeList<TTypes...>);

	template<auto PFunction, typename ...TArgs, std::size_t ...KIndexes>
	static operations::FunctionInvoke MakeFunctionInvokeProxy(traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>);
};

template<typename T>
TypeExtenderNode<T>::TypeExtenderNode(Callback t_fnCallback) :
	ExtenderNode(t_fnCallback)
{
	// Add this to the static list.
	AddToNodeList(SystemPrivate::TypeNode<T>::s_pExtendersList);

	// Execute the extender immediately if the TypeInfo has been already initialized.
	if (SystemPrivate::TypeNode<T>::GetTypeInfo())
	{
		Execute();
	}
}

template<typename T>
TypeExtenderNode<T>::~TypeExtenderNode()
{
	RemoveFromNodeList(SystemPrivate::TypeNode<T>::s_pExtendersList);
}

template<auto PVariable>
VariableExtenderNode<PVariable>::VariableExtenderNode(Callback t_fnCallback) :
	ExtenderNode(t_fnCallback)
{
	// Add this to the static list.
	AddToNodeList(SystemPrivate::VariableNode<PVariable>::s_pExtendersList);

	// Execute the extender immediately if the VariableInfo has been already initialized.
	if (SystemPrivate::VariableNode<PVariable>::GetVariableInfo())
	{
		Execute();
	}
}

template<auto PVariable>
VariableExtenderNode<PVariable>::~VariableExtenderNode()
{
	RemoveFromNodeList(SystemPrivate::VariableNode<PVariable>::s_pExtendersList);
}

template<auto PFunction>
FunctionExtenderNode<PFunction>::FunctionExtenderNode(Callback t_fnCallback) :
	ExtenderNode(t_fnCallback)
{
	// Add this to the static list.
	AddToNodeList(SystemPrivate::FunctionNode<PFunction>::s_pExtendersList);

	// Execute the extender immediately if the FunctionInfo has been already initialized.
	if (SystemPrivate::FunctionNode<PFunction>::GetFunctionInfo())
	{
		Execute();
	}
}

template<auto PFunction>
FunctionExtenderNode<PFunction>::~FunctionExtenderNode()
{
	RemoveFromNodeList(SystemPrivate::FunctionNode<PFunction>::s_pExtendersList);
}

template<typename T>
Type SystemPrivate::GetType()
{
	return { GetTypeInfo<T>() };
}

template<auto PVariable, typename>
Variable SystemPrivate::GetVariable()
{
	return { GetVariableInfo<PVariable>() };
}

template<auto PFunction, typename>
Function SystemPrivate::GetFunction()
{
	return { GetFunctionInfo<PFunction>() };
}

template<typename T>
info::TypeInfo* SystemPrivate::GetTypeInfo()
{
	// Function types decay to function pointers, which would cause an infinite recursion when determing the pointee's type.
	using DecayType = std::conditional_t<std::is_function_v<T>, T, std::decay_t<T>>;
	return TypeNode<DecayType>::GetTypeInfo();
}

template<auto PVariable>
info::VariableInfo* SystemPrivate::GetVariableInfo()
{
	return VariableNode<PVariable>::GetVariableInfo();
}

template<auto PFunction>
info::FunctionInfo* SystemPrivate::GetFunctionInfo()
{
	return FunctionNode<PFunction>::GetFunctionInfo();
}

template<typename ...TTypes>
auto SystemPrivate::TypeListToCvrTypeArray(traits::TypeList<TTypes...>)
{
	return std::array<CvrType, sizeof...(TTypes)>{ queryCvrType<TTypes>()... };
}

template<typename T>
info::TypeInfo* SystemPrivate::TypeNode<T>::GetTypeInfo()
{
	// Using a static variables inside a function allows to "control" the initialization order of these objects,
	// thus handling initialization dependencies between TypeInfo objects.
	static TypeNode<T> s_node;
	return static_cast<info::TypeInfo*>(s_node.GetOrCreateInfo());
}

template<typename T>
std::string_view SystemPrivate::TypeNode<T>::GetName()
{
#ifdef __FUNCTION__
	// This is the format of __FUNCTION__ (MSVC/VS 2019 implementation detail).
	// km::rtti::detail_rtti::SystemPrivate::TypeNode<{{type}}>::GetName
	constexpr std::size_t kFunctionNameLength = strlen(__FUNCTION__);
	constexpr std::size_t kPrefixLength = strlen("km::rtti::detail_rtti::SystemPrivate::TypeNode<");
	constexpr std::size_t kSuffixLength = strlen(">::GetName");
	constexpr std::size_t kLength = kFunctionNameLength - kPrefixLength - kSuffixLength;
	return { __FUNCTION__ + kPrefixLength, kLength };
#else
	// This is the format of __PRETTY_FUNCTION__ (as of Cygwin GCC 11.3)
	// static std::string_view km::rtti::detail_rtti::SystemPrivate::TypeNode<T>::GetName() [with T = {{type}}; std::string_view = std::basic_string_view<char>]
	constexpr std::size_t kFunctionNameLength = strlen(__PRETTY_FUNCTION__);
	constexpr std::size_t kPrefixLength = strlen("static std::string_view km::rtti::detail_rtti::SystemPrivate::TypeNode<T>::GetName() [with T = ");
	constexpr std::size_t kSuffixLength = strlen("; std::string_view = std::basic_string_view<char>]");
	constexpr std::size_t kLength = kFunctionNameLength - kPrefixLength - kSuffixLength;
	return { __PRETTY_FUNCTION__ + kPrefixLength, kLength };
#endif
}

template<typename T>
void SystemPrivate::TypeNode<T>::CreateInfo(std::unique_ptr<info::BaseInfo>& t_pInfo)
{
	if constexpr (std::is_void_v<T>)
	{
		t_pInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::Void);
	}
	else if constexpr (std::is_arithmetic_v<T>)
	{
		t_pInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::Arithmetic);
	}
	else if constexpr (std::is_pointer_v<T>)
	{
		t_pInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::Pointer);
	}
	else if constexpr (std::is_enum_v<T>)
	{
		// Native enums use their own TypeInfo implementation that stores the enumerators info.
		t_pInfo = std::make_unique<NativeEnumerationTypeInfo<T>>();
	}
	else if constexpr (std::is_class_v<T>)
	{
		t_pInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::Class);
	}
	else if constexpr (std::is_union_v<T>)
	{
		t_pInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::Union);
	}
	else if constexpr (std::is_function_v<T>)
	{
		t_pInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::Function);
	}
	else if constexpr (std::is_member_object_pointer_v<T>)
	{
		t_pInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::MemberObjectPointer);
	}
	else if constexpr (std::is_member_function_pointer_v<T>)
	{
		t_pInfo = std::make_unique<info::TypeInfo>(info::ETypeCategory::MemberFunctionPointer);
	}
	else
	{
		static_assert(std::is_same_v<T, T>, "The type belongs to an unknown category. Cannot provide info for this type.");
	}
	auto const pInfo = static_cast<info::TypeInfo*>(t_pInfo.get());

	pInfo->SetName(GetName());

	if constexpr (!std::is_void_v<T>)
	{
		// Native abstract types can have virtual destructors, but they're useless for RTTI so we don't reflect them.
		// In addition, omitting the destructor makes them non-creatable in the RTTI API.
		pInfo->SetTraits(
			(info::ETypeTrait::DefaultConstructible * std::is_default_constructible_v<T>) |
			(info::ETypeTrait::CopyConstructible    * std::is_copy_constructible_v<T>) |
			(info::ETypeTrait::MoveConstructible    * std::is_move_constructible_v<T>) |
			(info::ETypeTrait::Destructible         * std::is_destructible_v<T> * !std::is_abstract_v<T>) |
			(info::ETypeTrait::CopyAssignable       * std::is_copy_assignable_v<T>) |
			(info::ETypeTrait::MoveAssignable       * std::is_move_assignable_v<T>));

		if constexpr (!std::is_function_v<T>)
		{
			pInfo->SetSize(sizeof(T));
			pInfo->SetAlignment(alignof(T));
		}

		if constexpr (traits::kHasClassSpecificOperatorNew<T, std::align_val_t>)
		{
			pInfo->SetCustomAllocator(
				[](info::TypeInfo const&, std::size_t t_size, std::size_t t_alignment) -> void*
				{
					return T::operator new(t_size, std::align_val_t{ t_alignment });
				});
		}
		else if constexpr (traits::kHasClassSpecificOperatorNew<T>)
		{
			// The class-specific allocator function has higher precedence than the alignment-aware global allocator function,
			// even if there's no version accepting std::align_val_t. The reason is that the class-specific allocator is
			// considered more "knowledgeable" about the type than the alignment-aware global allocator. This matches the
			// resolution rules for operator new, and it basically means we're still providing the custom allocator function.
			pInfo->SetCustomAllocator(
				[](info::TypeInfo const&, std::size_t t_size, std::size_t /*t_alignment*/) -> void*
				{
					return T::operator new(t_size);
				});
		}

		if constexpr (traits::kHasClassSpecificOperatorDelete<T, std::align_val_t>)
		{
			pInfo->SetCustomDeallocator(
				[](info::TypeInfo const&, void* t_pBlock, std::size_t t_alignment) -> void*
				{
					return T::operator delete(t_pBlock, std::align_val_t{ t_alignment });
				});
		}
		else if constexpr (traits::kHasClassSpecificOperatorDelete<T>)
		{
			// See the comment about the alignment-unaware class-specific allocator.
			pInfo->SetCustomDeallocator(
				[](info::TypeInfo const&, void* t_pBlock, std::size_t /*t_alignment*/)
				{
					return T::operator delete(t_pBlock);
				});
		}
		else if constexpr (traits::kHasClassSpecificOperatorDelete<T, std::size_t, std::align_val_t>)
		{
			// The size-aware deallocator function has less precedence over the size-unaware one if both are defined, matching the resolution rules for operator delete.
			pInfo->SetCustomDeallocator(
				[](info::TypeInfo const&, void* t_pBlock, std::size_t t_alignment) -> void*
				{
					return T::operator delete(t_pBlock, sizeof(T), std::align_val_t{ t_alignment });
				});
		}
		else if constexpr (traits::kHasClassSpecificOperatorDelete<T, std::size_t>)
		{
			pInfo->SetCustomDeallocator(
				[](info::TypeInfo const&, void* t_pBlock, std::size_t /*t_alignment*/)
				{
					return T::operator delete(t_pBlock, sizeof(T));
				});
		}

		if constexpr (std::is_default_constructible_v<T> && !std::is_trivially_default_constructible_v<T>)
		{
			// Perform non-allocating construction.
			pInfo->SetCustomDefaultConstructor(
				[](info::TypeInfo const&, void* t_pAddress, bool t_valueInitialize)
				{
					t_valueInitialize ? ::new (t_pAddress) T{} : ::new (t_pAddress) T;
				});
		}

		if constexpr (std::is_copy_constructible_v<T> && !std::is_trivially_copy_constructible_v<T>)
		{
			// Perform non-allocating construction.
			pInfo->SetCustomCopyConstructor(
				[](info::TypeInfo const&, void* t_pAddress, void const* t_pOther)
				{
					::new (t_pAddress) T(*static_cast<T const*>(t_pOther));
				});
		}

		if constexpr (std::is_move_constructible_v<T> && !std::is_trivially_move_constructible_v<T>)
		{
			// Perform non-allocating construction.
			pInfo->SetCustomMoveConstructor(
				[](info::TypeInfo const&, void* t_pAddress, void* t_pOther)
				{
					::new (t_pAddress) T(std::move(*static_cast<T*>(t_pOther)));
				});
		}

		if constexpr (std::is_destructible_v<T> && !std::is_trivially_destructible_v<T> && !std::is_abstract_v<T>)
		{
			// Perform non-allocating destruction.
			// The destructor is omitted for abstract types.
			pInfo->SetCustomDestructor(
				[](info::TypeInfo const&, void* t_pObject)
				{
					static_cast<T*>(t_pObject)->~T();
				});
		}

		if constexpr (std::is_copy_assignable_v<T> && !std::is_trivially_copy_assignable_v<T>)
		{
			pInfo->SetCustomCopyAssignmentOperator(
				[](info::TypeInfo const&, void* t_pObject, void const* t_pOther)
				{
					*static_cast<T*>(t_pObject) = *static_cast<T const*>(t_pOther);
				});
		}

		if constexpr (std::is_move_assignable_v<T> && !std::is_trivially_move_assignable_v<T>)
		{
			pInfo->SetCustomMoveAssignmentOperator(
				[](info::TypeInfo const&, void* t_pObject, void* t_pOther)
				{
					*static_cast<T*>(t_pObject) = std::move(*static_cast<T*>(t_pOther));
				});
		}

		// Category-specific properties.
		if constexpr (std::is_pointer_v<T>)
		{
			pInfo->SetPointeeType(queryCvrType<std::remove_pointer_t<T>>());
			// Only pointers to variable (except void*) are dereferenceable.
			if constexpr (std::conjunction_v<traits::IsVariablePointerType<T>, std::negation<std::is_void<std::remove_pointer_t<T>>>>)
			{
				pInfo->SetDereferenceOperator(
					[](info::TypeInfo const&, void const* t_pPointer, void const volatile* t_pVolatilePointer) -> void const volatile*
					{
						return t_pPointer ? *static_cast<T const*>(t_pPointer) : *static_cast<T const volatile*>(t_pVolatilePointer);
					});
			}
		}
		else if constexpr (std::is_enum_v<T>)
		{
			pInfo->SetUnderlyingType(queryType<std::underlying_type_t<T>>());
		}
		else if constexpr (std::is_function_v<T>)
		{
			using FunctionTraits = traits::FunctionTraits<std::decay_t<T>>;
			pInfo->SetReturnType(queryCvrType<typename FunctionTraits::ReturnType>());
			pInfo->SetArgumentTypes(toSpan(TypeListToCvrTypeArray(typename FunctionTraits::ArgumentTypes{})));
		}
	}

	// Go through the extenders list and execute each extender function.
	for (ExtenderNode const* pNode = s_pExtendersList; pNode != nullptr; pNode = pNode->GetNext())
	{
		pNode->Execute();
	}
}

template<typename TEnum>
SystemPrivate::NativeEnumerationTypeInfo<TEnum>::NativeEnumerationTypeInfo() :
	TypeInfo(info::ETypeCategory::Enumeration),
	m_enumeratorsInfo()
{
	SetEnumeratorsPropertiesFunction(&EnumeratorsProperties);
}

template<typename TEnum>
bool SystemPrivate::NativeEnumerationTypeInfo<TEnum>::AddEnumerators(Span<EnumeratorInfo const> t_enumerators)
{
	m_enumeratorsInfo.reserve(m_enumeratorsInfo.size() + t_enumerators.size());
	for (EnumeratorInfo const& enumerator : t_enumerators)
	{
		m_enumeratorsInfo.push_back(enumerator);
	}
	return true;
}

template<typename TEnum>
bool SystemPrivate::NativeEnumerationTypeInfo<TEnum>::EnumeratorsProperties(info::TypeInfo const& t_info, void* t_pOut, operations::EEnumProperty t_property, std::size_t t_index)
{
	auto const& enumInfo = static_cast<detail_rtti::SystemPrivate::NativeEnumerationTypeInfo<TEnum> const&>(t_info);
	switch (t_property)
	{
	case operations::EEnumProperty::Count:
		*static_cast<std::size_t*>(t_pOut) = enumInfo.m_enumeratorsInfo.size();
		return true;

	case operations::EEnumProperty::Value:
		if (t_index >= enumInfo.m_enumeratorsInfo.size())
		{
			return false;
		}
		*static_cast<TEnum*>(t_pOut) = std::get<0>(enumInfo.m_enumeratorsInfo[t_index]);
		return true;

	case operations::EEnumProperty::Name:
		if (t_index >= enumInfo.m_enumeratorsInfo.size())
		{
			return false;
		}
		*static_cast<std::string_view*>(t_pOut) = std::get<1>(enumInfo.m_enumeratorsInfo[t_index]);
		return true;

	default:
		return false;
	}
}

template<auto PVariable>
info::VariableInfo* SystemPrivate::VariableNode<PVariable>::GetVariableInfo()
{
	static VariableNode<PVariable> s_node;
	return static_cast<info::VariableInfo*>(s_node.GetOrCreateInfo());
}

template<auto PVariable>
std::string_view SystemPrivate::VariableNode<PVariable>::GetName()
{
#ifdef __FUNCTION__
	// This is the format of __FUNCTION__ (MSVC/VS 2019 implementation detail).
	// km::rtti::detail_rtti::SystemPrivate::VariableNode<&{{variable}}>::GetName
	constexpr std::size_t kFunctionNameLength = strlen(__FUNCTION__);
	constexpr std::size_t kPrefixLength = strlen("km::rtti::detail_rtti::SystemPrivate::VariableNode<&");
	constexpr std::size_t kSuffixLength = strlen(">::GetName");
	constexpr std::size_t kLength = kFunctionNameLength - kPrefixLength - kSuffixLength;
	return { __FUNCTION__ + kPrefixLength, kLength };
#else
	// This is the format of __PRETTY_FUNCTION__  (Cygwin GCC 11.3 implementation detail).
	// static std::string_view km::rtti::detail_rtti::SystemPrivate::VariableNode<PVariable>::GetName() [with auto PVariable = (& {{variable}}); std::string_view = std::basic_string_view<char>]
	constexpr std::size_t kFunctionNameLength = strlen(__PRETTY_FUNCTION__);
	constexpr std::size_t kPrefixLength = strlen("static std::string_view km::rtti::detail_rtti::SystemPrivate::VariableNode<PVariable>::GetName() [with auto PVariable = (& ");
	constexpr std::size_t kSuffixLength = strlen("); std::string_view = std::basic_string_view<char>]");
	constexpr std::size_t kLength = kFunctionNameLength - kPrefixLength - kSuffixLength;
	return { __PRETTY_FUNCTION__ + kPrefixLength, kLength };
#endif
}

template<auto PVariable>
void SystemPrivate::VariableNode<PVariable>::CreateInfo(std::unique_ptr<info::BaseInfo>& t_pInfo)
{
	t_pInfo = std::make_unique<info::VariableInfo>();
	auto const pInfo = static_cast<info::VariableInfo*>(t_pInfo.get());

	pInfo->SetName(GetName());
	pInfo->SetType(queryCvrType<std::remove_pointer_t<PointerType>>());
	// There's a bug in the MSVC compiler that prevents us from using a lambda here.
	// When using a lamdba the template paramter PVariable "loses" the pointer type, although decltype(PVariable) still gives a (potentially reference to) pointer type.
	pInfo->SetAccessProxy(&VariableAccessProxy<PVariable>);

	// Go through the extenders list and execute each extender function.
	for (ExtenderNode const* pNode = s_pExtendersList; pNode != nullptr; pNode = pNode->GetNext())
	{
		pNode->Execute();
	}
}

template<auto PVariable>
void const volatile* SystemPrivate::VariableAccessProxy(info::VariableInfo const&, void const volatile* /*t_pObject*/)
{
	return PVariable;
}

template<auto PFunction>
info::FunctionInfo* SystemPrivate::FunctionNode<PFunction>::GetFunctionInfo()
{
	static FunctionNode<PFunction> s_node;
	return static_cast<info::FunctionInfo*>(s_node.GetOrCreateInfo());
}

template<auto PFunction>
std::string_view SystemPrivate::FunctionNode<PFunction>::GetName()
{
#ifdef __FUNCTION__
	// This is the format of __FUNCTION__ (MSVC/VS 2019 implementation detail).
	// km::rtti::detail_rtti::SystemPrivate::FunctionNode<&{{variable}}>::GetName
	constexpr std::size_t kFunctionNameLength = strlen(__FUNCTION__);
	constexpr std::size_t kPrefixLength = strlen("km::rtti::detail_rtti::SystemPrivate::FunctionNode<&");
	constexpr std::size_t kSuffixLength = strlen(">::GetName");
	constexpr std::size_t kLength = kFunctionNameLength - kPrefixLength - kSuffixLength;
	return { __FUNCTION__ + kPrefixLength, kLength };
#else
	// This is the format of __PRETTY_FUNCTION__ (Cygwin GCC 11.3 implementation detail).
	// static std::string_view km::rtti::detail_rtti::SystemPrivate::FunctionNode<PFunction>::GetName() [with auto PFunction = {{function}}; std::string_view = std::basic_string_view<char>]
	constexpr std::size_t kFunctionNameLength = strlen(__PRETTY_FUNCTION__);
	constexpr std::size_t kPrefixLength = strlen("static std::string_view km::rtti::detail_rtti::SystemPrivate::FunctionNode<PFunction>::GetName() [with auto PFunction = ");
	constexpr std::size_t kSuffixLength = strlen("; std::string_view = std::basic_string_view<char>]");
	constexpr std::size_t kLength = kFunctionNameLength - kPrefixLength - kSuffixLength;
	return { __PRETTY_FUNCTION__ + kPrefixLength, kLength };
#endif
}

template<auto PFunction>
void SystemPrivate::FunctionNode<PFunction>::CreateInfo(std::unique_ptr<info::BaseInfo>& t_pInfo)
{
	t_pInfo = std::make_unique<info::FunctionInfo>();
	auto const pInfo = static_cast<info::FunctionInfo*>(t_pInfo.get());

	using Traits = traits::FunctionTraits<PointerType>;

	pInfo->SetName(GetName());
	pInfo->SetReturnType(queryCvrType<typename Traits::ReturnType>());
	InitFormalArgumentsInfo(*pInfo, typename Traits::ArgumentTypes{});
	pInfo->SetInvokeProxy(MakeFunctionInvokeProxy<PFunction>(typename Traits::ArgumentTypes{}, std::make_index_sequence<Traits::ArgumentTypes::kSize>{}));

	// Go through the extenders list and execute each extender function.
	for (ExtenderNode const* pNode = s_pExtendersList; pNode != nullptr; pNode = pNode->GetNext())
	{
		pNode->Execute();
	}
}

template<typename ...TTypes>
void SystemPrivate::InitFormalArgumentsInfo(info::FunctionInfo& t_info, traits::TypeList<TTypes...>)
{
	constexpr std::size_t kArgumentsCount = traits::TypeList<TTypes...>::kSize;
	if constexpr (kArgumentsCount > 0)
	{
		std::unique_ptr<info::FormalArgumentInfo> arguments[kArgumentsCount];
		for (std::size_t i = 0; i < kArgumentsCount; ++i)
		{
			arguments[i] = std::make_unique<info::FormalArgumentInfo>();
		}
		t_info.AddFormalArguments(arguments);

		CvrType const argumentTypes[] = { queryCvrType<TTypes>()... };
		for (std::size_t i = 0; i < kArgumentsCount; ++i)
		{
			info::FormalArgumentInfo* const pArgumentInfo = t_info.GetFormalArguments()[i].data.get();
			pArgumentInfo->SetType(argumentTypes[i]);
		}
	}
}

template<auto PFunction, typename ...TArgs, std::size_t ...KIndexes>
operations::FunctionInvoke SystemPrivate::MakeFunctionInvokeProxy(traits::TypeList<TArgs...>, std::index_sequence<KIndexes...>)
{
	using PointerType = std::remove_reference_t<decltype(PFunction)>;
	static_assert(traits::kIsFunctionPointerType<PointerType>, "PFunction must be a pointer to non-member function.");

	using Traits = traits::FunctionTraits<PointerType>;
	using ReturnType = typename Traits::ReturnType;
	static_assert(std::is_same_v<traits::TypeList<TArgs...>, typename Traits::ArgumentTypes>);

	return [](info::FunctionInfo const&, void* t_pReturnValue, void* /*t_pThis*/, Span<void* const> t_arguments) -> void const volatile*
	{
		if constexpr (std::is_void_v<ReturnType>)
		{
			// The function has no return value; return nullptr.
			PFunction(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...);
			return nullptr;
		}
		else if constexpr (std::is_lvalue_reference_v<ReturnType>)
		{
			// Return a pointer to the referenced object.
			return &(PFunction(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
		}
		else
		{
			// Perform in-place construction of the return value on t_pReturnValue.
			return ::new (t_pReturnValue) ReturnType(PFunction(std::forward<TArgs>(*static_cast<std::remove_reference_t<TArgs>*>(t_arguments[KIndexes]))...));
		}
	};
}
}

namespace global_registry
{
template<typename T>
Type queryType()
{
	return detail_rtti::SystemPrivate::GetType<T>();
}

template<typename T>
CvrType queryCvrType()
{
	return CvrType{ queryType<T>(), std::is_const_v<std::remove_reference_t<T>>, std::is_volatile_v<std::remove_reference_t<T>>, std::is_reference_v<T>, std::is_rvalue_reference_v<T> };
}

template<auto PVariable, typename>
Variable queryVariable()
{
	return detail_rtti::SystemPrivate::GetVariable<PVariable>();
}

template<auto PFunction, typename>
Function queryFunction()
{
	return detail_rtti::SystemPrivate::GetFunction<PFunction>();
}
}
}
