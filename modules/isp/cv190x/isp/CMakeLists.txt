# generate the isp_version.h
set(isp_version_header "${CMAKE_CURRENT_SOURCE_DIR}/inc/isp_version.h")

add_custom_command(
	OUTPUT ${isp_version_header}
	COMMAND ${CMAKE_COMMAND} -E echo "#define ISP_VERSION \"T(), V(), \"" > ${isp_version_header}
)

add_custom_target(
	GenerateHeader ALL
	DEPENDS ${isp_version_header}
)

include_directories(../../platform/inc)
include_directories(../../platform/cmodel/inc)
include_directories(../isp_algo/inc)
include_directories(./src/module_ctrl)

aux_source_directory(./src SRC_LIST)
aux_source_directory(./src/module_ctrl SRC_LIST)
aux_source_directory(../../common/clog SRC_LIST)
aux_source_directory(../../platform/cmodel/src SRC_LIST)
aux_source_directory(../../platform/cmodel/src/module_ctrl SRC_LIST)

add_library(isp ${SRC_LIST})

#target_compile_definitions(isp PRIVATE IGNORE_LOG_INFO IGNORE_LOG_DEBUG)

add_dependencies(isp GenerateHeader)

