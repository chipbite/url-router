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

# Ensure the sample config is copied to the runtime output directory next to the executable
add_custom_command(TARGET url-router POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/src/config.sample.json"
        "$<TARGET_FILE_DIR:url-router>/config.sample.json"
)
