find_package(km.common REQUIRED)
find_package(km.type_id REQUIRED)

option(
	OPTION_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
	"Optimize function invocation when the amount of argument is low (<= 4) by avoiding heap allocations. Arguments passed by value might still cause heap allocations to be performed if local storage is not used."
	ON
)

add_library(km_rtti)

km_define_api_macro(km_rtti KM_RTTI_API)

set_target_properties(
	km_rtti PROPERTIES
	PROJECT_LABEL "rtti"
	FOLDER "km"
	OUTPUT_NAME "km.rtti"
)

# Make public headers accessible internally without the public prefix.
set(PUBLIC_PREFIX "public/km/rtti")
set(PRIVATE_PREFIX "private")
target_include_directories(
	km_rtti
	INTERFACE
		"$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/public>"
		"$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
	PRIVATE
		"${PUBLIC_PREFIX}"
		"${PRIVATE_PREFIX}"
)

target_link_libraries(
	km_rtti
	PUBLIC
		km::common
		km::type_id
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
	"assert.h"
	"data.h"
	"data.inl"
	"default_data.h"
	"extension_framework.h"
	"extension_framework.inl"
	"formal_argument.h"
	"function.h"
	"interface.h"
	"interface.inl"
	"object.h"
	"object.inl"
	"registry.h"
	"system.h"
	"system.inl"
	"tags.h"
	"type.h"
	"variable.h"
	"_cpp/common.h"
	"_cpp/extensions.h"
	"_cpp/functions.h"
	"_cpp/functions.inl"
	"_cpp/types.h"
	"_cpp/types.inl"
	"_cpp/variables.h"
	"_cpp/variables.inl"
	"extensions/cpp_function_info_extender.h"
	"extensions/cpp_function_info_extender.inl"
	"extensions/cpp_type_info_extender.h"
	"extensions/cpp_type_info_extender.inl"
	"extensions/cpp_variable_info_extender.h"
	"extensions/cpp_variable_info_extender.inl"
	"extensions/formal_argument_info_extender.h"
	"extensions/formal_argument_info_extender.inl"
	"extensions/function_info_extender.h"
	"extensions/info_extender.h"
	"extensions/info_extender.inl"
	"extensions/token.h"
	"extensions/type_info_extender.h"
	"extensions/variable_info_extender.h"
	"info/basic_info.h"
	"info/extension.h"
	"info/formal_argument_info.h"
	"info/function_info.h"
	"info/operations.h"
	"info/type_info.h"
	"info/variable_info.h"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

# Private sources.
set(
	PRIVATE_SOURCES
	"assert.cc"
	"assert_helper.cc"
	"assert_helper.h"
	"formal_argument.cc"
	"function.cc"
	"object.cc"
	"registry.cc"
	"system.cc"
	"system_private.h"
	"type.cc"
	"variable.cc"
	"_cpp/common.cc"
	"_cpp/extensions.cc"
	"_cpp/functions.cc"
	"_cpp/types.cc"
	"_cpp/variables.cc"
	"details/allocation.h"
	"details/function_invocation.h"
	"details/function_invocation.inl"
	"details/function_traits.h"
	"details/function_traits.inl"
	"extensions/formal_argument_info_extender.cc"
	"extensions/function_info_extender.cc"
	"extensions/info_extender.cc"
	"extensions/token.cc"
	"extensions/type_info_extender.cc"
	"extensions/variable_info_extender.cc"
	"info/basic_info.cc"
	"info/formal_argument_info.cc"
	"info/function_info.cc"
	"info/type_info.cc"
	"info/variable_info.cc"
)
list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

# Other sources.
set(
	OTHER_SOURCES
	"km.rtti.natvis"
)

target_sources(
	km_rtti
	PUBLIC FILE_SET HEADERS
		BASE_DIRS "public"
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

add_dependencies(
	km_rtti
	km_cmake
)

km_install_target(
	km_rtti
	EXPORT_NAME km::rtti::core
)
