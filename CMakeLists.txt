# CMakeList.txt : CMake project for url-router, include source and define
# project specific logic here.
#
cmake_minimum_required (VERSION 3.10)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("url-router")

# Add subdirectory for sources
add_subdirectory(src)

# Put runtime outputs in a common bin directory (set on target in src/CMakeLists)

# --- Third-party libraries ---
# Remove external fetch to avoid network issues; config.cpp will not depend on nlohmann_json

# --- Tests (GoogleTest) ---
enable_testing()

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/release-1.12.1.zip
)
# For Windows: prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

# Add tests
add_executable(tests_run tests/test_launch.cpp)
target_link_libraries(tests_run PRIVATE gtest_main)
if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET tests_run PROPERTY CXX_STANDARD 20)
endif()

# Ensure main executable is built before tests so tests can invoke it
add_dependencies(tests_run url-router)

# Put test binary in same directory as main executable
set_target_properties(tests_run PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Provide test with the path to the tested executable
# Note: on Windows target file is url-router.exe
target_compile_definitions(tests_run PRIVATE TEST_BINARY_PATH="${CMAKE_BINARY_DIR}/bin/url-router.exe")

# Register test with CTest using target file generator expression
add_test(NAME launch_dryrun_test COMMAND $<TARGET_FILE:tests_run>)

# Copy config.sample.json into each build root so runtime can locate it via relative paths
# This ensures both 'build' and other out-of-source build trees get the config file copied
add_custom_command(TARGET tests_run POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/src/config.sample.json"
            "${CMAKE_BINARY_DIR}/config.sample.json"
)

# TODO: Add install targets if needed.
