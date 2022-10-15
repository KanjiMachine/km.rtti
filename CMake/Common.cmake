# Common options. These options affect the behaviour of some of the functions defined here.
option(
	OPTION_INSTALL_DEPENDENCIES
	"Install dependencies together with the built targets. This is useful when deploying targets into environments where it's common practice to provide all of them in a single place (e.g. Windows or any other OS without a default package manager)."
	OFF
)
option(
	OPTION_BUILD_INTERFACE_USE_SYMLINKS
	"Whether to use symlinks when generating the include tree used as build interface for projects. If OFF, the include files will be copied to the build tree instead of creating symlinks. Turning OFF this option is unsuited for development as it detatches the public headers from the corresponding source files. It's recommended to keep it ON unless you just want to build the project and your platform has restriction on symlinks (e.g. Windows) or they are not supported."
	ON
)

# Define a CMake option variable that is tied to a specific install component.
# When this project is integrated as external project, all the component options are
# enabled by default, and only the targets that are used by the dependent projects will
# be built by default. If this project is the main project, then the option is treated
# as a normal user-configurable option with the specified default value.
function(km_component_option OPTION_VARIABLE OPTION_DESCRIPTION OPTION_DEFAULT_VALUE)
	if(NOT "${PROJECT_NAME}" STREQUAL "${CMAKE_PROJECT_NAME}")
		# Define as internal variable. It cannot be configured by the user.
		set(
			"${OPTION_VARIABLE}"
			ON
			CACHE INTERNAL
			"${OPTION_DESCRIPTION}"
			FORCE
		)
	else()
		# Define as option. It can be configured by the user.
		option(
			"${OPTION_VARIABLE}"
			"${OPTION_DESCRIPTION}"
			"${OPTION_DEFAULT_VALUE}"
		)
	endif()
endfunction()

# Wrapper around importing dependencies.
# It allows to either import the dependencies as a collection of imported targets through
# find_package(), or include them as part of the current project (they will be built together,
# but not exported). This allows easy development of external libraries together with this project.
# In order to incldue the external project as part of the current one, define the CMake variable
# KM_DEPENDENCY_<package-name>_PATH in the CMake command line and make it point to the path that
# contains the root CMakeLists.txt file for that project.
# When included in the build system, the imported project is responsible of creating the required
# target aliases in order to make the targets accessible through their install export name.
function(km_find_package PACKAGE_NAME)
	if(KM_DEPENDENCY_${PACKAGE_NAME}_PATH)
		# Check if PACKAGE_NAME has been already integrated. We don't need to do anything in such case.
		get_property(PACKAGE_IMPORTED GLOBAL PROPERTY "KM_DEPENDENCY_${PACKAGE_NAME}")
		if(NOT PACKAGE_IMPORTED)
			# Remember that PACKAGE_NAME was already imported.
			set_property(GLOBAL PROPERTY "KM_DEPENDENCY_${PACKAGE_NAME}" ON)
			# Integrate PACKAGE_NAME as part of this project. All the targets defined by the project won't
			# be built by default unless they're an actual dependency of at least one target in the main
			# project.
			message(STATUS "Integrating external dependency '${PACKAGE_NAME}' into the current project.")
			add_subdirectory("${KM_DEPENDENCY_${PACKAGE_NAME}_PATH}" "${CMAKE_BINARY_DIR}/Dependencies/${PACKAGE_NAME}" EXCLUDE_FROM_ALL)
		endif()
	else()
		# Import PACKAGE_NAME as an external dependency, the normal way.
		message(STATUS "Finding external dependency '${PACKAGE_NAME}'.")
		find_package("${PACKAGE_NAME}" ${ARGN})
	endif()
endfunction()

