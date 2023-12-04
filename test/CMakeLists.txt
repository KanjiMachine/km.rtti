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

# If the core library is compiled as shared library, then add some tests for cross-library usage.
get_target_property(_KM_RTTI_CORE_LIBRARY_TYPE km::rtti::core TYPE)
if(_KM_RTTI_CORE_LIBRARY_TYPE STREQUAL "SHARED_LIBRARY")

	target_compile_definitions(
		km_rtti_unit_tests
		PRIVATE KM_RTTI_UNIT_TESTS_WITH_EXTERNAL_LIBRARIES
	)

	# Helper shared library linked by the unit test module for testing cross-library usage.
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
