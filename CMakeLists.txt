cmake_minimum_required(VERSION 3.20)
project(ddl LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)
# 单配置生成器没指定构建类型时默认 Release，避免手搓出 Debug 版
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

include_directories(
  ${PROJECT_SOURCE_DIR}/include
  ${PROJECT_SOURCE_DIR}/third_party
)

set(HTML_SOURCE ${PROJECT_SOURCE_DIR}/web/index.html)
set(HTML_GEN_H ${CMAKE_BINARY_DIR}/html_res.h)

find_program(XXD_EXECUTABLE xxd)
if(NOT XXD_EXECUTABLE)
  message(FATAL_ERROR "xxd not found. Please install xxd.")
endif()

add_custom_command(
  OUTPUT ${HTML_GEN_H}
  MAIN_DEPENDENCY ${HTML_SOURCE}
  COMMAND ${XXD_EXECUTABLE} -i index.html ${HTML_GEN_H}
  COMMENT "Generating html_res.h from index.html"
  VERBATIM
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/web
)

set_source_files_properties(${HTML_GEN_H} PROPERTIES GENERATED ON)
add_custom_target(gen_html_res DEPENDS ${HTML_GEN_H})



add_executable(ddl 
  src/main.cpp 
  src/ddlManager.cpp 
  src/FileManager.cpp
  src/util.cpp
  src/InteractionManager.cpp 
  src/Migration.cpp 
  src/WebServer.cpp
)

target_include_directories(ddl PRIVATE ${CMAKE_BINARY_DIR})
add_dependencies(ddl gen_html_res)

target_link_libraries(ddl PRIVATE Threads::Threads)

if(MSVC)
  # -Wall/-Wextra 是 GCC/Clang 写法，msvc 会当成 /Wall 和一个不认识的 /Wextra
  target_compile_options(ddl PRIVATE /W4 /utf8)
  target_compile_definitions(ddl PRIVATE NOMINMAX _CRT_SECURE_NO_WARNINGS)
  # 静态 CRT：产物不再依赖 VC++ Redistributable（VCRUNTIME140.dll 等）
  set_property(TARGET ddl PROPERTY MSVC_RUNTIME_LIBRARY
    "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
  target_compile_options(ddl PRIVATE -Wall -Wextra)
  if(MINGW)
    target_compile_definitions(ddl PRIVATE
      _WIN32_WINNT=0x0A00
      WINVER=0x0A00
    )
    # 把 libstdc++ / libgcc / winpthread 静态链进去，exe 拷到别的机器上直接能跑
    target_link_options(ddl PRIVATE -static -static-libgcc -static-libstdc++)
    target_link_libraries(ddl PRIVATE ws2_32)
  endif()
endif()