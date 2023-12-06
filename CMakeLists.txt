# FILE_SET requires at least version 3.23.
cmake_minimum_required(VERSION 3.23)

# Enable grouping projects into folders. It also groups CMake targets together.
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Add km.cmake to the module path.
set(KM_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../km.cmake" CACHE PATH "Path to the km.cmake modules.")
list(APPEND CMAKE_MODULE_PATH "${KM_CMAKE_PATH}")

project(
	km.rtti
	VERSION 0.1
	DESCRIPTION "Run-time type information framework."
	LANGUAGES CXX
)

include(km-cmake OPTIONAL)
if(NOT COMMAND km_cmake_check_version)
	message(FATAL_ERROR "Failed to include the km-cmake module. Make sure that it has been installed correctly or that KM_CMAKE_PATH points to the directory containing the km.cmake modules.")
endif()
km_cmake_check_version(1)

# General C++ settings.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)

add_subdirectory("core")
add_subdirectory("modules")

include(CTest)
add_subdirectory("test")

km_generate_package_config()
