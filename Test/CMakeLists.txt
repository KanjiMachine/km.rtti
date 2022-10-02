km_find_package(
	"KM.Test"
	REQUIRED
)

add_executable(km_rtti_unit_tests)

set_target_properties(
	km_rtti_unit_tests PROPERTIES
	PROJECT_LABEL "RTTI Unit Tests"
	OUTPUT_NAME "KM.RTTI.UnitTests"
)

# Make project headers accessible by specifying their path from the source directory.
target_include_directories(km_rtti_unit_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(
	km_rtti_unit_tests
	PUBLIC
		km_rtti
		KM::Test
)

km_target_sources(
	km_rtti_unit_tests
	"main.cc"
	"Utils.cc"
	"Utils.h"
	"Utils.inl"
	# Unit tests.
	"UnitTests/Function.cc"
	"UnitTests/Object.cc"
	"UnitTests/System.cc"
	"UnitTests/Type.cc"
	"UnitTests/TypeInfo.cc"
	"UnitTests/Variable.cc"
)

add_test(
	NAME "KM.RTTI.UnitTests"
	COMMAND km_rtti_unit_tests
)
