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
)

# Make project headers accessible by specifying their path from the source directory.
set(PRIVATE_PREFIX "private")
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
	"utils.cc"
	"utils.h"
	"utils.inl"
	"plugin_utils.cc"
	"plugin_utils.h"
	# Unit tests.
	"unit_tests/function.cc"
	"unit_tests/interface.cc"
	"unit_tests/object.cc"
	"unit_tests/system.cc"
	"unit_tests/type.cc"
	"unit_tests/type_info.cc"
	"unit_tests/variable.cc"
	"unit_tests/vector.cc"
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
	PREFIX "Private sources"
	FILES ${PRIVATE_SOURCES}
)

add_dependencies(
	km_rtti_unit_tests
	km_cmake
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
	set(SOURCES_PREFIX "external_library")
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
		set(SOURCES_PREFIX "external_plugin")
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
	# This custom target will bring a dependency to the km.test console runner target for the current project.
	# This ensures the console runner target will be available when unit tests are built.
	add_custom_target(
		km_rtti_unit_tests_deps ALL
	)
	add_dependencies(
		km_rtti_unit_tests_deps
		km::tools::test_console_runner
		km_rtti_unit_tests # Enforce re-building unit tests if necessary.
	)
	set_target_properties(
		km_rtti_unit_tests_deps PROPERTIES
		PROJECT_LABEL "km.rtti unit tests"
		FOLDER "km/tools/console runner dependencies"
	)
	add_test(
		NAME "km.rtti.unit_tests"
		COMMAND km::tools::test_console_runner -m "$<TARGET_FILE:km_rtti_unit_tests>"
		WORKING_DIRECTORY "$<TARGET_FILE_DIR:km::tools::test_console_runner>"
	)
endif()
