# OPTION_KM_RTTI_SERIALIZATION
set(OPTION_KM_RTTI_SERIALIZATION "IGNORE" CACHE STRING "Build the optional module 'km.rtti.serialization' (serialization support library for km.rtti).")
set_property(
	CACHE OPTION_KM_RTTI_SERIALIZATION
	PROPERTY STRINGS
		"IGNORE" # Don't build it.
		"AUTO" # Build it according to the default settings for libraries (BUILD_SHARED_LIBS).
		"SHARED" # Build it as shared library.
		"STATIC" # Build it as static library.
)

# AUTO, TRUE and ON are considered equivalent.
set(_OPTION_KM_RTTI_SERIALIZATION_VALUES "AUTO;SHARED;STATIC;TRUE;ON")
if(OPTION_KM_RTTI_SERIALIZATION IN_LIST _OPTION_KM_RTTI_SERIALIZATION_VALUES)
	if(OPTION_KM_RTTI_SERIALIZATION STREQUAL "SHARED")
		set(_LIBRARY_TYPE_MSG "SHARED library")
	elseif(OPTION_KM_RTTI_SERIALIZATION STREQUAL "STATIC")
		set(_LIBRARY_TYPE_MSG "STATIC library")
	else()
		set(_LIBRARY_TYPE_MSG "library according to BUILD_SHARED_LIBS")
	endif()
	message(STATUS "Building 'km.rtti.serialization' as ${_LIBRARY_TYPE_MSG}.")
  add_subdirectory("serialization")
endif()
