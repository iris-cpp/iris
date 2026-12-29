# SPDX-License-Identifier: MIT

# -----------------------------------------------------------------
# Setup the basic targets


# For internal common settings

# For Iris-specific tests
add_library(iris_cxx_test INTERFACE)
set_target_properties(iris_cxx_test PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(iris_cxx_test INTERFACE iris_cxx_abi)

# For external libraries. Excludes strict warning, etc.
add_library(iris_cxx_test_external INTERFACE)
set_target_properties(iris_cxx_test_external PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(iris_cxx_test_external INTERFACE iris_cxx_abi)

if(MSVC)
    target_compile_options(
        iris_cxx_test_external
        INTERFACE /analyze-
    )
endif()

#
# TODO: separate sanitizer and non-sanitizer versions
#
option(IRIS_TEST_USE_SANITIZER "Enable ASan/UBSan" ON)
if(${IRIS_TEST_USE_SANITIZER})
    target_link_libraries(iris_cxx_test INTERFACE iris_cxx_sanitizer)
    target_link_libraries(iris_cxx_test_external INTERFACE iris_cxx_sanitizer)
endif()


# -----------------------------------------------------------------
# Catch2

# https://github.com/catchorg/Catch2/blob/devel/docs/configuration.md
set(CATCH_CONFIG_FAST_COMPILE ON)
set(CATCH_CONFIG_NO_USE_BUILTIN_CONSTANT_P ON)
set(CATCH_CONFIG_DISABLE_EXCEPTIONS ON) # disable default `catch(...)` to enable debugger
set(CATCH_CONFIG_COUNTER OFF)

include(FetchContent)
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2
    GIT_TAG v3.15.3
    GIT_SHALLOW ON
)
FetchContent_MakeAvailable(Catch2)

set_target_properties(Catch2 PROPERTIES CXX_EXTENSIONS OFF)
set_target_properties(Catch2 Catch2WithMain PROPERTIES FOLDER "_deps")

target_compile_definitions(
    Catch2 PUBLIC
    DO_NOT_USE_WMAIN
    CATCH_CONFIG_NO_COUNTER=1
)

if(MSVC)
    target_compile_options(Catch2 PRIVATE /wd6054)
endif()

target_link_libraries(Catch2 PRIVATE iris_cxx_test_external)
target_link_libraries(Catch2WithMain PRIVATE iris_cxx_test_external)

target_link_libraries(iris_cxx_test INTERFACE Catch2::Catch2)

# -----------------------------------------------------------------
# Common CMake utilities for testing

function(iris_define_test_headers test_name)
    target_sources(${test_name}_test PRIVATE FILE_SET HEADERS FILES ${ARGN})
endfunction()

function(_iris_define_test_impl test_name libs)
    get_property(IRIS_ROOT GLOBAL PROPERTY IRIS_ROOT)
    if(NOT DEFINED IRIS_ROOT OR IRIS_ROOT STREQUAL "")
        message(FATAL_ERROR "IRIS_ROOT is not defined")
    endif()

    target_include_directories(${test_name}_test PRIVATE ${CMAKE_CURRENT_LIST_DIR})
    target_link_libraries(${test_name}_test PRIVATE Iris::Iris iris_cxx_test ${libs})
    set_target_properties(${test_name}_test PROPERTIES CXX_EXTENSIONS OFF)

    if(MSVC)
        # Prevent "Warning: Conflicting <Type> entries detected" error
        set_source_files_properties(
            "${IRIS_ROOT}/iris.natvis"
            TARGET_DIRECTORY ${test_name}_test
            PROPERTIES VS_SETTINGS "ExcludedFromBuild=true"
        )
    endif()


    set_tests_properties(
        ${test_name}_test PROPERTIES
        ENVIRONMENT "IRIS_ROOT=${IRIS_ROOT}"
    )
    if(MSVC)
        get_target_property(test_type ${test_name}_test TYPE)
        set(dll_dirs "")
        if(test_type STREQUAL "EXECUTABLE")
            set(dll_dirs "$<TARGET_RUNTIME_DLL_DIRS:${test_name}_test>")
        endif()

        set(
            VS_DEBUGGER_ENVIRONMENT_LIST
            "PATH=$<JOIN:${dll_dirs},$<SEMICOLON>>$<SEMICOLON>$(VC_ExecutablePath_x64)\;%PATH%"
            "ASAN_SYMBOLIZER_PATH=$(VC_ExecutablePath_x64)\\llvm-symbolizer.exe"
            "IRIS_ROOT=$<SHELL_PATH:${IRIS_ROOT}>"
        )
        list(JOIN VS_DEBUGGER_ENVIRONMENT_LIST "\n" VS_DEBUGGER_ENVIRONMENT)

        set_target_properties(
            ${test_name}_test PROPERTIES
            VS_DEBUGGER_ENVIRONMENT "${VS_DEBUGGER_ENVIRONMENT}"
        )

        get_property(IRIS_MSVC_ASAN_DIR GLOBAL PROPERTY IRIS_MSVC_ASAN_DIR)
        set(
            ENV_MODIFICATION
            "$<LIST:TRANSFORM,${dll_dirs},PREPEND,PATH=path_list_prepend:>"
            "PATH=path_list_append:${IRIS_MSVC_ASAN_DIR}"
        )
        set_tests_properties(
            ${test_name}_test PROPERTIES
            ENVIRONMENT_MODIFICATION "${ENV_MODIFICATION}"
        )
    endif()
endfunction()

function(_iris_define_executable_test test_name libs)
    add_executable(${test_name}_test ${ARGN})
    add_test(NAME ${test_name}_test COMMAND ${test_name}_test --colour-mode=ansi)
    _iris_define_test_impl(${test_name} ${libs})
endfunction()


# -----------------------------------------------------------------
# Public test adder functions

function(iris_define_test test_name)
    _iris_define_executable_test(${test_name} Catch2::Catch2WithMain ${ARGN})
endfunction()

function(iris_define_test_no_main test_name)
    _iris_define_executable_test(${test_name} Catch2::Catch2 ${ARGN})
endfunction()

function(iris_define_library_test library_type test_name srcs)
    add_library(${test_name}_test ${library_type} ${srcs})
    add_test(NAME ${test_name}_test COMMAND ${ARGN})
    _iris_define_test_impl(${test_name} Catch2::Catch2)
endfunction()

# -----------------------------------------------------------------
# Iris internal test targets

add_library(_iris_internal_test_base INTERFACE)
target_include_directories(_iris_internal_test_base INTERFACE ${CMAKE_CURRENT_LIST_DIR})
if(MSVC)
    target_sources(_iris_internal_test_base INTERFACE "${CMAKE_CURRENT_LIST_DIR}/cpp.hint")
endif()

# Must be an executable so that its compile flags (e.g. -fPIE) match the tests
add_executable(_iris_internal_test_pch ${CMAKE_CURRENT_LIST_DIR}/pch.cpp)
target_link_libraries(_iris_internal_test_pch PRIVATE Iris::Iris iris_cxx_test Catch2::Catch2WithMain _iris_internal_test_base)
target_precompile_headers(_iris_internal_test_pch PRIVATE ${CMAKE_CURRENT_LIST_DIR}/pch.hpp)
set_target_properties(_iris_internal_test_pch PROPERTIES CXX_EXTENSIONS OFF FOLDER "test")

function(iris_define_internal_test test_name)
    iris_define_test(iris_${test_name} ${ARGN})
    target_link_libraries(iris_${test_name}_test PRIVATE _iris_internal_test_base)
    target_precompile_headers(iris_${test_name}_test REUSE_FROM _iris_internal_test_pch)
    target_sources(iris_${test_name}_test PRIVATE FILE_SET HEADERS BASE_DIRS ${CMAKE_CURRENT_FUNCTION_LIST_DIR} FILES ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/iris_test.hpp)
    set_target_properties(iris_${test_name}_test PROPERTIES FOLDER "test/iris")
endfunction()

function(iris_define_internal_subdir_test subdir test_name)
    list(TRANSFORM ARGN PREPEND "${subdir}/")
    iris_define_internal_test(${subdir}_${test_name} ${ARGN})
    set_target_properties(iris_${subdir}_${test_name}_test PROPERTIES FOLDER "test/iris/${subdir}")
endfunction()

# -----------------------------------------------------------------
# Iris tests

if(PROJECT_IS_TOP_LEVEL)
    if(NOT DEFINED IRIS_CI_COMPONENT OR IRIS_CI_COMPONENT STREQUAL iris)
        set(
            IRIS_TEST_IRIS_TESTS
            core
            type_list
            type_traits
            functional
            narrowing
            ranges
            container_traits
            stdint
            enum
            indirect
            colorize_format
            preprocess
            string_algo
            interval
            interval_algo
            interval_set
            snippet
            alloy
            alloy_visit
            indexed_value
            run_length_sequence
            bitset
            math
            ratio
            chrono
            strong_index
            typed_index_vector
        )
        foreach(test_name IN LISTS IRIS_TEST_IRIS_TESTS)
            iris_define_internal_test(${test_name} ${test_name}.cpp)
        endforeach()

        if(EXISTS ${PROJECT_SOURCE_DIR}/modules/nlohmann_json/CMakeLists.txt)
            iris_define_internal_test(marshal marshal.cpp)
            target_link_libraries(iris_marshal_test PRIVATE Iris::Marshal)
        endif()

        set(
            IRIS_TEST_UNITS_TESTS
            concepts
            conversion_rules
            quantity
            ratio_quantity
            cross_family
            min_pref_max
        )
        foreach(test_name IN LISTS IRIS_TEST_UNITS_TESTS)
            iris_define_internal_subdir_test(units ${test_name} ${test_name}.cpp)
        endforeach()
        iris_define_test_headers(iris_units_conversion_rules units/quantity_test.hpp)
        iris_define_test_headers(iris_units_quantity units/quantity_test.hpp)
        iris_define_test_headers(iris_units_ratio_quantity units/quantity_test.hpp)
        iris_define_test_headers(iris_units_cross_family units/quantity_test.hpp)
        iris_define_test_headers(iris_units_min_pref_max units/quantity_test.hpp)

        set(
            IRIS_TEST_NGRAM_TESTS
            ngram
            search_2
            search_3
            search_4_dep
        )
        foreach(test_name IN LISTS IRIS_TEST_NGRAM_TESTS)
            iris_define_internal_subdir_test(ngram ${test_name} ${test_name}.cpp)
            iris_define_test_headers(iris_ngram_${test_name} ngram/ngram_test.hpp)
        endforeach()

        add_subdirectory(rvariant)
        add_subdirectory(unicode)
    endif()
endif()
