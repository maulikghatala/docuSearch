#include "service_impl.h"

#include <sstream>

using ::docusearch::v1::DocumentChunk;
using ::docusearch::v1::QueryRequest;
using ::docusearch::v1::QueryResponse;
using ::docusearch::v1::UploadDocumentRequest;
using ::docusearch::v1::UploadDocumentResponse;

DocuSearchServiceImpl::DocuSearchServiceImpl(std::shared_ptr<InMemoryIndex> index,
                                             std::shared_ptr<InMemoryStorage> storage)
    : index_(std::move(index)), storage_(std::move(storage)) {}

::grpc::Status DocuSearchServiceImpl::UploadDocument(
    ::grpc::ServerContext*,
    const UploadDocumentRequest* request,
    UploadDocumentResponse* response) {
    if (request->document_id().empty()) {
        response->set_success(false);
        response->set_message("document_id must be provided");
        return ::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "missing document_id");
    }

    const std::string content = request->content();

    storage_->put(request->document_id(), content);
    index_->add_document(request->document_id(), content);

    response->set_success(true);
    response->set_message("document uploaded");
    return ::grpc::Status::OK;
}

::grpc::Status DocuSearchServiceImpl::Query(
    ::grpc::ServerContext*,
    const QueryRequest* request,
    QueryResponse* response) {
    if (request->query().empty()) {
        return ::grpc::Status(::grpc::StatusCode::INVALID_ARGUMENT, "query must not be empty");
    }

    int top_k = request->top_k() > 0 ? request->top_k() : 5;
    auto results = index_->query(request->query(), top_k);

    std::ostringstream synthesized;
    bool first = true;

    for (const auto& r : results) {
        DocumentChunk* chunk = response->add_chunks();
        chunk->set_document_id(r.chunk.document_id);
        chunk->set_chunk_id(r.chunk.chunk_id);
        chunk->set_text(r.chunk.text);
        chunk->set_score(r.score);

        if (first) {
            synthesized << r.chunk.text;
            first = false;
        }
    }

    response->set_synthesized_answer(synthesized.str());
    return ::grpc::Status::OK;
}


