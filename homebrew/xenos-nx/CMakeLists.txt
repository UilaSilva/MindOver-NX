cmake_minimum_required(VERSION 3.25)
project(mindover_gpu LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
get_filename_component(_MINDOVER_DEFAULT_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(ROOT "${_MINDOVER_DEFAULT_ROOT}" CACHE PATH "Projeto com as referencias preservadas")
set(SDK "${ROOT}/references/cott-nx/sdk")
set(TP "${ROOT}/references/MindOver-Recomp/thirdparty/rexglue-sdk/thirdparty")
set(GPU "${SDK}/src/graphics")

# Boot builds can replace only the Cott objects that have MindOver-NX overlays.
# This keeps a clean, source-built base archive and avoids copying private .a files.
option(MINDOVER_REPLACE_COTT_V26_SOURCES
  "Exclude Cott objects replaced by the V26 boot overlays" OFF)
set(MINDOVER_BOOT_GENERATED_INCLUDE_DIR
  "${ROOT}/homebrew/boot/out/include" CACHE PATH
  "Directory containing generated ReXGlue headers")

set(MOM_XENOS_SOURCES
  ${GPU}/command_processor.cpp ${GPU}/graphics_system.cpp
  ${GPU}/register_file.cpp ${GPU}/registers.cpp ${GPU}/flags.cpp
  ${GPU}/packet_disassembler.cpp ${GPU}/primitive_processor.cpp ${GPU}/shared_memory.cpp
  ${GPU}/sampler_info.cpp ${GPU}/util/draw.cpp ${GPU}/util/draw_extent_estimator.cpp
  ${GPU}/pipeline/render_target/cache.cpp ${GPU}/pipeline/texture/cache.cpp
  ${GPU}/format/ucode.cpp ${GPU}/pipeline/shader/shader.cpp
  ${GPU}/pipeline/shader/interpreter.cpp ${GPU}/pipeline/shader/translator.cpp
  ${GPU}/pipeline/shader/translator_disasm.cpp
)

set(MOM_XENOS_VULKAN_SOURCES
  ${GPU}/vulkan/graphics_system.cpp ${GPU}/vulkan/command_processor.cpp
  ${GPU}/vulkan/deferred_command_buffer.cpp ${GPU}/vulkan/pipeline_cache.cpp
  ${GPU}/vulkan/primitive_processor.cpp ${GPU}/vulkan/render_target_cache.cpp
  ${GPU}/vulkan/shader.cpp ${GPU}/vulkan/shared_memory.cpp ${GPU}/vulkan/texture_cache.cpp
  ${GPU}/pipeline/shader/spirv.cpp ${GPU}/pipeline/shader/spirv_builder.cpp
  ${GPU}/pipeline/shader/spirv_translator.cpp ${GPU}/pipeline/shader/spirv_translator_alu.cpp
  ${GPU}/pipeline/shader/spirv_translator_fetch.cpp ${GPU}/pipeline/shader/spirv_translator_memexport.cpp
  ${GPU}/pipeline/shader/spirv_translator_rb.cpp
)

set(VK_UI "${SDK}/src/ui/vulkan")
set(MOM_XENOS_PRESENTATION_SOURCES
  ${VK_UI}/linked_type_descriptor_set_allocator.cpp ${VK_UI}/single_layout_descriptor_set_pool.cpp
  ${VK_UI}/spirv_tools_context.cpp ${VK_UI}/ui_samplers.cpp
  ${VK_UI}/vulkan_device.cpp ${VK_UI}/vulkan_immediate_drawer.cpp
  ${VK_UI}/vulkan_instance.cpp ${VK_UI}/vulkan_mem_alloc.cpp
  ${VK_UI}/vulkan_presenter.cpp ${VK_UI}/vulkan_provider.cpp
  ${VK_UI}/vulkan_submission_tracker.cpp ${VK_UI}/vulkan_upload_buffer_pool.cpp
  ${VK_UI}/vulkan_util.cpp
)

if(MINDOVER_REPLACE_COTT_V26_SOURCES)
  list(REMOVE_ITEM MOM_XENOS_VULKAN_SOURCES
    ${GPU}/vulkan/command_processor.cpp
    ${GPU}/vulkan/deferred_command_buffer.cpp
    ${GPU}/vulkan/render_target_cache.cpp
  )
  list(REMOVE_ITEM MOM_XENOS_PRESENTATION_SOURCES
    ${VK_UI}/vulkan_instance.cpp
    ${VK_UI}/vulkan_presenter.cpp
  )
endif()

add_library(mom-xenos STATIC
  ${MOM_XENOS_SOURCES}
  ${MOM_XENOS_VULKAN_SOURCES}
  ${MOM_XENOS_PRESENTATION_SOURCES}
  xenos_display.cpp
)
target_compile_definitions(mom-xenos PRIVATE
  REX_PLATFORM_SWITCH=1 SPDLOG_FMT_EXTERNAL SPDLOG_COMPILED_LIB REX_HAS_VULKAN=1)
target_compile_options(mom-xenos PRIVATE -O2 -fno-char8_t -fno-strict-aliasing -ffp-contract=off)
target_include_directories(mom-xenos PRIVATE
  ${SDK}/switch_compat ${SDK}/include
  ${MINDOVER_BOOT_GENERATED_INCLUDE_DIR}
  ${TP}/fmt/include ${TP}/spdlog/include ${TP}/simde
  ${TP}/xxHash ${TP}/disruptorplus/include ${TP}/tomlplusplus/include ${TP}/cli11/include
  ${TP}/utfcpp/source ${TP}/vulkan-headers/include ${TP}/glslang ${TP}/spirv-headers/include
  ${TP}/vulkan-memory-allocator/include)
set_source_files_properties(${MOM_XENOS_PRESENTATION_SOURCES} PROPERTIES INCLUDE_DIRECTORIES
  "${TP}/spirv-tools/include;${TP}/renderdoc;${TP}/imgui")
