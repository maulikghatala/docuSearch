import base64
import sys

import grpc

from proto import docusearch_pb2, docusearch_pb2_grpc


def upload_document(stub, document_id: str, filename: str, content: bytes) -> None:
    req = docusearch_pb2.UploadDocumentRequest(
        document_id=document_id,
        filename=filename,
        content=content,
    )
    resp = stub.UploadDocument(req)
    print("UploadDocument:", resp.success, resp.message)


def query(stub, text: str, top_k: int = 5) -> None:
    req = docusearch_pb2.QueryRequest(query=text, top_k=top_k)
    resp = stub.Query(req)
    print("Query synthesized_answer:\n", resp.synthesized_answer)
    print("\nTop chunks:")
    for c in resp.chunks:
        print(f"- [{c.score:.3f}] {c.document_id}#{c.chunk_id}: {c.text[:120]}...")


def main() -> None:
    if len(sys.argv) < 3:
        print("Usage: python test_docusearch.py <server_address> <path_to_text_file>")
        print("Example: python test_docusearch.py localhost:50051 sample.txt")
        sys.exit(1)

    server_addr = sys.argv[1]
    path = sys.argv[2]

    with open(path, "rb") as f:
        content = f.read()

    channel = grpc.insecure_channel(server_addr)
    stub = docusearch_pb2_grpc.DocuSearchServiceStub(channel)

    upload_document(stub, document_id="doc1", filename=path, content=content)
    query(stub, text="test query", top_k=3)


if __name__ == "__main__":
    main()


