cmake_minimum_required(VERSION 4.5 FATAL_ERROR)

set(CMAKE_CXX_MODULE_STD ON)

project(periapsis
	VERSION 0.1.0
	DESCRIPTION "A supplementary C++ standard library collection"
	LANGUAGES CXX
)

option(BUILD_TESTING "Build the tests verifying GTest functionality" ON)

# Provide a namespaced alias
add_library(periapsis STATIC)
add_library(synodic::periapsis ALIAS periapsis)

set(PERIAPSIS_INSTRUMENTATION "AUTO" CACHE STRING "Instrumentation policy: AUTO, ON, or OFF")
set_property(CACHE PERIAPSIS_INSTRUMENTATION PROPERTY STRINGS AUTO ON OFF)
if(PERIAPSIS_INSTRUMENTATION STREQUAL "AUTO")
	if(CMAKE_CONFIGURATION_TYPES)
		message(FATAL_ERROR "Set PERIAPSIS_INSTRUMENTATION to ON or OFF for a multi-config build.")
	elseif(CMAKE_BUILD_TYPE MATCHES "^(Debug|Development)$")
		set(PERIAPSIS_INSTRUMENTATION_VALUE true)
	else()
		set(PERIAPSIS_INSTRUMENTATION_VALUE false)
	endif()
elseif(PERIAPSIS_INSTRUMENTATION STREQUAL "ON")
	set(PERIAPSIS_INSTRUMENTATION_VALUE true)
elseif(PERIAPSIS_INSTRUMENTATION STREQUAL "OFF")
	set(PERIAPSIS_INSTRUMENTATION_VALUE false)
else()
	message(FATAL_ERROR "PERIAPSIS_INSTRUMENTATION must be AUTO, ON, or OFF.")
endif()

configure_file(src/instrumentation.ixx.in instrumentation.ixx @ONLY)
add_library(instrumentation STATIC)
add_library(synodic::instrumentation ALIAS instrumentation)
target_compile_features(instrumentation PUBLIC cxx_std_23)
target_sources(instrumentation PUBLIC FILE_SET CXX_MODULES BASE_DIRS "${CMAKE_CURRENT_BINARY_DIR}" FILES
	"${CMAKE_CURRENT_BINARY_DIR}/instrumentation.ixx"
)
set_property(TARGET instrumentation PROPERTY INTERFACE_INSTRUMENTATION_POLICY "${PERIAPSIS_INSTRUMENTATION_VALUE}")
set_property(TARGET instrumentation APPEND PROPERTY COMPATIBLE_INTERFACE_STRING INSTRUMENTATION_POLICY)

set_target_properties(periapsis
	PROPERTIES
	LINKER_LANGUAGE CXX
	CXX_STANDARD 23
	CXX_STANDARD_REQUIRED ON
	CXX_EXTENSIONS NO
)

target_compile_features(periapsis PUBLIC cxx_std_23)

# Link dependencies
target_link_libraries(periapsis PUBLIC synodic::instrumentation)

add_subdirectory(
	src
)

# NOTE: For IDE setups that do not use CMake directly, we setup all IDE directories to mimic
# their system directory structure. See https://gitlab.kitware.com/cmake/cmake/-/issues/25992
file(GLOB_RECURSE file_list ${CMAKE_CURRENT_SOURCE_DIR}/src/*)

# Must be called from the target definition directory. Only matched against 'target_sources'
# files (No nested CMakeList.txt, docs, etc).
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/src FILES ${file_list})

if(BUILD_TESTING AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests)
	# Do not include CTest because it adds targets and integrations we do not want to support
	enable_testing()

	find_package(GTest REQUIRED)
	find_package(benchmark REQUIRED)
	find_package(honesty CONFIG REQUIRED)
	include(GoogleTest)

	add_subdirectory(
		tests
	)
endif()

# Installation
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Generate package config files
write_basic_package_version_file(
	periapsisConfigVersion.cmake
	VERSION ${PROJECT_VERSION}
	COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
	tool/cmake/periapsisConfig.cmake.in
	periapsisConfig.cmake
	INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/periapsis
)

install(TARGETS periapsis instrumentation
	EXPORT periapsisTargets
	ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
	LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
	RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}

	FILE_SET CXX_MODULES DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/periapsis
)

# Create empty include directory to satisfy CMake's exported target requirements
# (module-only library with no headers, but CMake expects the directory to exist)
install(DIRECTORY DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

# Export and package configuration
install(EXPORT periapsisTargets
	FILE periapsisTargets.cmake
	NAMESPACE synodic::
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/periapsis
	CXX_MODULES_DIRECTORY cxx-modules
)

install(
	FILES
	${CMAKE_CURRENT_BINARY_DIR}/periapsisConfig.cmake
	${CMAKE_CURRENT_BINARY_DIR}/periapsisConfigVersion.cmake
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/periapsis
)

# Build-tree package for local-source (editable) consumers. It mirrors the installed
# lib/cmake/periapsis layout, so a local checkout resolves through the same path as the package.
set(periapsis_BUILD_PACKAGE_DIR ${CMAKE_CURRENT_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR}/cmake/periapsis)

export(EXPORT periapsisTargets
	FILE ${periapsis_BUILD_PACKAGE_DIR}/periapsisTargets.cmake
	NAMESPACE synodic::
	CXX_MODULES_DIRECTORY cxx-modules
)

configure_file(${CMAKE_CURRENT_BINARY_DIR}/periapsisConfig.cmake ${periapsis_BUILD_PACKAGE_DIR}/periapsisConfig.cmake COPYONLY)
configure_file(${CMAKE_CURRENT_BINARY_DIR}/periapsisConfigVersion.cmake ${periapsis_BUILD_PACKAGE_DIR}/periapsisConfigVersion.cmake COPYONLY)
