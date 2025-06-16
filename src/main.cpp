#include <iostream>
#include <memory>
#include <string>

#include <grpcpp/grpcpp.h>

#include "index.h"
#include "service_impl.h"
#include "storage.h"

int main(int argc, char** argv) {
    const std::string server_address = "0.0.0.0:50051";

    auto index = std::make_shared<InMemoryIndex>();
    auto storage = std::make_shared<InMemoryStorage>();

    DocuSearchServiceImpl service(index, storage);

    grpc::ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);

    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    if (!server) {
        std::cerr << "Failed to start gRPC server" << std::endl;
        return 1;
    }

    std::cout << "DocuSearch server listening on " << server_address << std::endl;
    server->Wait();
    return 0;
}


