cmake_minimum_required(VERSION 3.15)
project(IVKProbe LANGUAGES C ASM)
include(GenerateHH3)
find_package(Gint 2.9 REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(IVK_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(GEN_C "${IVK_ROOT}/src/instructions_cpu.c")
set(GEN_S "${IVK_ROOT}/src/instructions_cpu.S")
add_custom_command(
    OUTPUT "${GEN_C}" "${GEN_S}"
    COMMAND "${Python3_EXECUTABLE}" "${IVK_ROOT}/scripts/instructions_generator.py"
    DEPENDS "${IVK_ROOT}/scripts/instructions_generator.py" "${IVK_ROOT}/src/instruction-cpu.def"
    COMMENT "Generate original IVK instruction trampolines"
    VERBATIM
)
add_executable(ivkprobe
    main.c
    "${GEN_C}"
    "${GEN_S}"
    "${IVK_ROOT}/src/ivk/_code.S"
    "${IVK_ROOT}/src/ivk/_data.S"
    "${IVK_ROOT}/src/ivk/prepare.S"
    "${IVK_ROOT}/src/ivk/exec.S"
)
target_include_directories(ivkprobe PRIVATE "${IVK_ROOT}/include" "${IVK_ROOT}/src")
target_compile_options(ivkprobe PRIVATE -Wall -Wextra -Os -g)
target_link_libraries(ivkprobe Gint::Gint)
generate_hh3(TARGET ivkprobe OUTPUT "IVKProbe.hh3")
