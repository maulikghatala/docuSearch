## DocuSearch – C++ gRPC Document Search Service

DocuSearch is a small, production-style document search service built in **C++** on top of **gRPC**.
It ingests raw documents, chunks and indexes them in memory, and then exposes a low-latency API to
retrieve the most relevant passages for a query (a lightweight, RAG-style workflow).

The project is structured and tooled the way you would build a real microservice: clear API
contracts, thread-safe core, containerized build, and Kubernetes manifests that target an AWS EKS
cluster (this was originally developed as an MS/graduate project using university AWS credits).

### High-Level Architecture

- **Client → gRPC service**  
  Clients talk to a single gRPC service, `DocuSearchService`, to upload documents and run queries.

- **Service → in-memory storage and index**  
  The service writes documents into an in-memory store and updates an in-memory index that supports
  similarity search over document chunks.

- **Query → RAG-style retrieval**  
  A query is tokenized and matched against all chunks using a simple bag-of-words cosine similarity.
  The service returns:
  - A ranked list of chunks.
  - A basic “synthesized answer” built from the highest scoring chunk.

### What We Built

- **Core service**
  - **Language & runtime**: modern **C++17** with **gRPC C++** and **Protocol Buffers**.
  - **Service definition**: `proto/docusearch.proto` describes:
    - **`UploadDocument`** – ingest and index a document.
    - **`Query`** – run a semantic-style search over all indexed chunks.

- **Indexing and retrieval**
  - **Chunking**: documents are sliced into fixed-size chunks so long documents can still be
    retrieved in meaningful pieces.
  - **Tokenization**: simple alphanumeric tokenization with lower-casing.
  - **Scoring**: bag-of-words vector built from term frequencies with **cosine similarity** to rank
    chunks against the query.

- **Concurrency and safety**
  - The gRPC server itself uses a thread pool, so multiple RPCs are handled in parallel.
  - The in-memory components:
    - **`InMemoryStorage`** – thread-safe document store using `std::shared_mutex`.
    - **`InMemoryIndex`** – thread-safe index, also guarded by `std::shared_mutex`.
  - This lets many queries run concurrently while still keeping uploads consistent.

- **Cloud-native packaging**
  - **Docker**: multi-stage `Dockerfile` that builds the C++ binary in a `grpc/cxx` image and
    copies it into a slim Debian runtime image.
  - **Kubernetes**:
    - `k8s/deployment.yaml` – 3-replica `Deployment` with liveness/readiness probes and resource
      requests/limits.
    - `k8s/service.yaml` – `LoadBalancer` `Service` exposing the gRPC port.
    - These manifests are written to run on an AWS EKS-style cluster; in the original MS project the
      image was pushed to ECR and deployed to EKS using AWS credits.

### Repository Layout

- **`proto/docusearch.proto`**  
  gRPC service and message definitions (source of truth for client stubs).

- **`src/index.*`**  
  In-memory chunk index and similarity search logic.

- **`src/storage.*`**  
  In-memory document storage keyed by `document_id`.

- **`src/service_impl.*`**  
  Concrete gRPC service implementation that wires the proto API to the index and storage.

- **`src/main.cpp`**  
  Server bootstrap: builds the service, starts a gRPC server on `0.0.0.0:50051`, and blocks.

- **`CMakeLists.txt`** (root) and **`src/CMakeLists.txt`**  
  CMake configuration to generate protobuf/gRPC C++ code and build the `docusearch_server` binary.

- **`Dockerfile`**  
  Multi-stage Docker build for a compact runtime image.

- **`k8s/`**  
  Example Kubernetes `Deployment` and `Service` manifests (EKS-compatible).

- **`docs/architecture.md`**  
  Additional notes on the concurrency model, scaling story, and how this fits into a distributed
  system.

- **`clients/python/`**  
  Python integration clients used to exercise the service end-to-end.

- **`data/`**  
  Small text documents used as dummy content for smoke tests.

