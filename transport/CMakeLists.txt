add_library(cppchat-transport
    PUBLIC
)
add_library(cppchat::transport ALIAS cppchat-transport)

target_include_directories(cppchat-transport
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_BINARY_DIR}
)

target_link_libraries(cppchat-transport
    PUBLIC
        cppchat::protocol
)
