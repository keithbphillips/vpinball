cmake_minimum_required(VERSION 3.22.1)

project("openxr_init")

# Build the openxr_init native library
add_library(openxr_init SHARED openxr_init.cpp)

# Include OpenXR headers from vpinball third-party
target_include_directories(openxr_init PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../third-party/include
)

# Find and link the Android log library
find_library(log-lib log)
target_link_libraries(openxr_init ${log-lib})

# Import the pre-built OpenXR loader from jniLibs
add_library(openxr_loader SHARED IMPORTED)
set_target_properties(openxr_loader PROPERTIES
    IMPORTED_LOCATION ${CMAKE_CURRENT_SOURCE_DIR}/../jniLibs/${ANDROID_ABI}/libopenxr_loader.so
)

# Link OpenXR loader
target_link_libraries(openxr_init openxr_loader)
