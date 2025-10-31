cmake_minimum_required(VERSION 3.11)

# ensure LSPs know about what this file does
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "Enable compile_commands.json generation")

project(main LANGUAGES C)

# --- dependencies ---

set(SRC_DIR ${CMAKE_SOURCE_DIR})

find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)

bison_target(Parser
  ${SRC_DIR}/parser.y
  ${CMAKE_CURRENT_BINARY_DIR}/parser.c
  DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/parser.h
  COMPILE_FLAGS "-Wcounterexamples $<$<CONFIG:Debug>:--debug>"
)
flex_target(Lexer
  ${SRC_DIR}/lexer.l
  ${CMAKE_CURRENT_BINARY_DIR}/lexer.c
  COMPILE_FLAGS $<$<CONFIG:Debug>:-d>
)

add_flex_bison_dependency(Lexer Parser)

# --- executable ---

add_executable(main
  main.c
  make_ast.c
  check.c
  error.c
  ${FLEX_Lexer_OUTPUTS}
  ${BISON_Parser_OUTPUTS}
)

target_include_directories(main PRIVATE
  ${SRC_DIR}
  ${CMAKE_CURRENT_BINARY_DIR}
)
