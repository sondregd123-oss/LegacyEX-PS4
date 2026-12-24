# CMake toolchain file for a PS4 homebrew build with the OpenOrbis toolchain.
#
#   cmake -S tools/pc -B build/ps4 -G Ninja -DCMAKE_TOOLCHAIN_FILE=tools/ps4/openorbis.cmake
#   cmake --build build/ps4
#
# Needs OO_PS4_TOOLCHAIN (the OpenOrbis root) and clang/lld 18. Set PS4_LLVM_BIN to the LLVM
# bin folder when clang is not on PATH.

set(CMAKE_SYSTEM_NAME FreeBSD)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(PC_PS4 ON CACHE BOOL "Build for the PS4 with OpenOrbis" FORCE)

if(NOT DEFINED ENV{OO_PS4_TOOLCHAIN})
    message(FATAL_ERROR "OO_PS4_TOOLCHAIN is not set; point it at the OpenOrbis PS4Toolchain folder")
endif()
file(TO_CMAKE_PATH "$ENV{OO_PS4_TOOLCHAIN}" OO_PS4_TOOLCHAIN)
set(OO_PS4_TOOLCHAIN "${OO_PS4_TOOLCHAIN}" CACHE PATH "OpenOrbis root" FORCE)

if(DEFINED ENV{PS4_LLVM_BIN})
    file(TO_CMAKE_PATH "$ENV{PS4_LLVM_BIN}" PS4_LLVM_BIN)
    set(PS4_LLVM_SUFFIX ".exe")
    if(NOT EXISTS "${PS4_LLVM_BIN}/clang.exe")
        set(PS4_LLVM_SUFFIX "")
    endif()
    set(CMAKE_C_COMPILER "${PS4_LLVM_BIN}/clang${PS4_LLVM_SUFFIX}")
    set(CMAKE_CXX_COMPILER "${PS4_LLVM_BIN}/clang++${PS4_LLVM_SUFFIX}")
    set(CMAKE_AR "${PS4_LLVM_BIN}/llvm-ar${PS4_LLVM_SUFFIX}" CACHE FILEPATH "" FORCE)
    set(CMAKE_RANLIB "${PS4_LLVM_BIN}/llvm-ranlib${PS4_LLVM_SUFFIX}" CACHE FILEPATH "" FORCE)
    set(PS4_LLD "${PS4_LLVM_BIN}/ld.lld${PS4_LLVM_SUFFIX}")
else()
    set(CMAKE_C_COMPILER clang)
    set(CMAKE_CXX_COMPILER clang++)
    set(PS4_LLD ld.lld)
endif()

set(PS4_TARGET x86_64-pc-freebsd12-elf)
set(CMAKE_C_COMPILER_TARGET ${PS4_TARGET})
set(CMAKE_CXX_COMPILER_TARGET ${PS4_TARGET})
# Compiler checks must not try to link: linking needs the OpenOrbis crt and link script below.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# btver2 is the PS4's Jaguar processor (AVX, BMI1, no FMA, so floating-point results stay the same).
set(PS4_COMMON_FLAGS "-march=btver2 -fPIC -funwind-tables -D_GNU_SOURCE -DPC_PS4 -isysroot \"${OO_PS4_TOOLCHAIN}\" -isystem \"${OO_PS4_TOOLCHAIN}/include\"")
set(CMAKE_C_FLAGS_INIT "${PS4_COMMON_FLAGS}")
# OpenOrbis' libc++ <cmath> does `using ::abs` without including stdlib.h first.
# _LIBCPP_DISABLE_EXTERN_TEMPLATE: the game uses a 2-byte wchar_t (-fshort-wchar) but OpenOrbis'
# libc++ was built with a 4-byte one, so std::wstring and the wide streams must be compiled into the
# game itself instead of linked from libc++'s prebuilt instantiations.
set(CMAKE_CXX_FLAGS_INIT "${PS4_COMMON_FLAGS} -D_LIBCPP_DISABLE_EXTERN_TEMPLATE -isystem \"${OO_PS4_TOOLCHAIN}/include/c++/v1\" -include stdlib.h")

# Link with ld.lld directly, as the OpenOrbis samples do: the clang driver's FreeBSD defaults
# (crt files, -lc paths) do not match the PS4.
set(PS4_SYSTEM_LIBS "-L\"${OO_PS4_TOOLCHAIN}/lib\" -lc -lkernel -lc++ -lc++abi -lm -lpthread -lSceNet -lSceNetCtl -lSceRandom -lSceVideoOut -lSceGnmDriver -lSceSystemService -lScePad -lSceUserService -lSceAudioOut -lSceSysmodule -lSceCommonDialog -lSceImeDialog \"${OO_PS4_TOOLCHAIN}/lib/crt1.o\"")
set(CMAKE_CXX_LINK_EXECUTABLE
    "\"${PS4_LLD}\" -m elf_x86_64 -pie --script \"${CMAKE_CURRENT_LIST_DIR}/link.x\" --eh-frame-hdr <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES> ${PS4_SYSTEM_LIBS}")
set(CMAKE_C_LINK_EXECUTABLE "${CMAKE_CXX_LINK_EXECUTABLE}")

# The game library has ~2,800 objects: pass object lists in response files so archiving and
# linking stay under the Windows command-line limit.
set(CMAKE_NINJA_FORCE_RESPONSE_FILE ON CACHE BOOL "" FORCE)

set(CMAKE_FIND_ROOT_PATH "${OO_PS4_TOOLCHAIN}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
