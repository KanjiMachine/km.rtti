km_find_package(
	KM.Test
	REQUIRED
)

add_library(km_rtti_unit_tests MODULE)

set_target_properties(
	km_rtti_unit_tests PROPERTIES
	PROJECT_LABEL "Unit Tests"
	OUTPUT_NAME "KM.RTTI.UnitTests"
	LIBRARY_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}/UnitTests"
	PDB_OUTPUT_DIRECTORY "${KM_OUTPUT_DIRECTORY}/UnitTests"
)

# Make project headers accessible by specifying their path from the source directory.
target_include_directories(km_rtti_unit_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(
	km_rtti_unit_tests
	PRIVATE
		km_rtti
		KM::Test
)

km_target_sources(
	km_rtti_unit_tests
	"Utils.cc"
	"Utils.h"
	"Utils.inl"
	# Unit tests.
	"UnitTests/Function.cc"
	"UnitTests/Interface.cc"
	"UnitTests/Object.cc"
	"UnitTests/System.cc"
	"UnitTests/Type.cc"
	"UnitTests/TypeInfo.cc"
	"UnitTests/Variable.cc"
)

# This custom target will bring a dependency to the KM.Test console runner target for the current project.
# This ensures the console runner target will be available when unit tests are built.
add_custom_target(
	km_rtti_unit_tests_deps ALL
)
add_dependencies(
	km_rtti_unit_tests_deps
	KM::Test.ConsoleRunner
	km_rtti_unit_tests # Enforce re-building unit tests if necessary.
)
set_target_properties(
	km_rtti_unit_tests_deps PROPERTIES
	PROJECT_LABEL "Unit Tests [Console Runner dependency]"
)
add_test(
	NAME "KM.RTTI.UnitTests"
	COMMAND KM::Test.ConsoleRunner
)
