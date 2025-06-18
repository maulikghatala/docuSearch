import glob
import os
import sys

import grpc

from proto import docusearch_pb2, docusearch_pb2_grpc


def upload_all_documents(stub, data_dir: str) -> None:
    pattern = os.path.join(data_dir, "*.txt")
    for idx, path in enumerate(sorted(glob.glob(pattern)), start=1):
        with open(path, "rb") as f:
            content = f.read()
        doc_id = f"doc{idx}"
        print(f"Uploading {path} as {doc_id}")
        req = docusearch_pb2.UploadDocumentRequest(
            document_id=doc_id,
            filename=os.path.basename(path),
            content=content,
        )
        resp = stub.UploadDocument(req)
        print("  ->", resp.success, resp.message)


def run_queries(stub) -> None:
    queries = [
        "What is DocuSearch?",
        "How does the architecture scale on Kubernetes?",
        "What is RAG and how is it approximated here?",
    ]
    for q in queries:
        print("\n=== Query:", q)
        req = docusearch_pb2.QueryRequest(query=q, top_k=3)
        resp = stub.Query(req)
        print("Synthesized answer:\n", resp.synthesized_answer)
        print("Top chunks:")
        for c in resp.chunks:
            print(f"- [{c.score:.3f}] {c.document_id}#{c.chunk_id}: {c.text[:120]}...")


def main() -> None:
    if len(sys.argv) < 3:
        print("Usage: python smoke_test_multi_docs.py <server_address> <data_dir>")
        print("Example: python smoke_test_multi_docs.py localhost:50051 ../../data")
        sys.exit(1)

    server_addr = sys.argv[1]
    data_dir = sys.argv[2]

    channel = grpc.insecure_channel(server_addr)
    stub = docusearch_pb2_grpc.DocuSearchServiceStub(channel)

    upload_all_documents(stub, data_dir)
    run_queries(stub)


if __name__ == "__main__":
    main()


