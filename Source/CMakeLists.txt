km_find_package(
	KM.Common
	REQUIRED
)

km_component_option(
	OPTION_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
	"Optimize invocation of RTTI::Function objects when the amount of argument is low (<= 4) by avoiding heap allocations. Arguments passed by value might still cause heap allocations to be performed if local storage is not used."
	ON
)

add_library(km_rtti)

km_define_export_macro(km_rtti KM_RTTI_API)

set_target_properties(
	km_rtti PROPERTIES
	PROJECT_LABEL "RTTI"
	OUTPUT_NAME "KM.RTTI"
	EXPORT_NAME "RTTI"
)

# Make project headers accessible by specifying their path from the source directory.
target_include_directories(km_rtti PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(
	km_rtti
	PUBLIC
		KM::Common
)

if(OPTION_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION)
	target_compile_definitions(
		km_rtti
		PRIVATE
			KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION=1
	)
endif()

km_target_sources(
	km_rtti
	"KM.RTTI.natvis"
	INCLUDE_PREFIX "KM/RTTI"
	"DefaultData.cc"
	"DefaultData.h" PUBLIC_HEADER
	"DefaultData.inl" PUBLIC_HEADER
	"ExtensionFramework.h" PUBLIC_HEADER
	"ExtensionFramework.inl" PUBLIC_HEADER
	"Function.cc"
	"Function.h" PUBLIC_HEADER
	"Interface.h" PUBLIC_HEADER
	"Interface.inl" PUBLIC_HEADER
	"Object.cc"
	"Object.h" PUBLIC_HEADER
	"Object.inl" PUBLIC_HEADER
	"Registry.cc"
	"Registry.h" PUBLIC_HEADER
	"System.cc"
	"System.h" PUBLIC_HEADER
	"System.inl" PUBLIC_HEADER
	"SystemPrivate.h"
	"Tags.h" PUBLIC_HEADER
	"Type.cc"
	"Type.h" PUBLIC_HEADER
	"Variable.cc"
	"Variable.h" PUBLIC_HEADER
	# Shared implementation details.
	"Details/Allocation.h"
	"Details/FunctionInvocation.h"
	"Details/FunctionInvocation.inl"
	INCLUDE_PREFIX "KM/RTTI/Extenders"
	"Extenders/FormalArgumentInfoExtender.cc"
	"Extenders/FormalArgumentInfoExtender.h" PUBLIC_HEADER
	"Extenders/FormalArgumentInfoExtender.inl" PUBLIC_HEADER
	"Extenders/FunctionInfoExtender.cc"
	"Extenders/FunctionInfoExtender.h" PUBLIC_HEADER
	"Extenders/InfoExtender.cc"
	"Extenders/InfoExtender.h" PUBLIC_HEADER
	"Extenders/InfoExtender.inl" PUBLIC_HEADER
	"Extenders/NativeFunctionInfoExtender.h" PUBLIC_HEADER
	"Extenders/NativeFunctionInfoExtender.inl" PUBLIC_HEADER
	"Extenders/NativeTypeInfoExtender.h" PUBLIC_HEADER
	"Extenders/NativeTypeInfoExtender.inl" PUBLIC_HEADER
	"Extenders/NativeVariableInfoExtender.h" PUBLIC_HEADER
	"Extenders/NativeVariableInfoExtender.inl" PUBLIC_HEADER
	"Extenders/TypeInfoExtender.cc"
	"Extenders/TypeInfoExtender.h" PUBLIC_HEADER
	"Extenders/VariableInfoExtender.cc"
	"Extenders/VariableInfoExtender.h" PUBLIC_HEADER
	INCLUDE_PREFIX "KM/RTTI/Info"
	"Info/DataHandler.h" PUBLIC_HEADER
	"Info/ExtendableInfo.cc"
	"Info/ExtendableInfo.h" PUBLIC_HEADER
	"Info/FormalArgumentInfo.cc"
	"Info/FormalArgumentInfo.h" PUBLIC_HEADER
	"Info/FunctionInfo.cc"
	"Info/FunctionInfo.h" PUBLIC_HEADER
	"Info/Operations.h" PUBLIC_HEADER
	"Info/SafeInfo.cc"
	"Info/SafeInfo.h" PUBLIC_HEADER
	"Info/SafeInfoPointer.cc"
	"Info/SafeInfoPointer.h" PUBLIC_HEADER
	"Info/SafeInfoPointer.inl" PUBLIC_HEADER
	"Info/TypeInfo.cc"
	"Info/TypeInfo.h" PUBLIC_HEADER
	"Info/VariableInfo.cc"
	"Info/VariableInfo.h" PUBLIC_HEADER
)

# We don't have a per-target export file, as KM.RTTI defines only one target.
km_install_target(km_rtti NO_EXPORT)

# This is the only component of this project, so the main export file is be the component export file.
install(
	EXPORT "${PROJECT_NAME}.RTTI"
	DESTINATION "${KM_CMAKE_INSTALL_PREFIX}"
	NAMESPACE "${KM_EXPORT_NAMESPACE}"
	FILE "${PROJECT_NAME}-config.cmake"
)
