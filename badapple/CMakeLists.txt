cmake_minimum_required(VERSION 3.15)
project(BadApple VERSION 1.0 LANGUAGES C ASM)
include(${CMAKE_CURRENT_SOURCE_DIR}/../lib/cg100.cmake)

cg100_addin(TARGET badapple FILE "BadApple.g3a" NAME "BadApple"
  ICON_UNS assets/icon-uns.png ICON_SEL assets/icon-sel.png
  SOURCES src/main.c src/codec.c src/stream.c)
