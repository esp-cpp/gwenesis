# The Genesis / Mega Drive core (gwenesis) as an emulator-SDK core: one file,
# genesis.core, that runs on any firmware with the SDK (esp-cpp/emu-sdk, 1.1:
# its sound unit runs in a task of its own on the other CPU). The port's own
# code (../port) serves both builds: sdk/include stands in for the firmware's
# headers it includes (BoxEmu, shared_memory, statistics, ESP-IDF's).
#
#   cmake -S sdk -B build-sdk -G Ninja -DEMU_SDK_DIR=<emu-sdk> \
#         -DCMAKE_TOOLCHAIN_FILE=<emu-sdk>/cmake/toolchain-<chip>.cmake
#   cmake --build build-sdk        # -> build-sdk/genesis.core
cmake_minimum_required(VERSION 3.20)
project(genesis-core C CXX ASM)

if(NOT EMU_SDK_DIR)
  message(FATAL_ERROR "-DEMU_SDK_DIR=<the emu-sdk checkout>")
endif()
include("${EMU_SDK_DIR}/cmake/emu_core.cmake")

set(G "${CMAKE_CURRENT_LIST_DIR}/..")
set(dirs src/bus src/cpus/M68K src/cpus/Z80 src/io src/savestate src/sound src/vdp)
set(core_sources)
foreach(d ${dirs})
  file(GLOB s "${G}/${d}/*.c" "${G}/${d}/*.cpp")
  list(APPEND core_sources ${s})
endforeach()
list(TRANSFORM dirs PREPEND "${G}/" OUTPUT_VARIABLE include_dirs)
execute_process(COMMAND git describe --always --dirty --tags WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
                OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

# per chip, as each board's firmware builds it (components/genesis/CMakeLists.txt):
# the box (S3) with the 68000 clock setting and its idle skip and ESP-IDF's
# default of no jump tables, the Tab5 (P4) with jump tables
if(EMU_SDK_TARGET STREQUAL "esp32s3")
  set(target_definitions M68K_OVERCLOCK_SHIFT=8 M68K_IDLE_SKIP)
  set(target_options -fno-jump-tables -fno-tree-switch-conversion)
else()
  set(target_definitions)
  set(target_options -fjump-tables -ftree-switch-conversion)
endif()

set(port_sources "${G}/port/genesis.cpp" "${G}/port/genesis_shared_memory.cpp" "${G}/port/z80_shared_memory.cpp")
emu_sdk_add_core(genesis
  VERSION "${version}"
  SOURCES ${core_sources} ${port_sources} "${CMAKE_CURRENT_LIST_DIR}/genesis_core.cpp"
          "${CMAKE_CURRENT_LIST_DIR}/platform.cpp"
  # internal RAM, as in the firmwares: the IRAM_ATTR functions (sdk/include's
  # esp_attr.h makes them the core's fast code) and the emulator's statics
  # (16 KB: the VDP's sprite caches and line tables, the CPUs' and sound
  # chips' state), which a firmware's .bss has in internal RAM
  FAST_DATA_SOURCES ${core_sources} ${port_sources}
  # (sdk/include first: its stand-ins shadow the firmware's headers)
  INCLUDE_DIRS "${CMAKE_CURRENT_LIST_DIR}/include" "${G}/port/include" "${G}/src" ${include_dirs}
  DEFINITIONS "GENESIS_CORE_VERSION=\"${version}\"" GWENESIS_AUDIO_ACCURATE=0 ${target_definitions}
  # (as the firmwares build it: components/genesis/CMakeLists.txt)
  # (-include stdint.h: the core's headers rely on ESP-IDF's to bring it)
  OPTIONS -Ofast ${target_options} -include stdint.h -Wno-unused-const-variable -Wno-unused-value
          -Wno-error=sizeof-pointer-memaccess -Wno-char-subscripts -Wno-attributes -Wno-implicit-fallthrough
          -Wno-unused-function -Wno-unused-variable -Wno-error=discarded-qualifiers
          -Wno-error=incompatible-pointer-types -Wno-error=int-conversion -Wno-error=implicit-function-declaration
          -Wno-error=stringop-overflow -Wno-error=array-bounds -Wno-error=maybe-uninitialized -Wno-error=address
          -Wno-error=misleading-indentation)
