find_package(KM.Common REQUIRED)

option(
	OPTION_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
	"Optimize function invocation when the amount of argument is low (<= 4) by avoiding heap allocations. Arguments passed by value might still cause heap allocations to be performed if local storage is not used."
	ON
)

add_library(km_rtti)

km_define_api_macro(km_rtti KM_RTTI_API)

set_target_properties(
	km_rtti PROPERTIES
	PROJECT_LABEL "RTTI"
	FOLDER "KM"
	OUTPUT_NAME "KM.RTTI"
	EXPORT_NAME "RTTI"
)

# Make public headers accessible internally without the public prefix.
set(PUBLIC_PREFIX "Public/KM/RTTI")
set(PRIVATE_PREFIX "Private")
target_include_directories(
	km_rtti
	INTERFACE
		"$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
		"$<INSTALL_INTERFACE:Public>"
	PRIVATE
		"${PUBLIC_PREFIX}"
		"${PRIVATE_PREFIX}"
)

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

# Public sources.
set(
	PUBLIC_SOURCES
	"Assert.h"
	"DefaultData.h"
	"DefaultData.inl"
	"ExtensionFramework.h"
	"ExtensionFramework.inl"
	"FormalArgument.h"
	"Function.h"
	"Interface.h"
	"Interface.inl"
	"Object.h"
	"Object.inl"
	"Registry.h"
	"System.h"
	"System.inl"
	"Tags.h"
	"Type.h"
	"Variable.h"
	"Extenders/FormalArgumentInfoExtender.h"
	"Extenders/FormalArgumentInfoExtender.inl"
	"Extenders/FunctionInfoExtender.h"
	"Extenders/InfoExtender.h"
	"Extenders/InfoExtender.inl"
	"Extenders/NativeFunctionInfoExtender.h"
	"Extenders/NativeFunctionInfoExtender.inl"
	"Extenders/NativeTypeInfoExtender.h"
	"Extenders/NativeTypeInfoExtender.inl"
	"Extenders/NativeVariableInfoExtender.h"
	"Extenders/NativeVariableInfoExtender.inl"
	"Extenders/TypeInfoExtender.h"
	"Extenders/VariableInfoExtender.h"
	"Info/BaseInfo.h"
	"Info/Data.h"
	"Info/FormalArgumentInfo.h"
	"Info/FunctionInfo.h"
	"Info/Operations.h"
	"Info/TypeInfo.h"
	"Info/VariableInfo.h"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

# Private sources.
set(
	PRIVATE_SOURCES
	"Assert.cc"
	"AssertHelper.cc"
	"AssertHelper.h"
	"DefaultData.cc"
	"FormalArgument.cc"
	"Function.cc"
	"Object.cc"
	"Registry.cc"
	"System.cc"
	"SystemPrivate.h"
	"Type.cc"
	"Variable.cc"
	"Details/Allocation.h"
	"Details/FunctionInvocation.h"
	"Details/FunctionInvocation.inl"
	"Details/FunctionTraits.h"
	"Details/FunctionTraits.inl"
	"Extenders/FormalArgumentInfoExtender.cc"
	"Extenders/FunctionInfoExtender.cc"
	"Extenders/InfoExtender.cc"
	"Extenders/TypeInfoExtender.cc"
	"Extenders/VariableInfoExtender.cc"
	"Info/BaseInfo.cc"
	"Info/FormalArgumentInfo.cc"
	"Info/FunctionInfo.cc"
	"Info/TypeInfo.cc"
	"Info/VariableInfo.cc"
)
list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

# Other sources.
set(
	OTHER_SOURCES
	"KM.RTTI.natvis"
)

target_sources(
	km_rtti

	PUBLIC FILE_SET HEADERS
	BASE_DIRS "Public"
	FILES ${PUBLIC_SOURCES}

	PRIVATE
	${PRIVATE_SOURCES}
	${OTHER_SOURCES}
)

# Create IDE filters for source files, based on their path.
source_group(
	TREE "${CMAKE_CURRENT_SOURCE_DIR}/${PUBLIC_PREFIX}"
	PREFIX "Public sources"
	FILES ${PUBLIC_SOURCES}
)
source_group(
	TREE "${CMAKE_CURRENT_SOURCE_DIR}/${PRIVATE_PREFIX}"
	PREFIX "Private sources"
	FILES ${PRIVATE_SOURCES}
)

km_install_target(km_rtti)

add_dependencies(
	km_rtti
	km_cmake
)
