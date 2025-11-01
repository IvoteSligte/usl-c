cmake_minimum_required(VERSION 3.11)

# ensure LSPs know about what this file does
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "Enable compile_commands.json generation")

project(main LANGUAGES C)

# TODO: ensure GNU C 99+ is used (maybe 11+?)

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

add_executable(main
  src/main.c
  src/make_ast.c
  src/check.c
  src/error.c
  ${FLEX_Lexer_OUTPUTS}
  ${BISON_Parser_OUTPUTS}
)

target_include_directories(main PRIVATE
  ${CMAKE_SOURCE_DIR}/src
  ${CMAKE_SOURCE_DIR}/libs/hashmap
  ${CMAKE_CURRENT_BINARY_DIR}
)