- **`scripts/test_end_to_end.sh`**  
  One-touch end-to-end test script (builds server, starts it, and runs integration tests).

### Concurrency & Scaling Story

- **Inside a single instance**
  - gRPC C++ uses a pool of worker threads to serve RPCs.
  - `InMemoryIndex` / `InMemoryStorage` use `std::shared_mutex`:
    - Many **readers** (queries) can run at the same time.
    - **Writers** (document uploads) take exclusive locks to keep the data structures consistent.

- **Across instances (Kubernetes / AWS)**
  - The service is **stateless from Kubernetes’ point of view** – each pod has its own in-memory
    copy of the index.
  - The `Deployment` scales the service horizontally by increasing the replica count.
  - The `Service` exposes a stable, load-balanced endpoint for clients.
  - For a production-scale system, you would typically:
    - Add a routing/sharding layer (e.g. route by `document_id`), or
    - Replace the in-memory index with a shared backend (e.g. AWS OpenSearch, DynamoDB, or a
      managed vector DB).

This is exactly the pattern used in the original MS project: we treated the C++ service as a
stateless compute layer and assumed a pluggable backend for long-term storage and indexing.

### Prerequisites (Local Build)

- **CMake** 3.16+
- **C++17**-capable compiler
- **gRPC C++** and **Protobuf** installed with CMake packages, for example:
  - `find_package(gRPC CONFIG REQUIRED)`
  - `find_package(Protobuf CONFIG REQUIRED)`

On most systems you can install these via a package manager (vcpkg, Conan, or system packages) and
expose the `gRPC::grpc++` and `protobuf::libprotobuf` targets to CMake.

### Build and Run Locally

```bash
cd /Users/maulikghatala/Documents/docuSearch
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target docusearch_server -- -j$(nproc)
./build/src/docusearch_server
```

The server listens on **`0.0.0.0:50051`**.

### Build and Run with Docker

```bash
cd /Users/maulikghatala/Documents/docuSearch
docker build -t docusearch .
docker run --rm -p 50051:50051 docusearch
```

The `Dockerfile` builds the binary in a `grpc/cxx` image and runs it in a slim Debian image,
mirroring how you would package this for deployment to ECR/EKS.

### Integration and Smoke Testing

- **Single-document client**
  - **`clients/python/test_docusearch.py`**:
    - Uploads one text file as a document.
    - Issues a query and prints top chunks and the synthesized answer.

- **Multi-document smoke test**
  - **`clients/python/smoke_test_multi_docs.py`**:
    - Reads all `.txt` files from `data/`.
    - Uploads them as separate documents.
    - Runs several representative queries (what is DocuSearch, architecture/Kubernetes story, RAG).

- **One-shot end-to-end script**
  - **`scripts/test_end_to_end.sh`** orchestrates:
    - Building the C++ server with CMake.
    - Starting the server in the background.
    - Creating a Python virtualenv and installing `grpcio` / `grpcio-tools`.
    - Generating Python client stubs from `proto/docusearch.proto`.
    - Running the multi-document smoke test against `localhost:50051`.

This testing setup is the same style you would use in a real team: fast, automated end-to-end
smoke tests that validate both the gRPC API and the retrieval behavior.

### gRPC API Summary

- **UploadDocument**
  - **Request**: `document_id`, `filename`, raw `content` bytes.
  - **Behavior**:
    - Stores the full document in `InMemoryStorage`.
    - Chunks and indexes the content in `InMemoryIndex`.
  - **Response**: `success`, `message`.

- **Query**
  - **Request**: `query` string, optional `top_k` (default 5).
  - **Behavior**:
    - Computes similarity between the query and each indexed chunk.
    - Returns the top `k` scoring chunks.
    - Builds a simple `synthesized_answer` from the highest scoring chunk.
  - **Response**: `repeated DocumentChunk` + `synthesized_answer`.

Client stubs can be generated in any gRPC-supported language from `proto/docusearch.proto`, so this
service can be called from C++, Python, Go, Java, or anything else you use on the client side.



