find_package(km.common REQUIRED)
find_package(km.serialization REQUIRED)

set(_LIBRARY_MODE "")
if(OPTION_KM_RTTI_SERIALIZATION STREQUAL "STATIC")
	set(_LIBRARY_MODE "STATIC")
elseif(OPTION_KM_RTTI_SERIALIZATION STREQUAL "SHARED")
	set(_LIBRARY_MODE "SHARED")
endif()

add_library(km_rtti_serialization ${_LIBRARY_MODE})

km_define_api_macro(km_rtti_serialization KM_RTTI_SERIALIZATION_API)

set_target_properties(
	km_rtti_serialization PROPERTIES
	PROJECT_LABEL "rtti.serialization"
	FOLDER "km"
	OUTPUT_NAME "km.rtti.serialization"
)

# Make public headers accessible internally without the public prefix.
set(PUBLIC_PREFIX "public/km/rtti/serialization")
set(PRIVATE_PREFIX "private")
target_include_directories(
	km_rtti_serialization
	INTERFACE
		"$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/public>"
		"$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
	PRIVATE
		"${PUBLIC_PREFIX}"
		"${PRIVATE_PREFIX}"
)

target_link_libraries(
	km_rtti_serialization
	PUBLIC
		km::common
		km::rtti::core
		km::serialization::core
)

# Public sources.
set(
	PUBLIC_SOURCES
	"context.h"
	"data.h"
	"data.inl"
	"function.h"
	"interface.h"
	"interface.inl"
	"object.h"
	"object.inl"
	"type.h"
	"variable.h"
	"vector.h"
	"vector.inl"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

# Private sources.
set(
	PRIVATE_SOURCES
	"data.cc"
	"function.cc"
	"object.cc"
	"id_map.cc"
	"id_map.h"
	"type.cc"
	"variable.cc"
	"vector.cc"
)
list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

# Other sources.
set(
	OTHER_SOURCES
	"km.rtti.serialization.natvis"
)

target_sources(
	km_rtti_serialization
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

km_install_target(
	km_rtti_serialization
	EXPORT_NAME km::rtti::serialization
)

if(BUILD_TESTING)

	find_package(
		km.test REQUIRED
		OPTIONAL_COMPONENTS console_runner
	)
	get_target_property(_DEFAULT_UNIT_TESTS_DIRECTORY_NAME km::test KM_TEST_DEFAULT_UNIT_TESTS_DIRECTORY_NAME)

	add_library(km_rtti_serialization_unit_tests MODULE)

	set_target_properties(
		km_rtti_serialization_unit_tests PROPERTIES
		PROJECT_LABEL "km.rtti.serialization unit tests"
		FOLDER "km/unit tests"
		OUTPUT_NAME "km.rtti.serialization.unit_tests"
		LIBRARY_OUTPUT_DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
		PDB_OUTPUT_DIRECTORY "${CMAKE_PDB_OUTPUT_DIRECTORY}/${_DEFAULT_UNIT_TESTS_DIRECTORY_NAME}"
	)

	# Make project headers accessible by specifying their path from the source directory.
	set(PRIVATE_PREFIX "test")
	target_include_directories(
		km_rtti_serialization_unit_tests
		PRIVATE
			"${PRIVATE_PREFIX}"
	)

	target_link_libraries(
		km_rtti_serialization_unit_tests
		PRIVATE
			km::rtti::serialization
			km::test
	)

	# Private sources.
	set(
		PRIVATE_SOURCES
		"function.cc"
		"interface.cc"
		"object.cc"
		"type.cc"
		"variable.cc"
		"vector.cc"
		# Unit tests utilities.
		"utils/assert_handler.cc"
		"utils/assert_handler.h"
		"utils/test_types.cc"
		"utils/test_types.h"
	)
	list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

	target_sources(
		km_rtti_serialization_unit_tests
		PRIVATE
			${PRIVATE_SOURCES}
	)

	# Create IDE filters for source files, based on their path.
	source_group(
		TREE "${CMAKE_CURRENT_SOURCE_DIR}/${PRIVATE_PREFIX}"
		PREFIX "Unit tests sources"
		FILES ${PRIVATE_SOURCES}
	)

	if(TARGET km::tools::test_console_runner)

		# This custom target will bring a dependency to the km.test console runner target for the current project.
		# This ensures the console runner target will be available when unit tests are built.
		add_custom_target(
			km_rtti_serialization_unit_tests_deps ALL
		)
		add_dependencies(
			km_rtti_serialization_unit_tests_deps
			km::tools::test_console_runner
			km_rtti_serialization_unit_tests # Enforce re-building unit tests if necessary.
		)
		set_target_properties(
			km_rtti_serialization_unit_tests_deps PROPERTIES
			PROJECT_LABEL "km.rtti.serialization unit tests"
			FOLDER "km/tools/console runner dependencies"
		)
		add_test(
			NAME "km.rtti.serialization.unit_tests"
			COMMAND km::tools::test_console_runner -m "$<TARGET_FILE:km_rtti_serialization_unit_tests>"
			WORKING_DIRECTORY "$<TARGET_FILE_DIR:km::tools::test_console_runner>"
		)

	endif()

endif()
