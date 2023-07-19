find_package(km.test REQUIRED)

add_library(km_rtti_unit_tests MODULE)

set_target_properties(
	km_rtti_unit_tests PROPERTIES
	PROJECT_LABEL "km.rtti unit tests"
	FOLDER "km/Unit tests"
	OUTPUT_NAME "km.rtti.unit_tests"
	LIBRARY_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}/unit-tests"
	PDB_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}/unit-tests"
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
		km_rtti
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

# Don't install unit test targets.
#km_install_target(km_rtti_unit_tests)

add_dependencies(
	km_rtti_unit_tests
	km_cmake
)

# This custom target will bring a dependency to the KM.Test console runner target for the current project.
# This ensures the console runner target will be available when unit tests are built.
add_custom_target(
	km_rtti_unit_tests_deps ALL
)
add_dependencies(
	km_rtti_unit_tests_deps
	km::test::console_runner
	km_rtti_unit_tests # Enforce re-building unit tests if necessary.
)
set_target_properties(
	km_rtti_unit_tests_deps PROPERTIES
	PROJECT_LABEL "km.rtti unit tests [console runner dependency]"
	FOLDER "km/Tools/Console runner dependencies"
)
add_test(
	NAME "km.rtti.unit_tests"
	COMMAND km::test::console_runner
)
