## DocuSearch Architecture and Deployment Notes

### Concurrency Model

- The gRPC C++ server uses a thread-pool model internally to handle concurrent requests.
- `InMemoryIndex` and `InMemoryStorage` use `std::shared_mutex` to support many concurrent readers
  and safe writes when documents are ingested.
- This means:
  - Many queries can execute in parallel without blocking each other.
  - Upload operations serialize writes to keep the index and storage consistent.

### Scaling and Distributed System Considerations

- **Horizontal scaling**:
  - The service is stateless *from the perspective of Kubernetes*: each pod holds its own in-memory
    index.
  - In a real distributed deployment, you would front this with:
    - A sharding or routing layer (e.g., by `document_id`) or
    - A shared index/storage backend (e.g., OpenSearch, DynamoDB, or a vector DB).
- **Kubernetes (EKS) deployment**:
  - `k8s/deployment.yaml` and `k8s/service.yaml` are written to be applied to a managed Kubernetes
    cluster (EKS on AWS was used in the original MS project using AWS credits).
  - The image reference in the deployment is designed to be swapped for an AWS ECR image.
- **Reliability**:
  - Deployment defines `readinessProbe` and `livenessProbe` on the gRPC port.
  - Resource requests/limits are set so the cluster scheduler can pack and auto-scale pods.

These files and notes are intended to reflect how the service was designed and deployed in a
cloud-native environment for a university/graduate-level project using AWS resources.


