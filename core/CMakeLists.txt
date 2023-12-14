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
			KM_RTTI_FUNCTION_LOW_ARGUMENT_COUNT_INVOKE_OPTIMIZATION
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
	"vector.h"
	"vector.inl"
	"_cpp/common.h"
	"_cpp/extensions.h"
	"_cpp/functions.h"
	"_cpp/functions.inl"
	"_cpp/types.h"
	"_cpp/types.inl"
	"_cpp/variables.h"
	"_cpp/variables.inl"
	"extensions/cpp_data.h"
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
	"formal_argument.cc"
	"function.cc"
	"object.cc"
	"registry.cc"
	"system.cc"
	"system_private.h"
	"type.cc"
	"variable.cc"
	"vector.cc"
	"_cpp/common.cc"
	"_cpp/extensions.cc"
	"_cpp/functions.cc"
	"_cpp/types.cc"
	"_cpp/variables.cc"
	"details/allocation.h"
	"details/function_info_helpers.h"
	"details/function_invocation.h"
	"details/function_invocation.inl"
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

if(BUILD_TESTING)

	find_package(
		km.test REQUIRED
		OPTIONAL_COMPONENTS console_runner
	)
	get_target_property(_DEFAULT_UNIT_TESTS_DIRECTORY_NAME km::test KM_TEST_DEFAULT_UNIT_TESTS_DIRECTORY_NAME)

	add_library(km_rtti_unit_tests MODULE)

	set_target_properties(
		km_rtti_unit_tests PROPERTIES
		PROJECT_LABEL "km.rtti unit tests"
		FOLDER "km/unit tests"
		OUTPUT_NAME "km.rtti.unit_tests"
		LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
		PDB_OUTPUT_DIRECTORY "${CMAKE_PDB_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
		# Build this module as part of the default build process.
		EXCLUDE_FROM_ALL FALSE
	)

	# Make project headers accessible by specifying their path from the source directory.
	set(PRIVATE_PREFIX "test")
	target_include_directories(
		km_rtti_unit_tests
		PRIVATE
			"${PRIVATE_PREFIX}"
	)

	target_link_libraries(
		km_rtti_unit_tests
		PRIVATE
			km::rtti::core
			km::test
	)

	# Private sources.
	set(
		PRIVATE_SOURCES
		"function.cc"
		"interface.cc"
		"object.cc"
		"system.cc"
		"type.cc"
		"type_info.cc"
		"variable.cc"
		"vector.cc"
		# Unit tests utilities.
		"utils/common.cc"
		"utils/common.h"
		"utils/common.inl"
		"utils/plugin.cc"
		"utils/plugin.h"
	)
	list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

	target_sources(
		km_rtti_unit_tests
		PRIVATE
			${PRIVATE_SOURCES}
	)

	# Create IDE filters for source files, based on their path.
	source_group(
		TREE "${CMAKE_CURRENT_SOURCE_DIR}/${PRIVATE_PREFIX}"
		PREFIX "Unit tests sources"
		FILES ${PRIVATE_SOURCES}
	)

	get_target_property(_KM_RTTI_CORE_LIBRARY_TYPE km::rtti::core TYPE)
	if(_KM_RTTI_CORE_LIBRARY_TYPE STREQUAL "SHARED_LIBRARY")

		message(VERBOSE "External shared library unit tests are enabled.")

		# Enable external shared library unit tests.
		target_compile_definitions(
			km_rtti_unit_tests
			PRIVATE
				KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_LIBRARY
		)

		# Helper shared library linked by the unit test module, used for the external shared library unit tests.
		add_library(km_rtti_unit_tests_external_library SHARED)
		km_define_api_macro(km_rtti_unit_tests_external_library KM_RTTI_UNIT_TESTS_EXTERNAL_LIBRARY_API)
		set_target_properties(
			km_rtti_unit_tests_external_library PROPERTIES
			PROJECT_LABEL "external library"
			FOLDER "km/unit tests/km.rtti unit tests helpers"
			OUTPUT_NAME "km.rtti.unit_tests.external_library"
			ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
			LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
			RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
			PDB_OUTPUT_DIRECTORY "${CMAKE_PDB_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
		)

		# Make project headers accessible by specifying their path from the source directory.
		# These headers will be available to the unit test module as well.
		set(SOURCES_PREFIX "test/external_library")
		target_include_directories(
			km_rtti_unit_tests_external_library
			PUBLIC
				"${SOURCES_PREFIX}"
		)
		target_link_libraries(
			km_rtti_unit_tests_external_library
			PRIVATE
				km::rtti::core
		)
		target_link_libraries(
			km_rtti_unit_tests
			PRIVATE
				km_rtti_unit_tests_external_library
		)

		# Private sources.
		set(
			ALL_SOURCES
			"external_library.cc"
			"external_library.h"
		)
		list(TRANSFORM ALL_SOURCES PREPEND "${SOURCES_PREFIX}/")
		target_sources(
			km_rtti_unit_tests_external_library
			PRIVATE
				${ALL_SOURCES}
		)

		# Create IDE filters for source files, based on their path.
		source_group(
			TREE "${CMAKE_CURRENT_SOURCE_DIR}/${SOURCES_PREFIX}"
			PREFIX "All sources"
			FILES ${ALL_SOURCES}
		)

		# Determine how to (un)load plugins.
		include(CheckIncludeFileCXX)
		check_include_file_cxx("dlfcn.h" HAS_POSIX_DLFCN_H)
		if (HAS_POSIX_DLFCN_H)
			# Go the POSIX way.
			target_compile_definitions(
				km_rtti_unit_tests
				PRIVATE
					KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_POSIX_DLFCN
			)
			target_link_libraries(
				km_rtti_unit_tests
				PRIVATE
					dl
			)
			set(_ENABLE_PLUGIN_UNIT_TESTS TRUE)
			message(VERBOSE "Using POSIX dlopen()/dlclose() for the plugin unit tests.")
		else()
			check_include_file_cxx("Windows.h" HAS_WINDOWS_H)
			if(HAS_WINDOWS_H)
				# Go the WinAPI way.
				target_compile_definitions(
					km_rtti_unit_tests
					PRIVATE
						KM_RTTI_UNIT_TESTS_PLUGIN_LOAD_USE_WINAPI
				)
				set(_ENABLE_PLUGIN_UNIT_TESTS TRUE)
				message(VERBOSE "Using WinAPI LoadLibrary()/FreeLibrary() for the plugin unit tests.")
			else()
				set(_ENABLE_PLUGIN_UNIT_TESTS FALSE)
				message(VERBOSE "Couldn't determine how to (un)load the helper plugin at run-time. The plugin unit tests will be skipped.")
			endif()
		endif()

		if(_ENABLE_PLUGIN_UNIT_TESTS)

			message(VERBOSE "External plugin unit tests are enabled.")

			# Enable external plugin unit tests.
			target_compile_definitions(
				km_rtti_unit_tests
				PRIVATE
					KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_PLUGIN
			)

			# Helper plugin linked by the unit test module at run-time, used for the plugin unit tests.
			add_library(km_rtti_unit_tests_external_plugin MODULE)
			set_target_properties(
				km_rtti_unit_tests_external_plugin PROPERTIES
				PROJECT_LABEL "external plugin"
				FOLDER "km/unit tests/km.rtti unit tests helpers"
				OUTPUT_NAME "km.rtti.unit_tests.external_plugin"
				ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
				LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
				RUNTIME_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
				PDB_OUTPUT_DIRECTORY "${CMAKE_PDB_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
			)

			# Provide the name of the helper plugin to the unit test module, so no run-time search is needed.
			target_compile_definitions(
				km_rtti_unit_tests
				PRIVATE
					KM_RTTI_UNIT_TESTS_EXTERNAL_PLUGIN_NAME="$<TARGET_FILE_NAME:km_rtti_unit_tests_external_plugin>"
			)

			# Make project headers accessible by specifying their path from the source directory.
			set(SOURCES_PREFIX "test/external_plugin")
			target_include_directories(
				km_rtti_unit_tests_external_plugin
				PRIVATE
					"${SOURCES_PREFIX}"
			)
			target_link_libraries(
				km_rtti_unit_tests_external_plugin
				PRIVATE
					km::rtti::core
			)

			# Private sources.
			set(
				PRIVATE_SOURCES
				"external_plugin.cc"
			)
			list(TRANSFORM PRIVATE_SOURCES PREPEND "${SOURCES_PREFIX}/")
			target_sources(
				km_rtti_unit_tests_external_plugin
				PRIVATE
					${PRIVATE_SOURCES}
			)

			# Create IDE filters for source files, based on their path.
			source_group(
				TREE "${CMAKE_CURRENT_SOURCE_DIR}/${SOURCES_PREFIX}"
				PREFIX "Private sources"
				FILES ${PRIVATE_SOURCES}
			)

			# Rebuild the plugin every time the unit tests themselves are built.
			add_dependencies(
				km_rtti_unit_tests
				km_rtti_unit_tests_external_plugin
			)

		endif()

		unset(_ENABLE_PLUGIN_UNIT_TESTS)

	else()

		message(VERBOSE "The RTTI core library isn't compiled as shared library. Shared library and plugin unit tests will be skipped.'")

	endif()

	unset(_KM_RTTI_CORE_LIBRARY_TYPE)
	unset(_DEFAULT_UNIT_TESTS_DIRECTORY_NAME)

	if(TARGET km::tools::test_console_runner)

		# If the console runner can be built, then build it as part of the default build process.
		# When building the console runner, this module is built as well.
		get_target_property(_ALIASED_TARGET km::tools::test_console_runner ALIASED_TARGET)
		if(_ALIASED_TARGET)
			set_property(
				TARGET "${_ALIASED_TARGET}"
				PROPERTY EXCLUDE_FROM_ALL FALSE
			)
			add_dependencies("${_ALIASED_TARGET}" km_rtti_unit_tests)
		endif()
		add_test(
			NAME "km.rtti.unit_tests"
			COMMAND km::tools::test_console_runner -m "$<TARGET_FILE:km_rtti_unit_tests>"
			WORKING_DIRECTORY "$<TARGET_FILE_DIR:km::tools::test_console_runner>"
		)

	endif()

endif()
