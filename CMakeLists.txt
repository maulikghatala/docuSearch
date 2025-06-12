cmake_minimum_required(VERSION 3.16)
project(DocuSearch CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_TESTING "Build tests" OFF)

find_package(Protobuf REQUIRED)
find_package(gRPC REQUIRED)

set(PROTO_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/proto")
set(GENERATED_PROTO_SRC_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

file(MAKE_DIRECTORY "${GENERATED_PROTO_SRC_DIR}")

set(DOCUSEARCH_PROTO "${PROTO_SRC_DIR}/docusearch.proto")

protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS "${DOCUSEARCH_PROTO}")
grpc_generate_cpp(GRPC_SRCS GRPC_HDRS "${DOCUSEARCH_PROTO}")

add_library(docusearch_proto
    ${PROTO_SRCS}
    ${GRPC_SRCS}
)

target_include_directories(docusearch_proto
    PUBLIC
        ${Protobuf_INCLUDE_DIRS}
        ${GENERATED_PROTO_SRC_DIR}
)

target_link_libraries(docusearch_proto
    PUBLIC
        gRPC::grpc++
        protobuf::libprotobuf
)

add_subdirectory(src)


