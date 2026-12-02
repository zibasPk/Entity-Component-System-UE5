cmake_minimum_required(VERSION 3.23)

project(ECSCpp VERSION 0.1.0 LANGUAGES CXX)

option(ECS_BUILD_TESTS    "Build the ECS unit tests" ${PROJECT_IS_TOP_LEVEL})
option(ECS_BUILD_EXAMPLES "Build the ECS examples"   ${PROJECT_IS_TOP_LEVEL})
option(ECS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ${PROJECT_IS_TOP_LEVEL})

# ----------------------------------------------------------------- warnings --
# INTERFACE: compiles nothing, only carries the flags to the targets that link
# it. Every target of this project links it PRIVATE, so the templates in our
# headers are checked wherever they get instantiated, while code that merely
# consumes ecs does not inherit the flags.
add_library(ecs_warnings INTERFACE)

target_compile_options(ecs_warnings INTERFACE
    $<$<CXX_COMPILER_ID:MSVC>:/W4;/permissive->
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall;-Wextra;-Wpedantic;-Wshadow>
)

if(ECS_WARNINGS_AS_ERRORS)
    target_compile_options(ecs_warnings INTERFACE
        $<$<CXX_COMPILER_ID:MSVC>:/WX>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Werror>
    )
endif()

# ------------------------------------------------------------------ library --
add_library(ecs STATIC
    src/entity_manager.cpp
    src/sparse_set.cpp
    src/registry.cpp
    src/scheduler.cpp
    src/command_buffer.cpp
)

target_include_directories(ecs PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_compile_features(ecs PUBLIC cxx_std_20)

target_link_libraries(ecs PRIVATE ecs_warnings)


# ----------------------------------------------------------------- examples --
if(ECS_BUILD_EXAMPLES)
    add_executable(ecs_example examples/main.cpp)
    target_link_libraries(ecs_example PRIVATE ecs ecs_warnings)
endif()


# -------------------------------------------------------------------- tests --
if(ECS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
