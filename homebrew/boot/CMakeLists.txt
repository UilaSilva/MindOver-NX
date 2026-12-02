cmake_minimum_required(VERSION 3.25)
project(mindover_nx_boot LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(_MINDOVER_DEFAULT_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(MIND_ROOT "${_MINDOVER_DEFAULT_ROOT}" CACHE PATH "MindOver-NX local workspace root")
set(COTT_SDK "${MIND_ROOT}/references/cott-nx/sdk")
set(TP_ROOT "${MIND_ROOT}/references/MindOver-Recomp/thirdparty/rexglue-sdk/thirdparty")
set(MINDOVER_GAME_GENERATED_DIR "${MIND_ROOT}/private-game/generated/default" CACHE PATH
    "Private local output directory created by ReXGlue codegen")
set(GEN_DIR "${MINDOVER_GAME_GENERATED_DIR}")
set(MINDOVER_RECOMP_SRC "${MIND_ROOT}/references/MindOver-Recomp/src")
set(MINDOVER_NATIVE_OVERLAY "${CMAKE_CURRENT_SOURCE_DIR}/overlay/mindover-recomp")

# ReX function replacements are selected by the static linker. Player logic
# cannot be toggled safely by TOML after linking, so use explicit build profiles.
set(MINDOVER_V24_PROFILE "original-native" CACHE STRING
    "V24 profile: original-native, expanded-native, or original-emulated")
set_property(CACHE MINDOVER_V24_PROFILE PROPERTY STRINGS
    original-native expanded-native original-emulated)
if(MINDOVER_V24_PROFILE STREQUAL "original-native")
    set(MINDOVER_V24_PROFILE_ID 1)
    set(MINDOVER_V24_HAS_NATIVE_RENDERER ON)
    set(MINDOVER_V24_HAS_EXPANDED_GAMEPLAY OFF)
    set(MINDOVER_V24_OUTPUT_SUFFIX "")
    set(MINDOVER_V24_PROFILE_LABEL "original-native")
elseif(MINDOVER_V24_PROFILE STREQUAL "expanded-native")
    set(MINDOVER_V24_PROFILE_ID 2)
    set(MINDOVER_V24_HAS_NATIVE_RENDERER ON)
    set(MINDOVER_V24_HAS_EXPANDED_GAMEPLAY ON)
    set(MINDOVER_V24_OUTPUT_SUFFIX "-expanded")
    set(MINDOVER_V24_PROFILE_LABEL "expanded-native")
elseif(MINDOVER_V24_PROFILE STREQUAL "original-emulated")
    set(MINDOVER_V24_PROFILE_ID 3)
    set(MINDOVER_V24_HAS_NATIVE_RENDERER OFF)
    set(MINDOVER_V24_HAS_EXPANDED_GAMEPLAY OFF)
    set(MINDOVER_V24_OUTPUT_SUFFIX "-emulated")
    set(MINDOVER_V24_PROFILE_LABEL "original-emulated")
else()
    message(FATAL_ERROR
        "Invalid MINDOVER_V24_PROFILE='${MINDOVER_V24_PROFILE}'. "
        "Use original-native, expanded-native, or original-emulated.")
endif()

# Host utilities run on Windows/Linux while this project cross-compiles for
# Horizon. Accept an explicit Python path, otherwise use CMake's Python3 finder;
# the old fixed path under the checkout was absent from source-only packages.
set(MINDOVER_HOST_PYTHON "" CACHE FILEPATH "Python 3 interpreter running on the build PC")
if(NOT MINDOVER_HOST_PYTHON)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    set(MINDOVER_HOST_PYTHON "${Python3_EXECUTABLE}")
endif()
if(NOT EXISTS "${MINDOVER_HOST_PYTHON}")
    message(FATAL_ERROR "MINDOVER_HOST_PYTHON does not exist: ${MINDOVER_HOST_PYTHON}")
endif()
# glslang at the pinned revision uses the legacy FindPythonInterp module.
set(PYTHON_EXECUTABLE "${MINDOVER_HOST_PYTHON}" CACHE FILEPATH
    "Host Python used by legacy third-party CMake projects" FORCE)

# NVK Horizon SDK compilado localmente a partir da revisão e dos patches fixados.
set(REXGLUE_SWITCH_NVK_SDK
    "${MIND_ROOT}/third_party/mesa-26.2.1-horizon-sdk/opt/devkitpro/portlibs/switch"
    CACHE PATH "SDK Mesa/NVK estático para Horizon")
include("${COTT_SDK}/cmake/rexglue_switch.cmake")

# Flags globais equivalentes ao SDK Switch
add_compile_options(
    -fno-strict-aliasing
    -ffp-contract=off
    -fno-char8_t
    -mcmodel=small
    -O2
    -DNDEBUG
)
add_compile_definitions(
    REXGLUE_BUILD_CONFIG="Release"
    REX_PLATFORM_SWITCH=1
)

# Headers Horizon ausentes (netinet/ip.h, endian.h) antes dos includes do sistema
include_directories(BEFORE SYSTEM "${COTT_SDK}/switch_compat")

# Gera rex/version.h a partir do template do cott-nx
set(REXGLUE_FULL_VERSION "1.0.0-mindover-nx-${MINDOVER_V24_PROFILE_LABEL}")
set(REXGLUE_VERSION_CHANNEL "release")
set(REXGLUE_DERIVED_MAJOR 1)
set(REXGLUE_DERIVED_MINOR 0)
set(REXGLUE_DERIVED_PATCH 0)
set(REXGLUE_DERIVED_TWEAK 0)
set(REXGLUE_BUILD_TIMESTAMP "20261202_v1_0_0")
configure_file(
    "${COTT_SDK}/include/rex/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/rex/version.h"
    @ONLY
)

# ============================================================================
# Third-party libraries (vindas de MindOver-Recomp/thirdparty/rexglue-sdk)
# ============================================================================
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

add_library(cli11 INTERFACE)
target_include_directories(cli11 SYSTEM INTERFACE "${TP_ROOT}/cli11/include")

add_library(disruptorplus INTERFACE)
target_include_directories(disruptorplus INTERFACE "${TP_ROOT}/disruptorplus/include")

add_library(renderdoc INTERFACE)
target_include_directories(renderdoc INTERFACE "${TP_ROOT}/renderdoc")

add_library(tomlplusplus INTERFACE)
target_include_directories(tomlplusplus SYSTEM INTERFACE "${TP_ROOT}/tomlplusplus/include")

add_library(simde INTERFACE)
target_include_directories(simde INTERFACE "${TP_ROOT}/simde" "${TP_ROOT}/simde/simde")

add_library(tiny-aes STATIC "${TP_ROOT}/tiny-aes-c/aes.c")
target_include_directories(tiny-aes PUBLIC "${TP_ROOT}/tiny-aes-c")
target_compile_definitions(tiny-aes PUBLIC AES128=1 CBC=1)
target_compile_options(tiny-aes PRIVATE -w)

add_library(aes128 STATIC "${TP_ROOT}/aes_128/aes.c")
target_include_directories(aes128 PUBLIC "${TP_ROOT}")
target_compile_options(aes128 PRIVATE -w)

set(MSPACK_DIR "${TP_ROOT}/libmspack/libmspack/mspack")
add_library(mspack STATIC "${MSPACK_DIR}/lzxd.c")
target_include_directories(mspack PUBLIC "${MSPACK_DIR}")
target_compile_options(mspack PRIVATE -w)

add_library(o1heap STATIC "${TP_ROOT}/o1heap/o1heap/o1heap.c")
target_include_directories(o1heap PUBLIC "${TP_ROOT}/o1heap/o1heap")
target_compile_definitions(o1heap PRIVATE
    "O1HEAP_CONFIG_HEADER=\"${COTT_SDK}/include/rex/o1heap_config.h\"")
target_compile_options(o1heap PRIVATE -w)

set(XXHASH_BUILD_XXHSUM OFF CACHE BOOL "" FORCE)
add_subdirectory("${TP_ROOT}/xxHash/cmake_unofficial" "${CMAKE_CURRENT_BINARY_DIR}/tp_xxhash")
target_compile_options(xxhash PRIVATE -w)

set(FMT_DOC OFF CACHE BOOL "" FORCE)
set(FMT_TEST OFF CACHE BOOL "" FORCE)
set(FMT_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${TP_ROOT}/fmt" "${CMAKE_CURRENT_BINARY_DIR}/tp_fmt")
target_compile_options(fmt PRIVATE -w)

set(SPDLOG_FMT_EXTERNAL ON CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_BENCH OFF CACHE BOOL "" FORCE)
set(SPDLOG_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${TP_ROOT}/spdlog" "${CMAKE_CURRENT_BINARY_DIR}/tp_spdlog")
target_compile_options(spdlog PRIVATE -w)

add_subdirectory("${TP_ROOT}/utfcpp" "${CMAKE_CURRENT_BINARY_DIR}/tp_utfcpp")

set(IMGUI_DIR "${TP_ROOT}/imgui")
add_library(imgui STATIC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
)
target_include_directories(imgui PUBLIC "${IMGUI_DIR}")
target_compile_definitions(imgui PRIVATE IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)
target_compile_options(imgui PRIVATE -w)

# ============================================================================
# FFmpeg (libavutil + libavcodec para decodificacao real de XMA)
# Fontes em MindOver-Recomp/thirdparty/rexglue-sdk/thirdparty/FFmpeg
# Configuracao Horizon/Switch em cott-nx/sdk/thirdparty/FFmpeg
# ============================================================================
set(FFMPEG_DIR "${TP_ROOT}/FFmpeg")
set(COTT_FFMPEG_DIR "${COTT_SDK}/thirdparty/FFmpeg")
set(FFMPEG_OVERLAY_BUILD_DIR "${CMAKE_CURRENT_BINARY_DIR}/ffmpeg-overlay")
file(MAKE_DIRECTORY "${FFMPEG_OVERLAY_BUILD_DIR}/libavcodec")

configure_file("${COTT_FFMPEG_DIR}/config.h" "${FFMPEG_OVERLAY_BUILD_DIR}/config.h" COPYONLY)
configure_file("${COTT_FFMPEG_DIR}/config_switch_aarch64.h" "${FFMPEG_OVERLAY_BUILD_DIR}/config_switch_aarch64.h" COPYONLY)
configure_file("${COTT_FFMPEG_DIR}/config_nfsmw_wmv3.h" "${FFMPEG_OVERLAY_BUILD_DIR}/config_nfsmw_wmv3.h" COPYONLY)
configure_file("${FFMPEG_DIR}/config_linux_aarch64.h" "${FFMPEG_OVERLAY_BUILD_DIR}/config_linux_aarch64.h" COPYONLY)
configure_file("${COTT_SDK}/thirdparty/ffmpeg-overlay/codec_list.c" "${FFMPEG_OVERLAY_BUILD_DIR}/libavcodec/codec_list.c" COPYONLY)
configure_file("${TP_ROOT}/ffmpeg-overlay/parser_list.c" "${FFMPEG_OVERLAY_BUILD_DIR}/libavcodec/parser_list.c" COPYONLY)
configure_file("${TP_ROOT}/ffmpeg-overlay/bsf_list.c" "${FFMPEG_OVERLAY_BUILD_DIR}/libavcodec/bsf_list.c" COPYONLY)

set(FFMPEG_COMMON_DEFINES
    HAVE_AV_CONFIG_H
    _USE_MATH_DEFINES
)
set(FFMPEG_ATOMICS_INCLUDE "${FFMPEG_DIR}/compat/atomics/gcc")

add_library(libavutil STATIC
    ${FFMPEG_DIR}/libavutil/adler32.c
    ${FFMPEG_DIR}/libavutil/aes.c
    ${FFMPEG_DIR}/libavutil/aes_ctr.c
    ${FFMPEG_DIR}/libavutil/audio_fifo.c
    ${FFMPEG_DIR}/libavutil/avstring.c
    ${FFMPEG_DIR}/libavutil/avsscanf.c
    ${FFMPEG_DIR}/libavutil/base64.c
    ${FFMPEG_DIR}/libavutil/blowfish.c
    ${FFMPEG_DIR}/libavutil/bprint.c
    ${FFMPEG_DIR}/libavutil/buffer.c
    ${FFMPEG_DIR}/libavutil/cast5.c
    ${FFMPEG_DIR}/libavutil/camellia.c
    ${FFMPEG_DIR}/libavutil/channel_layout.c
    ${FFMPEG_DIR}/libavutil/color_utils.c
    ${FFMPEG_DIR}/libavutil/cpu.c
    ${FFMPEG_DIR}/libavutil/crc.c
    ${FFMPEG_DIR}/libavutil/des.c
    ${FFMPEG_DIR}/libavutil/dict.c
    ${FFMPEG_DIR}/libavutil/display.c
    ${FFMPEG_DIR}/libavutil/dovi_meta.c
    ${FFMPEG_DIR}/libavutil/downmix_info.c
    ${FFMPEG_DIR}/libavutil/encryption_info.c
    ${FFMPEG_DIR}/libavutil/error.c
    ${FFMPEG_DIR}/libavutil/eval.c
    ${FFMPEG_DIR}/libavutil/fifo.c
    ${FFMPEG_DIR}/libavutil/file.c
    ${FFMPEG_DIR}/libavutil/file_open.c
    ${FFMPEG_DIR}/libavutil/float_dsp.c
    ${FFMPEG_DIR}/libavutil/fixed_dsp.c
    ${FFMPEG_DIR}/libavutil/frame.c
    ${FFMPEG_DIR}/libavutil/hash.c
    ${FFMPEG_DIR}/libavutil/hdr_dynamic_metadata.c
    ${FFMPEG_DIR}/libavutil/hmac.c
    ${FFMPEG_DIR}/libavutil/hwcontext.c
    ${FFMPEG_DIR}/libavutil/imgutils.c
    ${FFMPEG_DIR}/libavutil/integer.c
    ${FFMPEG_DIR}/libavutil/intmath.c
    ${FFMPEG_DIR}/libavutil/lfg.c
    ${FFMPEG_DIR}/libavutil/lls.c
    ${FFMPEG_DIR}/libavutil/log.c
    ${FFMPEG_DIR}/libavutil/log2_tab.c
    ${FFMPEG_DIR}/libavutil/mathematics.c
    ${FFMPEG_DIR}/libavutil/mastering_display_metadata.c
    ${FFMPEG_DIR}/libavutil/md5.c
    ${FFMPEG_DIR}/libavutil/mem.c
    ${FFMPEG_DIR}/libavutil/murmur3.c
    ${FFMPEG_DIR}/libavutil/opt.c
    ${FFMPEG_DIR}/libavutil/parseutils.c
    ${FFMPEG_DIR}/libavutil/pixdesc.c
    ${FFMPEG_DIR}/libavutil/pixelutils.c
    ${FFMPEG_DIR}/libavutil/random_seed.c
    ${FFMPEG_DIR}/libavutil/rational.c
    ${FFMPEG_DIR}/libavutil/reverse.c
    ${FFMPEG_DIR}/libavutil/rc4.c
    ${FFMPEG_DIR}/libavutil/ripemd.c
    ${FFMPEG_DIR}/libavutil/samplefmt.c
    ${FFMPEG_DIR}/libavutil/sha.c
    ${FFMPEG_DIR}/libavutil/sha512.c
    ${FFMPEG_DIR}/libavutil/slicethread.c
    ${FFMPEG_DIR}/libavutil/spherical.c
    ${FFMPEG_DIR}/libavutil/stereo3d.c
    ${FFMPEG_DIR}/libavutil/threadmessage.c
    ${FFMPEG_DIR}/libavutil/time.c
    ${FFMPEG_DIR}/libavutil/timecode.c
    ${FFMPEG_DIR}/libavutil/tree.c
    ${FFMPEG_DIR}/libavutil/twofish.c
    ${FFMPEG_DIR}/libavutil/utils.c
    ${FFMPEG_DIR}/libavutil/xga_font_data.c
    ${FFMPEG_DIR}/libavutil/xtea.c
    ${FFMPEG_DIR}/libavutil/tea.c
    ${FFMPEG_DIR}/libavutil/tx.c
    ${FFMPEG_DIR}/libavutil/tx_float.c
    ${FFMPEG_DIR}/libavutil/tx_double.c
    ${FFMPEG_DIR}/libavutil/tx_int32.c
    ${FFMPEG_DIR}/libavutil/video_enc_params.c
    ${FFMPEG_DIR}/libavutil/film_grain_params.c
    ${FFMPEG_DIR}/libavutil/aarch64/cpu.c
    ${FFMPEG_DIR}/libavutil/aarch64/float_dsp_init.c
    ${FFMPEG_DIR}/libavutil/aarch64/float_dsp_neon.S
)
target_include_directories(libavutil BEFORE PRIVATE "${FFMPEG_OVERLAY_BUILD_DIR}")
target_include_directories(libavutil
    PUBLIC "${FFMPEG_DIR}"
    PRIVATE "${FFMPEG_ATOMICS_INCLUDE}"
)
target_compile_definitions(libavutil PRIVATE ${FFMPEG_COMMON_DEFINES} HAVE_NEON=1 HAVE_ARMV8=1 HAVE_INLINE_ASM=1)
target_compile_options(libavutil PRIVATE -w)

add_library(libavcodec STATIC
    ${FFMPEG_DIR}/libavcodec/ac3_parser.c
    ${FFMPEG_DIR}/libavcodec/adts_parser.c
    ${FFMPEG_DIR}/libavcodec/allcodecs.c
    ${FFMPEG_DIR}/libavcodec/avcodec.c
    ${FFMPEG_DIR}/libavcodec/avdct.c
    ${FFMPEG_DIR}/libavcodec/avpacket.c
    ${FFMPEG_DIR}/libavcodec/avpicture.c
    ${FFMPEG_DIR}/libavcodec/bitstream.c
    ${FFMPEG_DIR}/libavcodec/bitstream_filter.c
    ${FFMPEG_DIR}/libavcodec/bitstream_filters.c
    ${FFMPEG_DIR}/libavcodec/bsf.c
    ${FFMPEG_DIR}/libavcodec/codec_desc.c
    ${FFMPEG_DIR}/libavcodec/codec_par.c
    ${FFMPEG_DIR}/libavcodec/d3d11va.c
    ${FFMPEG_DIR}/libavcodec/decode.c
    ${FFMPEG_DIR}/libavcodec/dirac.c
    ${FFMPEG_DIR}/libavcodec/dv_profile.c
    ${FFMPEG_DIR}/libavcodec/encode.c
    ${FFMPEG_DIR}/libavcodec/imgconvert.c
    ${FFMPEG_DIR}/libavcodec/jni.c
    ${FFMPEG_DIR}/libavcodec/mathtables.c
    ${FFMPEG_DIR}/libavcodec/mediacodec.c
    ${FFMPEG_DIR}/libavcodec/mpeg12framerate.c
    ${FFMPEG_DIR}/libavcodec/options.c
    ${FFMPEG_DIR}/libavcodec/parser.c
    ${FFMPEG_DIR}/libavcodec/parsers.c
    ${FFMPEG_DIR}/libavcodec/profiles.c
    ${FFMPEG_DIR}/libavcodec/qsv_api.c
    ${FFMPEG_DIR}/libavcodec/raw.c
    ${FFMPEG_DIR}/libavcodec/utils.c
    ${FFMPEG_DIR}/libavcodec/vorbis_parser.c
    ${FFMPEG_DIR}/libavcodec/xiph.c
    ${FFMPEG_DIR}/libavcodec/faandct.c
    ${FFMPEG_DIR}/libavcodec/faanidct.c
    ${FFMPEG_DIR}/libavcodec/fdctdsp.c
    ${FFMPEG_DIR}/libavcodec/jfdctfst.c
    ${FFMPEG_DIR}/libavcodec/jfdctint.c
    ${FFMPEG_DIR}/libavcodec/idctdsp.c
    ${FFMPEG_DIR}/libavcodec/simple_idct.c
    ${FFMPEG_DIR}/libavcodec/jrevdct.c
    ${FFMPEG_DIR}/libavcodec/mdct_float.c
    ${FFMPEG_DIR}/libavcodec/mdct_fixed_32.c
    ${FFMPEG_DIR}/libavcodec/sinewin.c
    ${FFMPEG_DIR}/libavcodec/wma_freqs.c
    ${FFMPEG_DIR}/libavcodec/wmaprodec.c
    ${FFMPEG_DIR}/libavcodec/wmadec.c
    ${FFMPEG_DIR}/libavcodec/wma.c
    ${FFMPEG_DIR}/libavcodec/wma_common.c
    ${FFMPEG_DIR}/libavcodec/mpegaudio.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodata.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodecheader.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodec_common.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodec_float.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodec_fixed.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodsp.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodsp_data.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodsp_float.c
    ${FFMPEG_DIR}/libavcodec/mpegaudiodsp_fixed.c
    ${FFMPEG_DIR}/libavcodec/mpegaudio_parser.c
    ${FFMPEG_DIR}/libavcodec/dct.c
    ${FFMPEG_DIR}/libavcodec/dct32_float.c
    ${FFMPEG_DIR}/libavcodec/dct32_fixed.c
    ${FFMPEG_DIR}/libavcodec/rdft.c
    ${FFMPEG_DIR}/libavcodec/aactab.c
    ${FFMPEG_DIR}/libavcodec/null_bsf.c
    ${FFMPEG_DIR}/libavcodec/pthread.c
    ${FFMPEG_DIR}/libavcodec/pthread_slice.c
    ${FFMPEG_DIR}/libavcodec/pthread_frame.c
    ${FFMPEG_DIR}/libavcodec/avfft.c
    ${FFMPEG_DIR}/libavcodec/fft_float.c
    ${FFMPEG_DIR}/libavcodec/fft_fixed_32.c
    ${FFMPEG_DIR}/libavcodec/fft_init_table.c
    ${FFMPEG_DIR}/libavcodec/vc1dec.c
    ${FFMPEG_DIR}/libavcodec/vc1_block.c
    ${FFMPEG_DIR}/libavcodec/vc1_loopfilter.c
    ${FFMPEG_DIR}/libavcodec/vc1_mc.c
    ${FFMPEG_DIR}/libavcodec/vc1_pred.c
    ${FFMPEG_DIR}/libavcodec/vc1.c
    ${FFMPEG_DIR}/libavcodec/vc1data.c
    ${FFMPEG_DIR}/libavcodec/vc1dsp.c
    ${FFMPEG_DIR}/libavcodec/msmpeg4dec.c
    ${FFMPEG_DIR}/libavcodec/msmpeg4.c
    ${FFMPEG_DIR}/libavcodec/msmpeg4data.c
    ${FFMPEG_DIR}/libavcodec/wmv2dsp.c
    ${FFMPEG_DIR}/libavcodec/wmv2data.c
    ${FFMPEG_DIR}/libavcodec/h263dec.c
    ${FFMPEG_DIR}/libavcodec/h263.c
    ${FFMPEG_DIR}/libavcodec/ituh263dec.c
    ${FFMPEG_DIR}/libavcodec/mpeg4video.c
    ${FFMPEG_DIR}/libavcodec/mpeg4videodec.c
    ${FFMPEG_DIR}/libavcodec/h263data.c
    ${FFMPEG_DIR}/libavcodec/h263_parser.c
    ${FFMPEG_DIR}/libavcodec/h263dsp.c
    ${FFMPEG_DIR}/libavcodec/mpegvideo.c
    ${FFMPEG_DIR}/libavcodec/mpegvideodsp.c
    ${FFMPEG_DIR}/libavcodec/rl.c
    ${FFMPEG_DIR}/libavcodec/mpegvideo_motion.c
    ${FFMPEG_DIR}/libavcodec/mpegutils.c
    ${FFMPEG_DIR}/libavcodec/mpegvideodata.c
    ${FFMPEG_DIR}/libavcodec/mpegpicture.c
    ${FFMPEG_DIR}/libavcodec/mpeg_er.c
    ${FFMPEG_DIR}/libavcodec/error_resilience.c
    ${FFMPEG_DIR}/libavcodec/qpeldsp.c
    ${FFMPEG_DIR}/libavcodec/blockdsp.c
    ${FFMPEG_DIR}/libavcodec/h264qpel.c
    ${FFMPEG_DIR}/libavcodec/intrax8.c
    ${FFMPEG_DIR}/libavcodec/intrax8dsp.c
    ${FFMPEG_DIR}/libavcodec/h264chroma.c
    ${FFMPEG_DIR}/libavcodec/hpeldsp.c
    ${FFMPEG_DIR}/libavcodec/me_cmp.c
    ${FFMPEG_DIR}/libavcodec/videodsp.c
    ${FFMPEG_DIR}/libavcodec/pixblockdsp.c
    ${FFMPEG_DIR}/libavcodec/startcode.c
    ${FFMPEG_DIR}/libavcodec/aarch64/fft_init_aarch64.c
    ${FFMPEG_DIR}/libavcodec/aarch64/fft_neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/mdct_neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/simple_idct_neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/videodsp.S
    ${FFMPEG_DIR}/libavcodec/aarch64/neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/mpegaudiodsp_init.c
    ${FFMPEG_DIR}/libavcodec/aarch64/mpegaudiodsp_neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/h264chroma_init_aarch64.c
    ${FFMPEG_DIR}/libavcodec/aarch64/h264cmc_neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/h264qpel_init_aarch64.c
    ${FFMPEG_DIR}/libavcodec/aarch64/h264qpel_neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/hpeldsp_init_aarch64.c
    ${FFMPEG_DIR}/libavcodec/aarch64/hpeldsp_neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/idctdsp_init_aarch64.c
    ${FFMPEG_DIR}/libavcodec/aarch64/pixblockdsp_init_aarch64.c
    ${FFMPEG_DIR}/libavcodec/aarch64/pixblockdsp_neon.S
    ${FFMPEG_DIR}/libavcodec/aarch64/videodsp_init.c
    ${FFMPEG_DIR}/libavcodec/aarch64/vc1dsp_init_aarch64.c
    ${FFMPEG_DIR}/libavcodec/neon/mpegvideo.c
)
target_include_directories(libavcodec BEFORE PRIVATE "${FFMPEG_OVERLAY_BUILD_DIR}")
target_include_directories(libavcodec
    PUBLIC "${FFMPEG_DIR}"
    PRIVATE "${FFMPEG_ATOMICS_INCLUDE}"
)
target_compile_definitions(libavcodec PRIVATE ${FFMPEG_COMMON_DEFINES} HAVE_NEON=1 HAVE_ARMV8=1 HAVE_INLINE_ASM=1)
target_compile_options(libavcodec PRIVATE -w)
target_link_libraries(libavcodec PUBLIC libavutil)
set_target_properties(libavutil libavcodec PROPERTIES
    C_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

# ============================================================================
# Modulos do SDK cott-nx (Switch)
# ============================================================================
set(SDK_INCLUDES
    "${COTT_SDK}/include"
    "${CMAKE_CURRENT_BINARY_DIR}/include"
)

include(cmake/boot-shutdown.cmake)

add_library(rexcore STATIC
    "${COTT_SDK}/src/core/arena.cpp"
    "${COTT_SDK}/src/core/bit_map.cpp"
    "${COTT_SDK}/src/core/bit_stream.cpp"
    "${COTT_SDK}/src/core/byte_stream.cpp"
    "${COTT_SDK}/src/core/clock.cpp"
    "${COTT_SDK}/src/core/cvar.cpp"
    "${COTT_SDK}/src/core/exception_handler.cpp"
    "${COTT_SDK}/src/core/filesystem.cpp"
    "${COTT_SDK}/src/core/filesystem_wildcard.cpp"
    "${COTT_SDK}/src/core/hash.cpp"
    "${COTT_SDK}/src/core/logging.cpp"
    "${COTT_SDK}/src/core/memory.cpp"
    "${COTT_SDK}/src/core/mutex.cpp"
    "${COTT_SDK}/src/core/ring_buffer.cpp"
    "${COTT_SDK}/src/core/string_buffer.cpp"
    "${COTT_SDK}/src/core/threading.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/boot-overlay/core/timer_queue.cpp"
    "${COTT_SDK}/src/core/utf8.cpp"
    "${COTT_SDK}/src/core/vec128.cpp"
    "${COTT_SDK}/src/core/atomic_posix.cpp"
    "${COTT_SDK}/src/core/clock_posix.cpp"
    "${COTT_SDK}/src/core/dbg_posix.cpp"
    "${COTT_SDK}/src/core/filesystem_posix.cpp"
    "${COTT_SDK}/src/core/math_gcc.cpp"
    "${COTT_SDK}/src/core/platform/console_posix.cpp"
    "${COTT_SDK}/src/core/platform/env_posix.cpp"
    "${COTT_SDK}/src/core/socket_posix.cpp"
    "${COTT_SDK}/src/core/system_posix.cpp"
    "${COTT_SDK}/src/core/threading_posix.cpp"
    "${COTT_SDK}/src/core/threading_switch.cpp"
    "${COTT_SDK}/src/core/dynlib_switch.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/overlay/cott-nx/core/exception_handler_switch.cpp"
    "${COTT_SDK}/src/core/fiber_switch.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/overlay/cott-nx/core/guest_memory_switch.cpp"
    "${COTT_SDK}/src/core/mapped_memory_switch.cpp"
    "${COTT_SDK}/src/core/memory_switch.cpp"
    "${COTT_SDK}/src/core/seh_switch.cpp"
    "${COTT_SDK}/src/core/switch_libc_supplement.c"
    "${COTT_SDK}/src/graphics/xenos.cpp"
    "${COTT_SDK}/src/graphics/pipeline/texture/info.cpp"
    "${COTT_SDK}/src/graphics/pipeline/texture/info_formats.cpp"
    "${COTT_SDK}/src/graphics/pipeline/texture/extent.cpp"
    "${COTT_SDK}/src/graphics/pipeline/texture/util.cpp"
    "${COTT_SDK}/src/graphics/pipeline/texture/conversion.cpp"
)
target_include_directories(rexcore PUBLIC ${SDK_INCLUDES})
target_include_directories(rexcore PRIVATE "${COTT_SDK}/src/core")
target_link_libraries(rexcore PUBLIC fmt::fmt spdlog::spdlog xxHash::xxhash utf8cpp simde cli11 tomlplusplus disruptorplus)

add_library(rexfilesystem STATIC
    "${COTT_SDK}/src/filesystem/device.cpp"
    "${COTT_SDK}/src/filesystem/entry.cpp"
    "${COTT_SDK}/src/filesystem/virtual_file_system.cpp"
    "${COTT_SDK}/src/filesystem/devices/disc_image_device.cpp"
    "${COTT_SDK}/src/filesystem/devices/disc_image_entry.cpp"
    "${COTT_SDK}/src/filesystem/devices/disc_image_file.cpp"
    "${COTT_SDK}/src/filesystem/devices/host_path_device.cpp"
    "${COTT_SDK}/src/filesystem/devices/host_path_entry.cpp"
    "${COTT_SDK}/src/filesystem/devices/host_path_file.cpp"
    "${COTT_SDK}/src/filesystem/devices/null_device.cpp"
    "${COTT_SDK}/src/filesystem/devices/null_entry.cpp"
    "${COTT_SDK}/src/filesystem/devices/null_file.cpp"
    "${COTT_SDK}/src/filesystem/devices/stfs_container_device.cpp"
    "${COTT_SDK}/src/filesystem/devices/stfs_container_entry.cpp"
    "${COTT_SDK}/src/filesystem/devices/stfs_container_file.cpp"
)
target_include_directories(rexfilesystem PRIVATE "${COTT_SDK}/src/filesystem/devices")
target_link_libraries(rexfilesystem PUBLIC rexcore)

add_library(rexui STATIC
    "${COTT_SDK}/src/ui/graphics_upload_buffer_pool.cpp"
    "${COTT_SDK}/src/ui/graphics_util.cpp"
    "${COTT_SDK}/src/ui/image_decode.cpp"
    "${COTT_SDK}/src/ui/imgui_dialog.cpp"
    "${COTT_SDK}/src/ui/imgui_drawer.cpp"
    "${COTT_SDK}/src/ui/immediate_drawer.cpp"
    "${COTT_SDK}/src/ui/keybinds.cpp"
    "${COTT_SDK}/src/ui/menu_item.cpp"
    "${COTT_SDK}/src/ui/presenter.cpp"
    "${COTT_SDK}/src/ui/renderdoc_api.cpp"
    "${COTT_SDK}/src/ui/window.cpp"
    "${COTT_SDK}/src/ui/windowed_app.cpp"
    "${COTT_SDK}/src/ui/windowed_app_context.cpp"
    "${COTT_SDK}/src/ui/window_switch.cpp"
    "${COTT_SDK}/src/ui/windowed_app_context_switch.cpp"
)
target_include_directories(rexui PUBLIC ${SDK_INCLUDES} PRIVATE "${TP_ROOT}/stb")
target_link_libraries(rexui PUBLIC rexcore imgui renderdoc)

add_library(rexaudio STATIC
    "${COTT_SDK}/src/audio/audio_driver.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/boot-overlay/audio/audio_system.cpp"
    "${COTT_SDK}/src/audio/downmix.cpp"
    "${COTT_SDK}/src/audio/xma_register_file.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/boot-overlay/audio/xma_context.cpp"
    "${CMAKE_CURRENT_BINARY_DIR}/boot-overlay/audio/xma_decoder.cpp"
    "${COTT_SDK}/src/audio/nop/nop_audio_system.cpp"
    "${COTT_SDK}/src/audio/switch/switch_audio_system.cpp"
)
target_link_libraries(rexaudio PUBLIC rexcore PRIVATE libavcodec libavutil)

add_library(rexinput STATIC
    "${COTT_SDK}/src/input/input_system.cpp"
    "${COTT_SDK}/src/input/device_assignment.cpp"
    "${COTT_SDK}/src/input/state_merge.cpp"
    "${COTT_SDK}/src/input/mnk/mnk_input_driver.cpp"
    "${COTT_SDK}/src/input/nop/nop_input_driver.cpp"
    "${COTT_SDK}/src/input/switch/switch_input_driver.cpp"
)
target_link_libraries(rexinput PUBLIC rexcore rexui)

# rexruntime (src/system + src/kernel)
file(GLOB_RECURSE REXSYSTEM_SRCS CONFIGURE_DEPENDS "${COTT_SDK}/src/system/*.cpp")
file(GLOB_RECURSE REXKERNEL_SRCS CONFIGURE_DEPENDS "${COTT_SDK}/src/kernel/*.cpp")
# Exclui arquivos comentados no CMakeLists do cott-nx
list(FILTER REXKERNEL_SRCS EXCLUDE REGEX "(cert_monitor|debug_monitor|xboxkrnl_usbcam)\\.cpp$")

foreach(unit xthread kernel_state runtime)
    list(REMOVE_ITEM REXSYSTEM_SRCS "${COTT_SDK}/src/system/${unit}.cpp")
    list(APPEND REXSYSTEM_SRCS "${CMAKE_CURRENT_BINARY_DIR}/boot-overlay/system/${unit}.cpp")
endforeach()
add_library(rexruntime STATIC ${REXSYSTEM_SRCS} ${REXKERNEL_SRCS})
target_include_directories(rexruntime PUBLIC ${SDK_INCLUDES} PRIVATE "${TP_ROOT}")
target_link_libraries(rexruntime PUBLIC
    rexcore rexfilesystem rexui rexaudio rexinput
    simde fmt::fmt spdlog::spdlog tomlplusplus
    aes128 tiny-aes mspack o1heap xxHash::xxhash imgui
)

# Construa o backend base diretamente a partir das fontes públicas pinadas do
# Cott-NX. O alvo exclui apenas os objetos substituídos pelos overlays locais;
# não depende do arquivo binário privado libmom-xenos.a.
set(ROOT "${MIND_ROOT}")
set(MINDOVER_REPLACE_COTT_V26_SOURCES ON)
set(MINDOVER_BOOT_GENERATED_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/include")
add_subdirectory("${MIND_ROOT}/homebrew/xenos-nx"
    "${CMAKE_CURRENT_BINARY_DIR}/xenos-nx-source")

add_library(mom-xenos-command-processor STATIC
    overlay/cott-nx/graphics/vulkan/render_target_cache.cpp
    overlay/cott-nx/graphics/vulkan/vulkan_instance.cpp
    overlay/cott-nx/graphics/vulkan/deferred_command_buffer.cpp
    "${CMAKE_CURRENT_SOURCE_DIR}/overlay/cott-nx/graphics/vulkan/command_processor.cpp")
target_compile_definitions(mom-xenos-command-processor PRIVATE REX_HAS_VULKAN=1)
target_include_directories(mom-xenos-command-processor PRIVATE
    ${SDK_INCLUDES}
    "${COTT_SDK}/include" "${COTT_SDK}/switch_compat"
    "${COTT_SDK}/src" "${COTT_SDK}/src/graphics/vulkan"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${TP_ROOT}/vulkan-headers/include" "${TP_ROOT}/glslang"
    "${CMAKE_CURRENT_BINARY_DIR}/tp_glslang"
    "${TP_ROOT}/vulkan-memory-allocator/include")
target_link_libraries(mom-xenos-command-processor PRIVATE
    fmt::fmt spdlog::spdlog xxHash::xxhash simde
    SPIRV glslang MachineIndependent GenericCodeGen OSDependent OGLCompiler)

# Recompila somente o membro do presenter Cott com timings V26; a referência e
# o archive fornecedor continuam imutáveis.
add_library(mindover-v26-presenter STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/overlay/cott-nx/ui/vulkan/vulkan_presenter.cpp")
target_include_directories(mindover-v26-presenter PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${COTT_SDK}/include"
    "${COTT_SDK}/switch_compat"
    "${COTT_SDK}/src"
    "${COTT_SDK}/src/ui"
    "${COTT_SDK}/src/ui/vulkan"
    "${TP_ROOT}/vulkan-headers/include"
    "${TP_ROOT}/vulkan-memory-allocator/include")
target_link_libraries(mindover-v26-presenter PRIVATE fmt::fmt spdlog::spdlog)

# O presenter Vulkan do cott-nx traduz os shaders de interface via glslang.
# Configuração mínima oficial do SDK, compatível com Switch e sem executáveis host.
set(SPIRV_HEADERS_ENABLE_TESTS OFF CACHE BOOL "" FORCE)
set(SPIRV_HEADERS_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
add_subdirectory("${TP_ROOT}/spirv-headers"
                 "${CMAKE_CURRENT_BINARY_DIR}/tp_spirv_headers")
set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
set(ENABLE_SPVREMAPPER OFF CACHE BOOL "" FORCE)
set(ENABLE_HLSL OFF CACHE BOOL "" FORCE)
set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(SKIP_GLSLANG_INSTALL ON CACHE BOOL "" FORCE)
set(ENABLE_RTTI ON CACHE BOOL "" FORCE)
set(PYTHON_EXECUTABLE "${MINDOVER_HOST_PYTHON}" CACHE FILEPATH "CMake host Python" FORCE)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
set(UNIX 1)
add_subdirectory("${TP_ROOT}/glslang"
                 "${CMAKE_CURRENT_BINARY_DIR}/tp_glslang")
unset(UNIX)

# ============================================================================
# Codigo recompilado de Crash: Mind Over Mutant (private-game/generated/default)
# ============================================================================
file(GLOB RECOMP_SRCS CONFIGURE_DEPENDS "${GEN_DIR}/*.cpp")
if(NOT RECOMP_SRCS)
    message(FATAL_ERROR
        "No ReXGlue-generated game sources found in '${GEN_DIR}'. "
        "Run Prepare_Game.bat after placing your own compatible game files under private-game/game.")
endif()
add_library(crash_mom_recomp STATIC ${RECOMP_SRCS})
target_include_directories(crash_mom_recomp PUBLIC "${GEN_DIR}" ${SDK_INCLUDES})
target_link_libraries(crash_mom_recomp PUBLIC rexruntime)
target_compile_options(crash_mom_recomp PRIVATE
    -include "${CMAKE_CURRENT_SOURCE_DIR}/include/switch_gcc_rex_fix.h"
    -Wno-unused-variable
    -Wno-unused-parameter
    -Wno-unused-but-set-variable
    -Wno-sign-compare
    -w
)

# ============================================================================
# Executavel Switch (.elf -> .nro)
# ============================================================================
add_executable(mindover-nx-boot.elf
    "${CMAKE_CURRENT_SOURCE_DIR}/source/main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/v26_queue_metrics.cpp"
    overlay/mindover-recomp/shadow_caps.cpp
    source/v19_wait.cpp
    source/v18_nvk_credits.c
    "${CMAKE_CURRENT_SOURCE_DIR}/source/boot_movie_skip.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/midasm_hooks_stub.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/switch_perf_stub.cpp"
    "${MIND_ROOT}/homebrew/xenos-nx/xenos_display.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/switch_perf_v12.cpp"
    "${COTT_SDK}/src/ui/switch_elf_stubs.c"
    "${COTT_SDK}/src/ui/runtime_switch.cpp"
    "${COTT_SDK}/src/ui/switch_crash_hooks.c"
    "${COTT_SDK}/src/ui/switch_saltynx.cpp"
    "${COTT_SDK}/src/ui/switch_sysclk.cpp"
    "${COTT_SDK}/src/ui/switch_apm.cpp"
)
if(MINDOVER_V24_HAS_NATIVE_RENDERER)
    set(MINDOVER_NATIVE_SHADERS
        simple.vert simple.frag bink.vert bink.frag lit.vert lit.frag
        character.vert character.frag shadow.vert shadow.frag reflect.vert reflect.frag
        particle.vert particle.frag water.vert water.frag dof.vert dof.frag fxgrid.frag
        bumpmega.vert bumpmega.frag depth_copy.vert depth_copy.frag
        depth_copy_single.frag present.vert present.frag
    )
    set(MINDOVER_NATIVE_SHADER_HEADERS)
    set(MINDOVER_NATIVE_SHADER_INPUTS)
    foreach(_shader IN LISTS MINDOVER_NATIVE_SHADERS)
        list(APPEND MINDOVER_NATIVE_SHADER_HEADERS
            "${CMAKE_CURRENT_BINARY_DIR}/mindover-native-shaders/${_shader}.h")
        list(APPEND MINDOVER_NATIVE_SHADER_INPUTS
            "${MINDOVER_NATIVE_OVERLAY}/native/shaders/${_shader}")
    endforeach()
    set(MINDOVER_NATIVE_SHADER_MANIFEST "${CMAKE_CURRENT_BINARY_DIR}/mindover-native-shaders/manifest.json")
    list(APPEND MINDOVER_NATIVE_SHADER_INPUTS
        "${MINDOVER_NATIVE_OVERLAY}/native/shaders/simple_params.glsl"
        "${MINDOVER_NATIVE_OVERLAY}/native/shaders/lit_params.glsl"
        "${MINDOVER_NATIVE_OVERLAY}/native/shaders/particle_params.glsl"
        "${MINDOVER_NATIVE_OVERLAY}/native/shaders/water_params.glsl"
        "${MINDOVER_NATIVE_OVERLAY}/native/shaders/dof_params.glsl"
        "${MINDOVER_NATIVE_OVERLAY}/native/shaders/lighting.glsl"
        "${MINDOVER_NATIVE_OVERLAY}/native/shaders/palette.glsl"
    )
    set(MINDOVER_HOST_TOOLS_DIR "" CACHE PATH
        "Directory containing host glslangValidator, spirv-opt and spirv-val")
    set(_v21_host_tools "${CMAKE_CURRENT_SOURCE_DIR}/../../.v21-host-tools")
    find_program(MINDOVER_GLSLANG_VALIDATOR NAMES glslangValidator.exe glslangValidator
        HINTS "${MINDOVER_HOST_TOOLS_DIR}" "${_v21_host_tools}/glslang/StandAlone" REQUIRED)
    find_program(MINDOVER_SPIRV_OPT NAMES spirv-opt.exe spirv-opt
        HINTS "${MINDOVER_HOST_TOOLS_DIR}" "${_v21_host_tools}/spirv-tools/tools" REQUIRED)
    find_program(MINDOVER_SPIRV_VAL NAMES spirv-val.exe spirv-val
        HINTS "${MINDOVER_HOST_TOOLS_DIR}" "${_v21_host_tools}/spirv-tools/tools" REQUIRED)
    add_custom_command(
        OUTPUT ${MINDOVER_NATIVE_SHADER_HEADERS} "${MINDOVER_NATIVE_SHADER_MANIFEST}"
        COMMAND "${MINDOVER_HOST_PYTHON}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compile_native_shaders.py"
            --source-root "${MINDOVER_NATIVE_OVERLAY}/native/shaders"
            --glslang "${MINDOVER_GLSLANG_VALIDATOR}"
            --spirv-opt "${MINDOVER_SPIRV_OPT}"
            --spirv-val "${MINDOVER_SPIRV_VAL}"
            --output "${CMAKE_CURRENT_BINARY_DIR}/mindover-native-shaders"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/compile_native_shaders.py"
            ${MINDOVER_NATIVE_SHADER_INPUTS}
        COMMENT "Compiling and validating the MindOver native Vulkan shaders"
        VERBATIM
    )
    add_custom_target(mindover-native-shaders
        DEPENDS ${MINDOVER_NATIVE_SHADER_HEADERS} "${MINDOVER_NATIVE_SHADER_MANIFEST}")
    add_dependencies(mindover-nx-boot.elf mindover-native-shaders)

    # Renderer, PDDI and game-graphics hooks retained by the native profiles.
    # Platform adapters and diagnostic stack walking are safe in both native
    # profiles; the original profile supplies inert PC-only callback shims.
    target_sources(mindover-nx-boot.elf PRIVATE
        "${MINDOVER_NATIVE_OVERLAY}/pddi/intercept.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/pddi/trace.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/native_renderer.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/switch_runtime_cvars.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/recorder.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/d3d_draw_skip.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/texture_cache.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/write_watch.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/buffer_cache.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/widescreen.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/render_targets.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/ab_capture.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/translucent_sort.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/spotter.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/scan.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/players/skin_hair_switch.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/game_folder_switch.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/overlay_banner_switch.cpp"
        "${MINDOVER_RECOMP_SRC}/debug/guest_stack.cpp"
        "${MINDOVER_RECOMP_SRC}/debug_frame_capture.cpp"
        "${MINDOVER_RECOMP_SRC}/png_writer.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/effects/post_effects.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/decomp/memory_copy.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/decomp/simple_setup.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/decomp/light_constants.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/decomp/vertex_streams.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/decomp/frustum_test.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/decomp/zone_fade.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/decomp/matrices.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/decomp/skinning.cpp"
        "${MINDOVER_RECOMP_SRC}/system/command_ring.cpp"
        "${MINDOVER_RECOMP_SRC}/system/display_swap.cpp"
    )
    if(NOT MINDOVER_V24_HAS_EXPANDED_GAMEPLAY)
        target_sources(mindover-nx-boot.elf PRIVATE
            "${MINDOVER_NATIVE_OVERLAY}/v24_original_native_shims.cpp")
    endif()
    target_include_directories(mindover-nx-boot.elf PRIVATE
        "${MINDOVER_NATIVE_OVERLAY}"
        "${MINDOVER_NATIVE_OVERLAY}/native"
        "${MINDOVER_NATIVE_OVERLAY}/players"
        "${MINDOVER_RECOMP_SRC}/native"
        "${MINDOVER_RECOMP_SRC}"
        "${TP_ROOT}/renderdoc"
        "${CMAKE_CURRENT_BINARY_DIR}/mindover-native-shaders"
    )
endif()

if(MINDOVER_V24_HAS_EXPANDED_GAMEPLAY)
    # Original PC-side player, UI, data and controller replacements. These are
    # isolated from the default Switch profile because they assume extra state.
    target_sources(mindover-nx-boot.elf PRIVATE
        "${MINDOVER_NATIVE_OVERLAY}/native/keyboard_mouse_switch.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/native_controllers_switch.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/native/camera_motion.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/options_menu_switch.cpp"
        "${MINDOVER_RECOMP_SRC}/data/fight_tree.cpp"
        "${MINDOVER_RECOMP_SRC}/data/data_patcher.cpp"
        "${MINDOVER_RECOMP_SRC}/input/players.cpp"
        "${MINDOVER_RECOMP_SRC}/world/zone_lists.cpp"
        "${MINDOVER_RECOMP_SRC}/players/who_plays.cpp"
        "${MINDOVER_RECOMP_SRC}/players/outfit_previews.cpp"
        "${MINDOVER_RECOMP_SRC}/options/global_options.cpp"
        "${MINDOVER_RECOMP_SRC}/ui/game_font.cpp"
        "${MINDOVER_RECOMP_SRC}/ui/font_letters.cpp"
        "${MINDOVER_RECOMP_SRC}/language/language.cpp"
        "${MINDOVER_RECOMP_SRC}/language/texts.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/dummy_players_switch.cpp"
        "${MINDOVER_RECOMP_SRC}/guest_memory.cpp"
        "${MINDOVER_RECOMP_SRC}/png_writer.cpp"
        "${MINDOVER_RECOMP_SRC}/debug_frame_capture.cpp"
        "${MINDOVER_RECOMP_SRC}/gameplay/reduce_motion.cpp"
        "${MINDOVER_RECOMP_SRC}/input/prompt_icons.cpp"
        "${MINDOVER_RECOMP_SRC}/ui/marquee.cpp"
        "${MINDOVER_RECOMP_SRC}/ui/menu_frame_wide.cpp"
        "${MINDOVER_NATIVE_OVERLAY}/players/more_players.cpp"
        "${MINDOVER_RECOMP_SRC}/players/outfit_picker.cpp"
        "${MINDOVER_RECOMP_SRC}/players/outfits.cpp"
        "${MINDOVER_RECOMP_SRC}/players/menu_input.cpp"
        "${MINDOVER_RECOMP_SRC}/players/players_setup.cpp"
        "${MINDOVER_RECOMP_SRC}/ui/hud_scale.cpp"
        "${MINDOVER_RECOMP_SRC}/ui/scrooby.cpp"
    )
    target_include_directories(mindover-nx-boot.elf PRIVATE
        "${MINDOVER_NATIVE_OVERLAY}/players"
        "${MINDOVER_RECOMP_SRC}/players"
        "${TP_ROOT}/stb"
    )
    set_property(SOURCE "${MINDOVER_NATIVE_OVERLAY}/players/more_players.cpp"
        APPEND PROPERTY INCLUDE_DIRECTORIES "${MINDOVER_RECOMP_SRC}/players")
endif()

set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/source/main.cpp"
    PROPERTY COMPILE_DEFINITIONS
    "MINDOVER_V24_PROFILE_ID=${MINDOVER_V24_PROFILE_ID}")
file(STRINGS "${MIND_ROOT}/third_party/mesa-switch-v17-audit/src/nouveau/horizon/nouveau_horizon_private.h"
    V28_SUBMIT_LIMIT REGEX "^#define NOUVEAU_HORIZON_DEFAULT_SUBMIT_HIGH_WATERMARK [0-9]+u?$")
if(NOT V28_SUBMIT_LIMIT MATCHES " ([0-9]+)u?$")
    message(FATAL_ERROR "Unable to read pinned Mesa submission limit")
endif()
set_property(SOURCE source/v18_nvk_credits.c APPEND PROPERTY COMPILE_DEFINITIONS "V28_MESA_SUBMIT_LIMIT=${CMAKE_MATCH_1}")
set_property(SOURCE source/v18_nvk_credits.c APPEND PROPERTY INCLUDE_DIRECTORIES "${MIND_ROOT}/third_party/mesa-switch-v17-audit/src" "${MIND_ROOT}/third_party/mesa-switch-v17-audit/include")
target_include_directories(mindover-nx-boot.elf PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${MIND_ROOT}/homebrew/xenos-nx"
    "${GEN_DIR}"
    # NativeRenderer's public headers include Cott's Vulkan API and VMA.
    # The component libraries already had these include roots, but the final
    # executable compiles the renderer-facing headers too.
    "${TP_ROOT}/vulkan-headers/include"
    "${TP_ROOT}/vulkan-memory-allocator/include"
    ${SDK_INCLUDES})
target_link_options(mindover-nx-boot.elf PRIVATE
    "LINKER:--wrap=pthread_create"
    "LINKER:--wrap=threadCreate,--wrap=threadClose"
    "LINKER:--wrap=nouveau_horizon_channel_create,--wrap=nouveau_horizon_device_create,--wrap=nouveau_horizon_channel_submit,--wrap=nvFenceWait,--wrap=nvGpuChannelKickoff,--wrap=nvMapCreate"
    "LINKER:--wrap=nvAddressSpaceAllocFixed,--wrap=nvioctlNvhostAsGpu_MapBufferEx"
    "LINKER:--wrap=armDCacheClean,--wrap=nwindowQueueBuffer,--wrap=bqDequeueBuffer"
    "LINKER:--wrap=svcSleepThread"
    "LINKER:--whole-archive,$<TARGET_FILE:rexruntime>,$<TARGET_FILE:rexcore>,$<TARGET_FILE:crash_mom_recomp>,$<TARGET_FILE:mom-xenos-command-processor>,$<TARGET_FILE:mom-xenos>,$<TARGET_FILE:mindover-v26-presenter>,--no-whole-archive"
)
target_link_libraries(mindover-nx-boot.elf PRIVATE
    crash_mom_recomp
    rexruntime
    rexfilesystem rexui rexaudio rexinput rexcore
    libavcodec libavutil
    aes128 tiny-aes mspack o1heap xxHash::xxhash imgui fmt::fmt spdlog::spdlog
    mom-xenos-command-processor mom-xenos mindover-v26-presenter rex::nvk SPIRV glslang MachineIndependent GenericCodeGen OSDependent OGLCompiler
    nx stdc++ m
)

set(NRO_BASENAME "Crash Mind Over Mutant")
set(MINDOVER_ICON_PATH "" CACHE FILEPATH "Optional 256x256 JPEG icon supplied by the local user")
if(NOT MINDOVER_ICON_PATH AND EXISTS "${MIND_ROOT}/private-game/packaging/icon.jpg")
    set(MINDOVER_ICON_PATH "${MIND_ROOT}/private-game/packaging/icon.jpg")
endif()
set(NRO_ICON_ARGS)
if(MINDOVER_ICON_PATH)
    if(NOT EXISTS "${MINDOVER_ICON_PATH}")
        message(FATAL_ERROR "MINDOVER_ICON_PATH does not exist: ${MINDOVER_ICON_PATH}")
    endif()
    list(APPEND NRO_ICON_ARGS "--icon=${MINDOVER_ICON_PATH}")
endif()
set(NACP_FILE "${CMAKE_CURRENT_BINARY_DIR}/${NRO_BASENAME}.nacp")
set(NRO_FILE "${CMAKE_CURRENT_BINARY_DIR}/${NRO_BASENAME}.nro")
add_custom_command(
    OUTPUT "${NRO_FILE}"
    COMMAND "${DEVKITPRO}/tools/bin/nacptool.exe" --create
        "Crash: Mind Over Mutant" "MindOver-NX" "1.0.0" "${NACP_FILE}"
    COMMAND "${DEVKITPRO}/tools/bin/elf2nro.exe"
        "$<TARGET_FILE:mindover-nx-boot.elf>" "${NRO_FILE}"
        "--nacp=${NACP_FILE}"
        ${NRO_ICON_ARGS}
    DEPENDS mindover-nx-boot.elf
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/../../builds"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MIND_ROOT}/builds"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${MIND_ROOT}/builds/symbols"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${NRO_FILE}" "${CMAKE_CURRENT_SOURCE_DIR}/../../builds/${NRO_BASENAME}.nro"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${NRO_FILE}" "${MIND_ROOT}/builds/${NRO_BASENAME}.nro"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:mindover-nx-boot.elf>" "${CMAKE_CURRENT_SOURCE_DIR}/evidencias/${NRO_BASENAME}.elf"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:mindover-nx-boot.elf>" "${MIND_ROOT}/builds/symbols/${NRO_BASENAME}.elf"
    COMMENT "Empacotando ${NRO_BASENAME}.nro..."
    VERBATIM
)
add_custom_target(mindover-nx-boot ALL DEPENDS "${NRO_FILE}")

# Prova de apresentação isolada, opcional e independente da Boot.
set(DEKO_PROBE_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../deko-present/present.c")
if(EXISTS "${DEKO_PROBE_SOURCE}")
    add_executable(mindover-nx-deko.elf EXCLUDE_FROM_ALL "${DEKO_PROBE_SOURCE}")
    target_link_libraries(mindover-nx-deko.elf PRIVATE deko3d nx stdc++ m)
    set(DEKO_NRO "${CMAKE_CURRENT_BINARY_DIR}/mindover-nx-deko.nro")
    add_custom_command(OUTPUT "${DEKO_NRO}"
        COMMAND "${DEVKITPRO}/tools/bin/nacptool.exe" --create "MindOver-NX deko3d" "MindOver-NX" "0.1.0" deko.nacp
        COMMAND "${DEVKITPRO}/tools/bin/elf2nro.exe" "$<TARGET_FILE:mindover-nx-deko.elf>" "${DEKO_NRO}" --nacp=deko.nacp
        DEPENDS mindover-nx-deko.elf VERBATIM)
    add_custom_target(deko-probe DEPENDS "${DEKO_NRO}")
else()
    message(STATUS "Deko3D probe omitted: optional source is not included in this source package")
endif()
