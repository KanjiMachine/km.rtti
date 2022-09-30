# Create a custom target that collects all the CMake script files that do not fit into any projects.
# This target is relevant only for IDEs, and it's meant as a way to make these files show up.
# It has no dependencies and no project depends on it, and building it has no effect.
add_custom_target(km_rtti_cmake_scripts)

set_target_properties(
	km_rtti_cmake_scripts PROPERTIES
	PROJECT_LABEL "CMake scripts"
)

km_target_sources(
	km_rtti_cmake_scripts
	"Common.cmake"
	"${PROJECT_NAME}-config.cmake.in"
)
