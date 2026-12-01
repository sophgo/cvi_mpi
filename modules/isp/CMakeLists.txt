
cmake_minimum_required(VERSION 3.13)

project(isp-tool-daemon-cmodel)

set(CHIP_NAME cv190x)

#set(CMAKE_C_FLAGS "-std=c11")
#set(CMAKE_CXX_FLAGS "-std=c++11")
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_BUILD_TYPE Debug)

set(CMAKE_BUILD_PARALLEL_LEVEL 4)

add_compile_options(-Wall -Wextra -Werror)

include_directories(algo)
include_directories(include/${CHIP_NAME})
include_directories(common/clog)
include_directories(common/raw_replay)
include_directories(common/raw_replay_offline)
include_directories(platform/cmodel/inc)
include_directories(${CHIP_NAME}/isp/inc)
include_directories(${CHIP_NAME}/isp/src)
include_directories(${CHIP_NAME}/isp/src/module_ctrl)
include_directories(${CHIP_NAME}/isp_algo/inc)
include_directories(${CHIP_NAME}/isp-daemon2/inc)
include_directories(${CHIP_NAME}/isp-daemon2/src)
include_directories(${CHIP_NAME}/isp-tool-daemon-cmodel/adapter/inc)
include_directories(${CHIP_NAME}/isp-tool-daemon-cmodel/adapter/inc/linux)
include_directories(${CHIP_NAME}/isp-tool-daemon-cmodel/adapter/inc/cvi_miniz)
include_directories(${CHIP_NAME}/isp-tool-daemon-cmodel/adapter/iniparser)
include_directories(${CHIP_NAME}/isp-daemon2/prebuilt/include/cvi_json-c)

include_directories($ENV{MW_PATH}/include)
include_directories($ENV{MW_PATH}/modules/vi/platform/linux)
include_directories($ENV{MW_PATH}/modules/sys/platform/linux)
include_directories($ENV{MW_PATH}/modules/uapi)
include_directories($ENV{MW_PATH}/../osal/include)
include_directories($ENV{MW_PATH}/modules/cvi_bin/include)

link_directories(${CHIP_NAME}/isp-tool-daemon-cmodel/adapter/lib)

add_definitions(-DISPD2_DISABLE_RAW_REPLAY)

add_subdirectory(algo)
add_subdirectory(${CHIP_NAME}/isp)
add_subdirectory(${CHIP_NAME}/isp_algo)
add_subdirectory(${CHIP_NAME}/isp-daemon2)

aux_source_directory(${CHIP_NAME}/isp-tool-daemon-cmodel/src SRC_LIST)
aux_source_directory(${CHIP_NAME}/isp-tool-daemon-cmodel/adapter/src SRC_LIST)
aux_source_directory(${CHIP_NAME}/isp-tool-daemon-cmodel/adapter/iniparser SRC_LIST)

add_executable(isp-tool-daemon-cmodel ${SRC_LIST})

target_link_libraries(isp-tool-daemon-cmodel cvi_ispd2)
target_link_libraries(isp-tool-daemon-cmodel isp)
target_link_libraries(isp-tool-daemon-cmodel isp_algo)
target_link_libraries(isp-tool-daemon-cmodel 3a_algo)
target_link_libraries(isp-tool-daemon-cmodel cvi_json-c)
target_link_libraries(isp-tool-daemon-cmodel rt)
target_link_libraries(isp-tool-daemon-cmodel pthread)
target_link_libraries(isp-tool-daemon-cmodel m)
target_link_libraries(isp-tool-daemon-cmodel dl)

# Copy run scripts to build directory
configure_file(${CHIP_NAME}/isp-tool-daemon-cmodel/src/run_pqtool_mode.sh
	${CMAKE_BINARY_DIR}/run_pqtool_mode.sh COPYONLY)
configure_file(${CHIP_NAME}/isp-tool-daemon-cmodel/src/run_standalone_mode.sh
	${CMAKE_BINARY_DIR}/run_standalone_mode.sh COPYONLY)
