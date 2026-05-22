# High-Performance Asynchronous HTTP Web Server from Scratch

A production-grade, ultra-fast HTTP/1.1 web server built from scratch using **C++17** and the Linux **`epoll`** event loop subsystem. This project transitions from a traditional blocking multi-threaded model to a non-blocking asynchronous event-driven architecture, matching the core engineering paradigms used by software like Nginx and Node.js.

## 🚀 Architectural Design Shift

### Phase 1: Thread-Pool Concurrency (Blocking I/O)
Initially, the server utilized a master-worker concurrency pattern where an execution thread was assigned to handle an individual connection. While structured, this pattern suffers from scalability ceilings under heavy traffic due to thread stack memory footprints and OS thread context-switching overheads.

### Phase 2: Linux `epoll` Asynchronous Event Loop (Non-Blocking I/O)
To scale up to tens of thousands of concurrent connections, the architecture was upgraded to an **Asynchronous Event Loop** utilizing the Linux kernel's edge-triggered (`EPOLLET`) `epoll` notifications. Sockets are placed in a non-blocking mode via `fcntl`. The server runs on a single thread that remains completely unblocked, processing raw socket buffers only when the kernel notifies it that data is available to drain.

---

## 🛠️ Key Features Detailed

1. **Low-Level Socket Architecture:** Built cleanly over standard UNIX socket abstractions (`socket`, `bind`, `listen`, `accept`).
2. **Asynchronous I/O Engine:** Pure `epoll` implementation operating in Edge-Triggered mode to achieve maximized throughput.
3. **Advanced HTTP/1.1 Parser:** Converts text streams into structural abstraction primitives parsing HTTP Methods, Paths, Headers, and Content-Length bounded bodies.
4. **Static File Middleware:** Robust static file server handling asset rendering (`.html`, `.css`, `.js`, `.json`, `.png`, `.jpg`).
5. **Security Sandbox:** Implements strict directory traversal defense constraints (`../` tracking mitigations) to maintain server safety boundaries.
6. **Dynamic Routing System:** Offers rapid runtime key matching (`METHOD + /route`) for deploying microservices or REST API endpoints.

---

## 📁 Repository Structure

```text
HTTP Web Server/
├── HttpServer.hpp   # Server configuration & state definition headers
├── HttpServer.cpp   # Core epoll event loop, socket orchestration, and HTTP parsing
├── main.cpp         # Entry-point initialization, asset mocking, and custom route definitions
└── README.md        # Documentation and architectural breakdown