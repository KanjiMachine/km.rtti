find_package(
	km.test REQUIRED
	OPTIONAL_COMPONENTS console_runner
)

add_library(km_rtti_unit_tests MODULE)

get_target_property(_DEFAULT_UNIT_TESTS_DIRECTORY_NAME km::test KM_TEST_DEFAULT_UNIT_TESTS_DIRECTORY_NAME)
set_target_properties(
	km_rtti_unit_tests PROPERTIES
	PROJECT_LABEL "km.rtti unit tests"
	FOLDER "km/unit tests"
	OUTPUT_NAME "km.rtti.unit_tests"
	LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
	PDB_OUTPUT_DIRECTORY "${CMAKE_PDB_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
)
unset(_DEFAULT_UNIT_TESTS_DIRECTORY_NAME)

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
