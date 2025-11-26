cmake_minimum_required(VERSION 3.11)

# ensure LSPs know about what this file does
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "Enable compile_commands.json generation")

project(main LANGUAGES C)

# TODO: ensure GNU C 99+ is used (maybe 11+?) and GCC

# --- dependencies ---

find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)

bison_target(Parser
  src/parser.y
  ${CMAKE_CURRENT_BINARY_DIR}/parser.c
  DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/parser.h
  COMPILE_FLAGS "-Wcounterexamples $<$<CONFIG:Debug>:--debug>"
)
flex_target(Lexer
  src/lexer.l
  ${CMAKE_CURRENT_BINARY_DIR}/lexer.c
  COMPILE_FLAGS $<$<CONFIG:Debug>:-d>
)

add_flex_bison_dependency(Lexer Parser)

# --- executable ---

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  message(STATUS "Debug mode enabled.")

  set(WARN_FLAGS "-Wall -Wextra -Wmissing-prototypes -Wstrict-prototypes")
  set(SANITIZE_FLAGS "-fsanitize=address,undefined")

  set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} ${SANITIZE_FLAGS} -Og -g")
  set(CMAKE_LINKER_FLAGS_DEBUG "${CMAKE_LINKER_FLAGS_DEBUG} ${SANITIZE_FLAGS} -Og -g")
endif()

add_executable(main
  src/main.c
  src/make_ast.c
  src/free_ast.c
  src/op.c
  src/error.c
  src/format.c
  src/glsl.c
  src/glsl/op.c
  src/glsl/gen.c
  src/glsl/translate.c
  src/glsl/free.c
  src/prim.c
  src/sltype.c
  src/check.c
  src/check/buffer.c
  src/check/constant.c
  src/check/env.c
  src/check/expr.c
  src/check/function.c
  src/check/import.c
  src/check/stmt.c
  src/check/struct.c
  src/check/type.c
  ${FLEX_Lexer_OUTPUTS}
  ${BISON_Parser_OUTPUTS}
)

target_include_directories(main PRIVATE
  ${CMAKE_SOURCE_DIR}/src
  ${CMAKE_SOURCE_DIR}/libs/hashmap
  ${CMAKE_CURRENT_BINARY_DIR}
)
