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
	"data.h"
	"type.h"
)
list(TRANSFORM PUBLIC_SOURCES PREPEND "${PUBLIC_PREFIX}/")

# Private sources.
set(
	PRIVATE_SOURCES
	"data.cc"
	"id_map.cc"
	"id_map.h"
	"type.cc"
)
list(TRANSFORM PRIVATE_SOURCES PREPEND "${PRIVATE_PREFIX}/")

target_sources(
	km_rtti_serialization
	PUBLIC FILE_SET HEADERS
		BASE_DIRS "public"
		FILES ${PUBLIC_SOURCES}
	PRIVATE
		${PRIVATE_SOURCES}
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
