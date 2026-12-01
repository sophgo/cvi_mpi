
include_directories(./inc)

aux_source_directory(./src SRC_LIST)

add_library(isp_algo ${SRC_LIST})

#target_compile_definitions(isp_algo PRIVATE IGNORE_LOG_INFO IGNORE_LOG_DEBUG)
