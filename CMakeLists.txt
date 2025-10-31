cmake_minimum_required(VERSION 3.28)
project(Reef)

#find_package(vulkan REQUIRED)

#set(VULKAN_SDK "$ENV{VULKAN_SDK}")
#if(NOT VULKAN_SDK)
#    message(FATAL_ERROR "VULKAN_SDK environment variable not set.")
#endif()
#set(CMAKE_PREFIX_PATH "${VULKAN_SDK}/lib/cmake" ${CMAKE_PREFIX_PATH})

find_package(Vulkan REQUIRED)
find_package(glfw3 3.3 REQUIRED)

add_subdirectory(external/imgui)
add_subdirectory(external/ImNodeFlow)

set(CMAKE_CXX_STANDARD 23)

file(GLOB_RECURSE REEF_SOURCES src/*.cpp)
file(GLOB_RECURSE REEF_HEADERS src/*.h)

add_executable(Reef ${REEF_SOURCES} ${REEF_HEADERS})
target_include_directories(Reef PRIVATE src)

target_include_directories(Reef PRIVATE external/imgui/Include)
target_include_directories(Reef PRIVATE external/ImNodeFlow/include)

target_link_libraries(Reef PRIVATE imgui)
target_link_libraries(Reef PRIVATE ImNodeFlow)
target_link_libraries(Reef PRIVATE Vulkan::Vulkan)
target_link_libraries(Reef PRIVATE glfw)