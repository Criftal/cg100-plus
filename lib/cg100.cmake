# Shared build rules for fx-CG100 add-ins. In an add-in's CMakeLists.txt:
#
#   cmake_minimum_required(VERSION 3.15)
#   project(MyAddin VERSION 1.0 LANGUAGES C ASM)
#   include(${CMAKE_CURRENT_SOURCE_DIR}/../lib/cg100.cmake)
#   cg100_addin(TARGET myaddin FILE "MyAddin.g3a" NAME "MyAddin"
#     ICON_UNS assets/icon-uns.png ICON_SEL assets/icon-sel.png
#     SOURCES src/main.c
#     ASSETS assets/ship.png)          # optional, see assets/fxconv-metadata.txt

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.11 REQUIRED)

# Stock gint has no OS 02.20 table: require the CG100 fork.
file(STRINGS "${GINT_CONFIG_PATH}" CG_HAS_FORK REGEX "^#define GINT_CG100_OS_COMPAT 1$")
if(NOT CG_HAS_FORK)
  message(FATAL_ERROR "Needs the CG100 gint fork: run tools/build-toolchain.sh sim gint in ~/dev/cgdoom-cg100")
endif()

set(CG_LIB_DIR "${CMAKE_CURRENT_LIST_DIR}")

# Fonts: each is a folder of grid PNGs made by tools/mkfont.py.
set(CG_FONT_OBJECTS "")
function(cg_font name grid height)
  set(out "${CMAKE_CURRENT_BINARY_DIR}/${name}.o")
  file(GLOB blocks "${CG_LIB_DIR}/fonts/${name}/*.png")
  add_custom_command(OUTPUT "${out}"
    COMMAND fxconv -f "${CG_LIB_DIR}/fonts/${name}" -o "${out}" --cg --toolchain=sh-elf
            name:${name} charset:unicode grid.size:${grid} height:${height}
            proportional:true char-spacing:0
    DEPENDS ${blocks}
    COMMENT "Font ${name}")
  set(CG_FONT_OBJECTS ${CG_FONT_OBJECTS} "${out}" PARENT_SCOPE)
endfunction()
cg_font(font_s    11x13 13)
cg_font(font_m    14x17 17)
cg_font(font_l    25x23 23)
cg_font(font_mono 13x14 14)

function(cg100_addin)
  cmake_parse_arguments(A "GIAC" "TARGET;FILE;NAME;ICON_UNS;ICON_SEL" "SOURCES;ASSETS" ${ARGN})
  file(GLOB CG_LIB_SOURCES CONFIGURE_DEPENDS "${CG_LIB_DIR}/*.c" "${CG_LIB_DIR}/tlb/*.c" "${CG_LIB_DIR}/tlb/*.S")
  if(A_ASSETS)
    fxconv_declare_assets(${A_ASSETS} WITH_METADATA)
  endif()
  add_executable(${A_TARGET} ${A_SOURCES} ${A_ASSETS} ${CG_LIB_SOURCES} ${CG_FONT_OBJECTS})
  # RIG1: build-cg/cg_build.h (written by build.sh: the build id remote.c answers "ver" with)
  target_include_directories(${A_TARGET} PRIVATE "${CG_LIB_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
  target_compile_options(${A_TARGET} PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11>
    -Os -Wall -Wextra -ffunction-sections -fdata-sections)
  target_link_options(${A_TARGET} PRIVATE -Wl,--gc-sections
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${A_TARGET}.map")
  # GIAC1: CG_GIAC (environment): khicas-cg100's build/<variant>/giaccore (make core there): giac's
  # CAS core and its C interface (giac_cg.h), linked into an add-in that says GIAC (cgos, giactest).
  # Such a build is GPL-3.0-or-later as a whole, since giac is (REPORT-khicas1.md 1.1); without
  # CG_GIAC nothing changes (CG_GIAC is 0, giac_cg_*() are not called). giac makes the image larger
  # than 2 MiB: CG_ROM_MIB defaults to 8 then, and over 3.4 MiB the add-in runs from flash.
  set(giac "$ENV{CG_GIAC}")
  set(rom "$ENV{CG_ROM_MIB}")
  if(A_GIAC AND giac)
    if(NOT EXISTS "${giac}/libgiaccore.a")
      message(FATAL_ERROR "CG_GIAC=${giac}: no libgiaccore.a (make core in khicas-cg100)")
    endif()
    target_compile_definitions(${A_TARGET} PRIVATE CG_GIAC=1)
    target_include_directories(${A_TARGET} PRIVATE "${giac}")
    target_link_libraries(${A_TARGET} -Wl,--start-group "${giac}/libgiaccore.a" "${giac}/libustl.a"
      "${giac}/libtommath.a" "${giac}/libsupc++.a" -Wl,--end-group)
    if(NOT rom)
      set(rom 8)
    endif()
  endif()
  target_link_libraries(${A_TARGET} Gint::Gint)
  # FLASH1: CG_ROM_MIB (environment, default 2): the add-in's rom region in MiB. gint's fxcg50.ld
  # gives 2 MiB; a copy with more is used instead. Over 3.4 MiB of image the Casio Unlocked loader
  # runs the add-in from flash (cu-loader flash1), which needs gint-cu with GINT_CU_FLASH.
  if(rom AND rom GREATER 2)
    execute_process(COMMAND fxsdk path sysroot OUTPUT_VARIABLE sysroot OUTPUT_STRIP_TRAILING_WHITESPACE)
    file(READ "${sysroot}/sh3eb-elf/lib/fxcg50.ld" ld)
    string(REPLACE "o = 0x00300000, l = 2M" "o = 0x00300000, l = ${rom}M" ld "${ld}")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/rom.ld" "${ld}")
    set_target_properties(Gint::Gint PROPERTIES INTERFACE_LINK_OPTIONS "-T;${CMAKE_CURRENT_BINARY_DIR}/rom.ld")
  endif()
  # FLASH1 (tests only): CG_PAD_KIB (environment): that many KiB of known words in the image
  # (bigtest/gen.py), never read, to try flash mode with a real add-in before giac is in it
  set(pad "$ENV{CG_PAD_KIB}")
  if(pad)
    set(bin "${CMAKE_CURRENT_BINARY_DIR}/cg_pad.bin")
    add_custom_command(OUTPUT "${bin}" COMMAND python3 "${CG_LIB_DIR}/../bigtest/gen.py" "${bin}" ${pad}
      COMMENT "cg_pad.bin: ${pad} KiB")
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/cg_pad.S"
      "    .section .rodata.cg_pad\n    .balign 4\n    .global _cg_pad\n_cg_pad:\n    .incbin \"cg_pad.bin\"\n")
    set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/cg_pad.S" PROPERTIES OBJECT_DEPENDS "${bin}"
      COMPILE_OPTIONS "-Wa,-I${CMAKE_CURRENT_BINARY_DIR}")
    target_sources(${A_TARGET} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/cg_pad.S")
    target_link_options(${A_TARGET} PRIVATE -Wl,--undefined=_cg_pad)
  endif()
  generate_g3a(TARGET ${A_TARGET} OUTPUT "${A_FILE}" NAME "${A_NAME}"
    ICONS ${A_ICON_UNS} ${A_ICON_SEL})
endfunction()
