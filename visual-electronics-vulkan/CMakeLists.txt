cmake_minimum_required(VERSION 4.3.3)

project(visual_electronics_vulkan VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Vulkan REQUIRED)
find_package(SDL2 CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_program(GLSLC_EXECUTABLE glslc REQUIRED)

set(SCENE_SHADER_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/shaders)
set(SCENE_SHADER_BINARY_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated_shaders)
set(SCENE_VERTEX_SHADER_SOURCE ${SCENE_SHADER_SOURCE_DIR}/scene.vert)
set(SCENE_FRAGMENT_SHADER_SOURCE ${SCENE_SHADER_SOURCE_DIR}/scene.frag)
set(SCENE_VERTEX_SHADER_SPV ${SCENE_SHADER_BINARY_DIR}/scene.vert.spv)
set(SCENE_FRAGMENT_SHADER_SPV ${SCENE_SHADER_BINARY_DIR}/scene.frag.spv)

add_custom_command(
	OUTPUT ${SCENE_VERTEX_SHADER_SPV}
	COMMAND ${CMAKE_COMMAND} -E make_directory ${SCENE_SHADER_BINARY_DIR}
	COMMAND ${GLSLC_EXECUTABLE} -fshader-stage=vert ${SCENE_VERTEX_SHADER_SOURCE} -o ${SCENE_VERTEX_SHADER_SPV}
	DEPENDS ${SCENE_VERTEX_SHADER_SOURCE}
	VERBATIM
)

add_custom_command(
	OUTPUT ${SCENE_FRAGMENT_SHADER_SPV}
	COMMAND ${CMAKE_COMMAND} -E make_directory ${SCENE_SHADER_BINARY_DIR}
	COMMAND ${GLSLC_EXECUTABLE} -fshader-stage=frag ${SCENE_FRAGMENT_SHADER_SOURCE} -o ${SCENE_FRAGMENT_SHADER_SPV}
	DEPENDS ${SCENE_FRAGMENT_SHADER_SOURCE}
	VERBATIM
)

add_custom_target(
	scene_shader_assets
	DEPENDS ${SCENE_VERTEX_SHADER_SPV} ${SCENE_FRAGMENT_SHADER_SPV}
)

add_library(
	visual_electronics_vulkan_core
	STATIC
	include/visual_electronics_vulkan/analog_parity.hpp
	include/visual_electronics_vulkan/battery_management_parity.hpp
	include/visual_electronics_vulkan/control_systems_parity.hpp
	include/visual_electronics_vulkan/optoelectronics_photonics_parity.hpp
	include/visual_electronics_vulkan/pcb_design_parity.hpp
	include/visual_electronics_vulkan/semiconductor_microelectronics_parity.hpp
	include/visual_electronics_vulkan/mixed_signal_parity.hpp
	include/visual_electronics_vulkan/power_electronics_parity.hpp
	include/visual_electronics_vulkan/rf_microwave_parity.hpp
	include/visual_electronics_vulkan/interaction_controls.hpp
	include/visual_electronics_vulkan/interaction_state.hpp
	include/visual_electronics_vulkan/scene_upload.hpp
	include/visual_electronics_vulkan/scene_program.hpp
	include/visual_electronics_vulkan/scene_pipeline.hpp
	include/visual_electronics_vulkan/scene_mesh.hpp
	include/visual_electronics_vulkan/vulkan_bootstrap.hpp
	src/analog_parity.cpp
	src/battery_management_parity.cpp
	src/control_systems_parity.cpp
	src/optoelectronics_photonics_parity.cpp
	src/pcb_design_parity.cpp
	src/semiconductor_microelectronics_parity.cpp
	src/mixed_signal_parity.cpp
	src/power_electronics_parity.cpp
	src/rf_microwave_parity.cpp
	src/interaction_controls.cpp
	src/interaction_state.cpp
	src/scene_upload.cpp
	src/scene_program.cpp
	src/scene_pipeline.cpp
	src/scene_mesh.cpp
	src/vulkan_bootstrap.cpp
)
target_include_directories(
	visual_electronics_vulkan_core
	PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(
	visual_electronics_vulkan_core
	PUBLIC nlohmann_json::nlohmann_json Vulkan::Vulkan SDL2::SDL2
)
add_dependencies(visual_electronics_vulkan_core scene_shader_assets)
target_compile_definitions(
	visual_electronics_vulkan_core
	PUBLIC
		PHASE2_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-1-analog-parity-pack.json"
		PHASE6_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-5-mixed-signal-parity-pack.json"
		PHASE8_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-8-rf-microwave-parity-pack.json"
		PHASE10_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-9-power-electronics-parity-pack.json"
		PHASE12_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-11-battery-management-parity-pack.json"
		PHASE14_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-13-control-systems-parity-pack.json"
		PHASE16_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-15-semiconductor-microelectronics-parity-pack.json"
		PHASE18_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-17-optoelectronics-photonics-parity-pack.json"
		PHASE20_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-19-pcb-design-parity-pack.json"
		SCENE_VERTEX_SHADER_SOURCE_PATH="${SCENE_VERTEX_SHADER_SOURCE}"
		SCENE_FRAGMENT_SHADER_SOURCE_PATH="${SCENE_FRAGMENT_SHADER_SOURCE}"
		SCENE_VERTEX_SHADER_SPV_PATH="${SCENE_VERTEX_SHADER_SPV}"
		SCENE_FRAGMENT_SHADER_SPV_PATH="${SCENE_FRAGMENT_SHADER_SPV}"
)

if(TARGET SDL2::SDL2main)
	target_link_libraries(visual_electronics_vulkan_core PUBLIC SDL2::SDL2main)
endif()

add_executable(visual_electronics_vulkan src/visual_electronics_vulkan.cpp)
set_target_properties(visual_electronics_vulkan PROPERTIES OUTPUT_NAME visual_electronics_vulkan)
target_compile_definitions(
	visual_electronics_vulkan
	PRIVATE
		PHASE2_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-1-analog-parity-pack.json"
		PHASE6_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-5-mixed-signal-parity-pack.json"
		PHASE8_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-8-rf-microwave-parity-pack.json"
		PHASE10_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-9-power-electronics-parity-pack.json"
		PHASE12_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-11-battery-management-parity-pack.json"
		PHASE14_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-13-control-systems-parity-pack.json"
		PHASE16_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-15-semiconductor-microelectronics-parity-pack.json"
		PHASE18_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-17-optoelectronics-photonics-parity-pack.json"
		PHASE20_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-19-pcb-design-parity-pack.json"
)

target_link_libraries(
	visual_electronics_vulkan
	PRIVATE visual_electronics_vulkan_core Vulkan::Vulkan SDL2::SDL2
)

if(TARGET SDL2::SDL2main)
	target_link_libraries(visual_electronics_vulkan PRIVATE SDL2::SDL2main)
endif()

enable_testing()
find_package(GTest CONFIG REQUIRED)

add_executable(tests test/visual_electronics_vulkan_test.cpp)
target_link_libraries(
	tests
	PRIVATE visual_electronics_vulkan_core GTest::gtest GTest::gtest_main
)
target_compile_definitions(
	tests
	PRIVATE
		PHASE2_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-1-analog-parity-pack.json"
		PHASE6_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-5-mixed-signal-parity-pack.json"
		PHASE8_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-8-rf-microwave-parity-pack.json"
		PHASE10_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-9-power-electronics-parity-pack.json"
		PHASE12_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-11-battery-management-parity-pack.json"
		PHASE14_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-13-control-systems-parity-pack.json"
		PHASE16_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-15-semiconductor-microelectronics-parity-pack.json"
		PHASE18_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-17-optoelectronics-photonics-parity-pack.json"
		PHASE20_PARITY_PACK_PATH="${CMAKE_CURRENT_SOURCE_DIR}/test/data/phase-19-pcb-design-parity-pack.json"
)

include(GoogleTest)
gtest_discover_tests(tests DISCOVERY_TIMEOUT 30)
