add_library(docusearch_core
    index.cpp
    storage.cpp
)

target_include_directories(docusearch_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(docusearch_core
    PUBLIC
        docusearch_proto
)

add_executable(docusearch_server
    main.cpp
    service_impl.cpp
)

target_link_libraries(docusearch_server
    PRIVATE
        docusearch_core
        docusearch_proto
        gRPC::grpc++
)


