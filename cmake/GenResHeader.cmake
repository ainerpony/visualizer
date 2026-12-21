function(gen_res_header BUNDLE_H_PATH RES_PATH)

file(WRITE "${BUNDLE_H_PATH}"
"#include <cstdint> // ${CMAKE_CURRENT_FUNCTION_LIST_FILE}:${CMAKE_CURRENT_LIST_LINE}
typedef struct {
    const char *file_path;
    size_t offset;
    size_t size;
} Resource; // ${CMAKE_CURRENT_FUNCTION_LIST_FILE}:${CMAKE_CURRENT_LIST_LINE}
"
)

file(APPEND "${BUNDLE_H_PATH}"
"
Resource resources[] = { // ${CMAKE_CURRENT_FUNCTION_LIST_FILE}:${CMAKE_CURRENT_LIST_LINE}
"
)
set(IDX 0)
set(OFFSET -1)
set(FILE_SIZE 0)
foreach(PATH IN LISTS RES_PATH)
    math(EXPR OFFSET "${OFFSET}+${FILE_SIZE} + 1")
    file(SIZE "${PATH}" FILE_SIZE)
    file(APPEND "${BUNDLE_H_PATH}"
    "   Resource{ \"${PATH}\", ${OFFSET}, ${FILE_SIZE} }, // ${CMAKE_CURRENT_FUNCTION_LIST_FILE}:${CMAKE_CURRENT_LIST_LINE}\n"
    )
    math(EXPR IDX "${IDX} + 1")
endforeach()
set(IDX 0)
file(APPEND "${BUNDLE_H_PATH}"
"}; // ${CMAKE_CURRENT_FUNCTION_LIST_FILE}:${CMAKE_CURRENT_LIST_LINE}\n
"
)

file(APPEND "${BUNDLE_H_PATH}"
"const unsigned char bundle[] = { // ${CMAKE_CURRENT_FUNCTION_LIST_FILE}:${CMAKE_CURRENT_LIST_LINE}\n"
)
foreach(PATH IN LISTS RES_PATH)
    file(READ "${PATH}" RES_CONTENT HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1, " FORMATTED_HEX "${RES_CONTENT}")
    string(APPEND FORMATTED_HEX "0x00, ")
    file(APPEND "${BUNDLE_H_PATH}"
        "    ${FORMATTED_HEX}\n"
    )
endforeach()
file(APPEND "${BUNDLE_H_PATH}"
"}; // ${CMAKE_CURRENT_FUNCTION_LIST_FILE}:${CMAKE_CURRENT_LIST_LINE}\n"
)

endfunction()