# Handy function that defines the export macro for a library target according to the library type and target system.
function(km_define_export_macro TARGET MACRO_NAME)
	get_target_property(LIBRARY_TYPE "${TARGET}" TYPE)
	message(DEBUG "Project '${TARGET}' is of type '${LIBRARY_TYPE}'.")
	message(DEBUG "Target system is '${CMAKE_SYSTEM_NAME}'.")

	if(LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
		# Static library.
		set(EXPORT_TYPE "static library")
		target_compile_definitions("${TARGET}" PUBLIC "${MACRO_NAME}=")
	elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows" OR CMAKE_SYSTEM_NAME STREQUAL "Cygwin")
		# Shared library on a DLL platform.
		set(EXPORT_TYPE "shared library (DLL)")
		target_compile_definitions("${TARGET}" PRIVATE "${MACRO_NAME}=__declspec(dllexport)" INTERFACE "${MACRO_NAME}=__declspec(dllimport)")
	else()
		# Shared library on a non-DLL platform.
		set(EXPORT_TYPE "shared library (non-DLL)")
		target_compile_definitions("${TARGET}" PUBLIC "${MACRO_NAME}=")
	endif()

	message(STATUS "Export macro configured for project '${TARGET}' as ${EXPORT_TYPE}.")
endfunction()

# Build interface files bootstrap function.
# The option OPTION_BUILD_INTERFACE_USE_SYMLINKS determines how the bootstrap process is performed (symlink vs copy).
# This is an internal function and it's not meant to be invoked from outside this file.
function(_km_bootstrap_build_interface_file TARGET FILE)
	get_target_property(
		BUILD_INTERFACE_INCLUDE_PATH
		"${TARGET}"
		KM_BUILD_INTERFACE_INCLUDE_PATH
	)
	get_source_file_property(
		INTERFACE_INCLUDE_PREFIX
		"${FILE}"
		KM_INTERFACE_INCLUDE_PREFIX
	)
	if(BUILD_INTERFACE_INCLUDE_PATH AND INTERFACE_INCLUDE_PREFIX)
		cmake_path(GET FILE FILENAME HEADER_FILENAME)
		set(TARGET_DIRECTORY "${BUILD_INTERFACE_INCLUDE_PATH}/${INTERFACE_INCLUDE_PREFIX}")
		set(TARGET_FILE "${TARGET_DIRECTORY}/${HEADER_FILENAME}")
		file(MAKE_DIRECTORY "${TARGET_DIRECTORY}")
		if(OPTION_BUILD_INTERFACE_USE_SYMLINKS)
			# Create a symlink in the build tree that points to the original file in the source tree.
			message(DEBUG "  Creating symbolic link '${TARGET_FILE}' -> '${FILE}'")
			execute_process(
				COMMAND
					"${CMAKE_COMMAND}"
					-E create_symlink
						"${FILE}"
						"${TARGET_FILE}"
			)
		else()
			# Copy the file from the source tree to the build tree.
			message(DEBUG "  Copying file '${FILE}' to '${TARGET_FILE}'")
			file(COPY_FILE "${FILE}" "${TARGET_FILE}" ONLY_IF_DIFFERENT)
		endif()
	endif()
endfunction()

# Install interface files bootstrap function.
# This is an internal function and it's not meant to be invoked from outside this file.
function(_km_bootstrap_install_interface_file TARGET FILE)
	get_target_property(
		INSTALL_INTERFACE_INCLUDE_PATH
		"${TARGET}"
		KM_INSTALL_INTERFACE_INCLUDE_PATH
	)
	get_source_file_property(
		INTERFACE_INCLUDE_PREFIX
		"${FILE}"
		KM_INTERFACE_INCLUDE_PREFIX
	)
	if(INSTALL_INTERFACE_INCLUDE_PATH AND INTERFACE_INCLUDE_PREFIX)
		cmake_path(GET FILE FILENAME FILE_NAME)
		set(INSTALL_DIRECTORY "${INSTALL_INTERFACE_INCLUDE_PATH}/${INTERFACE_INCLUDE_PREFIX}")
		message(DEBUG "  File '${FILE}' will be installed as '[INSTALL_PREFIX]/${INSTALL_DIRECTORY}/${FILE_NAME}'")
		install(
			FILES "${FILE}"
			DESTINATION "${INSTALL_DIRECTORY}"
			COMPONENT "Development"
		)
	endif()
endfunction()

# Setup the build interface include path.
# If the path is already setup, it does nothing.
# This is an internal function and it's not meant to be invoked from outside this file.
function(_km_init_build_interface_include_path TARGET)
	# Skip if it was already setup.
	get_target_property(
		BUILD_INTERFACE_INCLUDE_PATH
		"${TARGET}"
		KM_BUILD_INTERFACE_INCLUDE_PATH
	)
	if(BUILD_INTERFACE_INCLUDE_PATH)
		return()
	endif()

	# Store the build interface include path in TARGET as a custom property.
	set(INCLUDE_PATH "${CMAKE_CURRENT_BINARY_DIR}/include/${TARGET}")
	message(STATUS "Setting up build interface include path for target '${TARGET}' as '${INCLUDE_PATH}'.")
	set_target_properties(
		"${TARGET}" PROPERTIES
		KM_BUILD_INTERFACE_INCLUDE_PATH "${INCLUDE_PATH}"
	)
	target_include_directories("${TARGET}" INTERFACE "$<BUILD_INTERFACE:${INCLUDE_PATH}>")

	# Remove the content of the build interface include path. We'll recreate it from scratch.
	file(REMOVE_RECURSE "${INCLUDE_PATH}")

	# Bootstrap all the public headers already added to TARGET.
	get_target_property(
		PUBLIC_HEADERS
		"${TARGET}"
		KM_PUBLIC_HEADERS
	)
	if(PUBLIC_HEADERS)
		foreach(HEADER_FILE IN LISTS PUBLIC_HEADERS)
			_km_bootstrap_build_interface_file("${TARGET}" "${HEADER_FILE}")
		endforeach()
	endif()
endfunction()

# Handy function for defining source files for a target and also specify the public headers.
function(km_target_sources TARGET)
	set(CURRENT_SOURCES "")
	set(CURRENT_PUBLIC_HEADERS "")
	set(LAST_ITEM "")
	set(PROCESS_INCLUDE_PREFIX OFF)
	# Use an empty include prefix if not specified.
	set(CURRENT_INCLUDE_PREFIX "")

	foreach(ITEM IN LISTS ARGN)
		if(PROCESS_INCLUDE_PREFIX)
			set(CURRENT_INCLUDE_PREFIX "${ITEM}")
			set(PROCESS_INCLUDE_PREFIX OFF)
		else()
			if(ITEM STREQUAL "PUBLIC_HEADER")
				if(LAST_ITEM)
					# Add the file to the list of public headers.
					# Also store a custom property holding the interface include prefix for the file.
					# The prefix is relative to either the build interface or install interface path, depending on the context.
					list(APPEND CURRENT_PUBLIC_HEADERS "${LAST_ITEM}")
					set_source_files_properties(
						"${LAST_ITEM}" PROPERTIES
						KM_INTERFACE_INCLUDE_PREFIX "${CURRENT_INCLUDE_PREFIX}"
					)
					set(LAST_ITEM "")
				endif()
			elseif(ITEM STREQUAL INCLUDE_PREFIX)
				set(LAST_ITEM "")
				set(PROCESS_INCLUDE_PREFIX ON)
			else()
				# Convert all the files to absolute paths.
				cmake_path(
					ABSOLUTE_PATH ITEM
					BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
					NORMALIZE
					OUTPUT_VARIABLE FILE_ABSOLUTE_PATH
				)
				set(LAST_ITEM "${FILE_ABSOLUTE_PATH}")
				list(APPEND CURRENT_SOURCES "${FILE_ABSOLUTE_PATH}")
			endif()
		endif()
	endforeach()

	# Add new source files.
	if(CURRENT_SOURCES)
		target_sources("${TARGET}" PRIVATE ${CURRENT_SOURCES})
		message(STATUS "Adding sources to project '${TARGET}':")
		foreach(SOURCE_FILE IN LISTS CURRENT_SOURCES)
			# Print them as relative path, to make the log less cluttered.
			cmake_path(
				RELATIVE_PATH SOURCE_FILE
				OUTPUT_VARIABLE SOURCE_FILE
			)
			message(STATUS "  ${SOURCE_FILE}")
		endforeach()

		# Automatically create IDE filters for source files, based on their path.
		source_group(
			TREE "${CMAKE_CURRENT_SOURCE_DIR}"
			PREFIX "Source files"
			FILES ${CURRENT_SOURCES}
		)
	endif()

	# Add new public headers.
	if(CURRENT_PUBLIC_HEADERS)
		message(STATUS "Adding public headers to project '${TARGET}':")
		foreach(HEADER_FILE IN LISTS CURRENT_PUBLIC_HEADERS)
			# Print them as relative path, to make the log less cluttered.
			cmake_path(
				RELATIVE_PATH HEADER_FILE
				OUTPUT_VARIABLE HEADER_FILE
			)
			message(STATUS "  ${HEADER_FILE}")
		endforeach()

		# Bootstrap headers for the build and install interfaces before updating the KM_PUBLIC_HEADERS property.
		# Init the build interface include path if it hasn't been done yet.
		_km_init_build_interface_include_path("${TARGET}")
		foreach(HEADER_FILE IN LISTS CURRENT_PUBLIC_HEADERS)
			_km_bootstrap_build_interface_file("${TARGET}" "${HEADER_FILE}")
			_km_bootstrap_install_interface_file("${TARGET}" "${HEADER_FILE}")
		endforeach()

		# Update the KM_PUBLIC_HEADERS property.
		get_target_property(PUBLIC_HEADERS "${TARGET}" KM_PUBLIC_HEADERS)
		if(NOT PUBLIC_HEADERS)
			set(PUBLIC_HEADERS "")
		endif()
		list(APPEND PUBLIC_HEADERS ${CURRENT_PUBLIC_HEADERS})
		set_target_properties(
			"${TARGET}" PROPERTIES
			KM_PUBLIC_HEADERS "${PUBLIC_HEADERS}"
		)
	endif()
endfunction()

# Handy function for installing targets and their associated export files.
# The namespace for exported targets can be customized with KM_EXPORT_NAMESPACE.
# Public headers will be installed in their respective include prefix inside the install tree's include path.
# The path where the package file will be installed can be customized with KM_CMAKE_INSTALL_PREFIX.
# If NO_EXPORT is specified as second argument after the target, then the package configuration file
# with the exports won't be generated. This is recommended if the target provides only runtime components
# (e.g. an application).
# If OPTION_INSTALL_DEPENDENCIES is ON, then an additional install rule is created for installing runtime
# dependencies of TARGET. This is useful for platform where it's common practice to deploy programs
# together with their dependencies, like Windows.
function(km_install_target TARGET)
	# Get a proper sub-module name.
	# Try with the following, in order: export name, project label, target name.
	get_target_property(MODULE_NAME "${TARGET}" EXPORT_NAME)
	if(NOT MODULE_NAME)
		get_target_property(MODULE_NAME "${TARGET}" PROJECT_LABEL)
		if(NOT MODULE_NAME)
			set(MODULE_NAME "${TARGET}")
		endif()
	endif()

	# Some systems (e.g. Cygwin) don't support RUNTIME_DEPENDENCY_SET in the install() command, so we need to leave that out.
	# This is also true if we're cross-compiling from a system that doesn't support it (e.g. Cygwin -> Windows).
	set(SYSTEMS_SUPPORTING_INSTALL_RUNTIME_DEPENDENCIES "Windows" "Darwin" "Linux")
	if(NOT CMAKE_CROSSCOMPILING AND CMAKE_HOST_SYSTEM_NAME IN_LIST SYSTEMS_SUPPORTING_INSTALL_RUNTIME_DEPENDENCIES)
		set(SHOULD_INSTALL_RUNTIME_DEPENDENCIES TRUE)
	else()
		set(SHOULD_INSTALL_RUNTIME_DEPENDENCIES FALSE)
		message(STATUS "Runtime dependencies won't be installed because the current host/target platform combination doesn't support it.")
	endif()

	if(SHOULD_INSTALL_RUNTIME_DEPENDENCIES)
		install(
			TARGETS "${TARGET}"
			EXPORT "${PROJECT_NAME}.${MODULE_NAME}"
			RUNTIME_DEPENDENCY_SET "${PROJECT_NAME}.${MODULE_NAME}"
			ARCHIVE
				COMPONENT "Development"
			LIBRARY
				COMPONENT "Runtime"
			RUNTIME
				COMPONENT "Runtime"
		)
	else()
		install(
			TARGETS "${TARGET}"
			EXPORT "${PROJECT_NAME}.${MODULE_NAME}"
			ARCHIVE
				COMPONENT "Development"
			LIBRARY
				COMPONENT "Runtime"
			RUNTIME
				COMPONENT "Runtime"
		)
	endif()

	# Added public headers path to the interface include directories.
	get_target_property(
		INSTALL_INTERFACE_INCLUDE_PATH
		"${TARGET}"
		KM_INSTALL_INTERFACE_INCLUDE_PATH
	)
	if(NOT INSTALL_INTERFACE_INCLUDE_PATH)
		set(INSTALL_INTERFACE_INCLUDE_PATH "${CMAKE_INSTALL_INCLUDEDIR}")
		set_target_properties(
			"${TARGET}" PROPERTIES
			KM_INSTALL_INTERFACE_INCLUDE_PATH "${INSTALL_INTERFACE_INCLUDE_PATH}"
		)
		target_include_directories("${TARGET}" INTERFACE "$<INSTALL_INTERFACE:${INSTALL_INTERFACE_INCLUDE_PATH}>")
		message(STATUS "Public header files will be installed into '[INSTALL_PREFIX]/${INSTALL_INTERFACE_INCLUDE_PATH}' (if available).")

		# Process all the public headers already specified.
		# We cannot use install(TARGETS ... PUBLIC_HEADER ...) because this command will install all the public
		# headers in the same directory, flattening the structure. We're going to install each include file with
		# a separate command, allowing to install each file in an arbitrary directory (renaming files is not supported).
		# To track the public headers, we use a separate, custom property called KM_PUBLIC_HEADERS.
		get_target_property(
			PUBLIC_HEADERS
			"${TARGET}"
			KM_PUBLIC_HEADERS
		)
		if(PUBLIC_HEADERS)
			foreach(HEADER_FILE IN LISTS PUBLIC_HEADERS)
				_km_bootstrap_install_interface_file("${TARGET}" "${HEADER_FILE}")
			endforeach()
		endif()
	endif()

	if(ARGC LESS_EQUAL 1 OR NOT ARGV1 STREQUAL "NO_EXPORT")
		message(STATUS "Config file exported for '${TARGET}'.")
		message(DEBUG "The file will be installed as '${PROJECT_NAME}.${MODULE_NAME}-config.cmake'.")
		install(
			EXPORT "${PROJECT_NAME}.${MODULE_NAME}"
			DESTINATION "${KM_CMAKE_INSTALL_PREFIX}"
			NAMESPACE "${KM_EXPORT_NAMESPACE}"
			FILE "${PROJECT_NAME}.${MODULE_NAME}-config.cmake"
		)
	endif()

	# If we've been included as external dependency then create an alias target named after the export name.
	# This allows dependent projects to refer to the targets exported by this one through their public name.
	# In case this is not the main project, their name must differ. Obviously, this won't work if two different
	# project have identical names, but it should be avoided in the first place.
	if(NOT "${PROJECT_NAME}" STREQUAL "${CMAKE_PROJECT_NAME}")
		# Get the full export name for TARGET, including the namespace.
		get_target_property(EXPORT_NAME "${TARGET}" EXPORT_NAME)
		if(NOT EXPORT_NAME)
			set(EXPORT_NAME "${TARGET}")
		endif()
		set(EXPORT_NAME "${KM_EXPORT_NAMESPACE}${EXPORT_NAME}")
		message(STATUS "Exporting alias target '${EXPORT_NAME}' that points to build target '${TARGET}'.")

		get_target_property(TARGET_TYPE "${TARGET}" TYPE)
		if(TARGET_TYPE STREQUAL "EXECUTABLE")
			# Create an executable alias.
			add_executable("${EXPORT_NAME}" ALIAS "${TARGET}")
		else()
			# Create a library alias.
			add_library("${EXPORT_NAME}" ALIAS "${TARGET}")
		endif()
	endif()

	# Install runtime dependencies only if explicitly enabled.
	if(OPTION_INSTALL_DEPENDENCIES)
		message(STATUS "Installing dependencies for '${TARGET}'.")
		if(WIN32)
			# As of CMake 3.21, the command install(RUNTIME_DEPENDENCY_SET) doesn't stop the dependency
			# resolution process when reaching system libraries and also fails to resolve special
			# dependencies called API sets. API sets are special identifiers that are resolved by the
			# library loader at runtime (they aren't actual files, so that's why the resolution process
			# can't find them); Windows uses this feature to allow free reorganization of the
			# implementation of certail core API functions (e.g. they can be moved to different DLLs).
			# The former problem is solved by telling the resolution process to stop when encountering
			# DLLs found in the system directory (%WINDIR%); the latter is solved by filtering the
			# API sets identifiers through a regex.
			set(
				PER_TARGET_ENVIRONMENT_PARAMS
				PRE_EXCLUDE_REGEXES
					# CMake automatically converts the DLL name to lowercase, for easy matching.
					"^api-ms-"
					"^ext-ms-"
					"^devicelockhelpers\\.dll$"
					"^emclient\\.dll$"
					"^hvsifiletrust\\.dll$"
					"^ieshims\\.dll$"
				POST_EXCLUDE_REGEXES
					# However, it doesn't do the same for the rest of the path, so in this case we need to.
					# construct a regex that does a case-insensitive match.
					# We're using an hard-coded path to the Windows directory, which makes things simpler but
					# isn't really nice. To solve this issue, we would need to generate the regex from the value
					# of the environment variable WINDIR, but I don't think it's worth doing it for 2 reasons:
					# - The code to generate the regex is very tedious;
					# - It's very uncommon for %WINDIR% to have a value other than "C:\Windows".
					"^[Cc]:[\\/][Ww][Ii][Nn][Dd][Oo][Ww][Ss][\\/]"
			)
		endif()

		if(SHOULD_INSTALL_RUNTIME_DEPENDENCIES)
			install(
				RUNTIME_DEPENDENCY_SET "${PROJECT_NAME}.${MODULE_NAME}"
				${PER_TARGET_ENVIRONMENT_PARAMS}
				LIBRARY
					COMPONENT "Runtime"
				RUNTIME
					COMPONENT "Runtime"
			)
		endif()
	endif()
endfunction()

# This function helps deploying Qt libraries used by TARGET. This function is specifically for Qt 5.
# Deployment of Qt libraries is more complex than the dependency-based approach used by
# km_install_target(), as Qt requires plugins which cannot be found that way since they are
# loaded at runtime by the Qt framework.
# This function adds a custom post-build step to TARGET to deploy the libraries in the target's
# runtime directory, and an install step that does a similar thing, but deploys them into the
# installation directory. It makes use of utilities provided by Qt (windeployqt on Windows).
# This function currently supports only Windows targets, and it does nothing on other platforms.
function(km_deploy_qt5_for_target TARGET)
	# All the utilities are in the same path as qmake; we get that path through the Qt5::qmake import
	# target.
	if (NOT TARGET Qt5::qmake)
		message(FATAL_ERROR "Cannot find target Qt5::qmake. The Qt5 framework might not have been imported yet.")
		return()
	endif()
	get_target_property(QMAKE_IMPORTED_LOCATION Qt5::qmake IMPORTED_LOCATION)
	get_filename_component(QT_DIR "${QMAKE_IMPORTED_LOCATION}" DIRECTORY)

	# Only Windows is currently supported.
	if (WIN32)
		find_program(WINDEPLOYQT_COMMAND windeployqt HINTS "${QT_DIR}" REQUIRED)
		set(
			WINDEPLOYQT_COMMON_OPTIONS
			--verbose 1
			--no-quick-import
			--no-system-d3d-compiler
			--no-compiler-runtime
			--no-webkit2
			--no-angle
			--no-translations
		)

		# Custom post-build step. It allows to run the target without explicitly adding the path to the Qt
		# libraries to the PATH environment variable.
		message(STATUS "Qt libraries will be deployed into output directory for '${TARGET}'.")
		add_custom_command(
			TARGET "${TARGET}"
			POST_BUILD
			COMMAND "${CMAKE_COMMAND}" -E
				env PATH="${QT_DIR}"
				"${WINDEPLOYQT_COMMAND}"
					${WINDEPLOYQT_COMMON_OPTIONS}
					"$<$<CONFIG:Debug>:--pdb>" # Deploy PDBs for debug builds.
					"$<TARGET_FILE:${TARGET}>"
			COMMENT "Deploying Qt5 runtime into target output directory."
		)

		# Custom install step (only if installing dependencies is enabled). It deploys the Qt libraries into
		# the install location.
		if (OPTION_INSTALL_DEPENDENCIES)
			# We need to invoke windeployqt also when installing. To do so, we use a custom installation code step.
			message(STATUS "Qt libraries will be deployed into install directory for '${TARGET}'.")
			install(CODE "
				# Build the install path where the Qt framework files will be deployed.
				# We can't use the value of CMAKE_INSTALL_FULL_BINDIR because the destination can be relocated
				# when the install command is invoked. We must build it using the value of CMAKE_INSTALL_PREFIX at
				# install time.
				set(INSTALL_FULL_BINDIR \"${CMAKE_INSTALL_BINDIR}\")
				cmake_path(
					ABSOLUTE_PATH INSTALL_FULL_BINDIR
					BASE_DIRECTORY \"\${CMAKE_INSTALL_PREFIX}\"
					NORMALIZE
					OUTPUT_VARIABLE INSTALL_FULL_BINDIR
				)
				# Deploy Qt framework files through windeployqt.
				message(STATUS \"Deploying Qt framework files via windeployqt to install path '\${INSTALL_FULL_BINDIR}'.\")
				execute_process(
					COMMAND \"\${CMAKE_COMMAND}\" -E
						env PATH=\"${QT_DIR}\"
						\"${WINDEPLOYQT_COMMAND}\"
							${WINDEPLOYQT_COMMON_OPTIONS}
							# The install directory is different than the build directory.
							# We still use the target file in the build directory because we can be sure that it exists when we
							# run the command.
							--dir \"\${INSTALL_FULL_BINDIR}\"
							\"$<TARGET_FILE:${TARGET}>\"
					COMMAND_ERROR_IS_FATAL ANY
				)
			" COMPONENT "Runtime")
		endif()
	endif()
endfunction()
