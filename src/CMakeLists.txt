include(FetchContent)

set(YAML_CPP_BUILD_TESTS   OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_TOOLS   OFF CACHE BOOL "" FORCE)
set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS        OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS       OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES    OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL           OFF CACHE BOOL "" FORCE)

set(SHADER_SRC_DIR ${CMAKE_SOURCE_DIR}/src/shaders/compiled)
set(SHADER_INC_DIR ${CMAKE_SOURCE_DIR}/src/shaders/inc)

FetchContent_Declare(
  yaml-cpp
  GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
  GIT_TAG 0.8.0
  GIT_SHALLOW TRUE
  FIND_PACKAGE_ARGS 0.8 CONFIG
)

FetchContent_Declare(
  glfw3
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG 3.4
  GIT_SHALLOW TRUE
  FIND_PACKAGE_ARGS 3.4 CONFIG
)

FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG 1.0.1
  GIT_SHALLOW TRUE
  FIND_PACKAGE_ARGS 1.0.1 CONFIG
)

FetchContent_Declare(
  vulkan-headers
  GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers.git
  GIT_TAG v1.4.309
  GIT_SHALLOW TRUE
)

FetchContent_Declare(
  volk
  GIT_REPOSITORY https://github.com/zeux/volk.git
  GIT_TAG vulkan-sdk-1.4.309.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(yaml-cpp glfw3 glm vulkan-headers volk)
target_link_libraries(volk PUBLIC Vulkan::Headers)

find_package(OpenMP REQUIRED COMPONENTS CXX)
find_package(Threads REQUIRED)

add_library(nbody_options INTERFACE)

if (MSVC)
  set(OpenMP_RUNTIME_MSVC "experimental")
  target_compile_options(nbody_options INTERFACE
    /utf-8 /permissive- /Zc:__cplusplus /fp:fast /arch:AVX2)
  target_compile_definitions(nbody_options INTERFACE
    NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(nbody_options INTERFACE
    -ffast-math -march=native -mtune=native)

  target_compile_options(nbody_options INTERFACE
    $<$<CONFIG:Debug>:-O0>
    $<$<CONFIG:Release>:-O3 -ffast-math>
    $<$<CONFIG:RelWithDebInfo>:-O3>
    $<$<CONFIG:RelWithDebInfo>:-fno-omit-frame-pointer>)
endif()
target_compile_definitions(nbody_options INTERFACE $<$<CONFIG:Debug>:DEBUG>)

file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
  ${CMAKE_CURRENT_SOURCE_DIR}/*.h)
list(REMOVE_ITEM CORE_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)

add_library(nbody_core STATIC ${CORE_SOURCES})

file(GLOB_RECURSE SHADER_FILES CONFIGURE_DEPENDS ${SHADER_SRC_DIR}/*.spv)

set(SHADER_INCS "")
foreach(shader ${SHADER_FILES})
  get_filename_component(name ${shader} NAME)
  set(inc ${SHADER_INC_DIR}/${name}.inc)

  add_custom_command(
    OUTPUT ${inc}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADER_INC_DIR}
    COMMAND ${CMAKE_COMMAND}
      -DINPUT=${shader} -DOUTPUT=${inc}
      -P ${CMAKE_SOURCE_DIR}/cmake/embed.cmake
    DEPENDS ${shader} ${CMAKE_SOURCE_DIR}/cmake/embed.cmake
    COMMENT "Embedding ${name}"
    VERBATIM
  )

  list(APPEND SHADER_INCS ${inc})
endforeach()

add_custom_target(shader_incs DEPENDS ${SHADER_INCS})
add_dependencies(nbody_core shader_incs)

target_include_directories(
  nbody_core
  PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${SHADER_INC_DIR}
)

target_link_libraries(nbody_core PUBLIC
    nbody_options
    OpenMP::OpenMP_CXX
    Threads::Threads
    yaml-cpp::yaml-cpp
    Vulkan::Headers
    volk::volk
    glfw
    glm::glm
    ${CMAKE_DL_LIBS}
)

add_executable(nbody main.cpp)
target_link_libraries(nbody PRIVATE nbody_core)
if(NOT MSVC)
  target_link_options(nbody PRIVATE $<$<CONFIG:Release>:-s>)
endif()
