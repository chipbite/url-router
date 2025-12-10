cmake_minimum_required(VERSION 3.10)

# Add executable target for url-router
add_executable(url-router
    url-router.cpp
    config.cpp
    config.h
    url-router.h
    config.sample.json
)

# Set C++ standard
target_compile_features(url-router PRIVATE cxx_std_20)

# Ensure headers in src are found
target_include_directories(url-router PRIVATE ${CMAKE_SOURCE_DIR}/src)

# Put runtime outputs in a common bin directory
set_target_properties(url-router PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Link libraries if any (none by default)
# target_link_libraries(url-router PRIVATE ...)
