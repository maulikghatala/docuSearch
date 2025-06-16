#pragma once

#include <memory>

#include <grpcpp/grpcpp.h>

#include "index.h"
#include "storage.h"
#include "docusearch.grpc.pb.h"

class DocuSearchServiceImpl final : public docusearch::v1::DocuSearchService::Service {
public:
    DocuSearchServiceImpl(std::shared_ptr<InMemoryIndex> index,
                          std::shared_ptr<InMemoryStorage> storage);

    ::grpc::Status UploadDocument(::grpc::ServerContext* context,
                                  const ::docusearch::v1::UploadDocumentRequest* request,
                                  ::docusearch::v1::UploadDocumentResponse* response) override;

    ::grpc::Status Query(::grpc::ServerContext* context,
                         const ::docusearch::v1::QueryRequest* request,
                         ::docusearch::v1::QueryResponse* response) override;

private:
    std::shared_ptr<InMemoryIndex> index_;
    std::shared_ptr<InMemoryStorage> storage_;
};


