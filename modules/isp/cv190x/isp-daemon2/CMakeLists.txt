
include_directories(json_struct)

aux_source_directory(src SRC_LIST)
aux_source_directory(json_struct SRC_LIST)

add_custom_target(generate_tool_json
	COMMAND echo "Geneate tool json"
	COMMAND cd ../../../common/toolJsonGenerator && pwd && ./generate_toolJson.sh cv190x
	COMMENT "Executing custom command"
)

add_library(cvi_ispd2 ${SRC_LIST})
add_dependencies(cvi_ispd2 generate_tool_json)

