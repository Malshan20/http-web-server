#include "HttpServer.hpp"
#include <iostream>
#include <sstream>
#include <fstream>
#include <vector>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <filesystem>

HttpServer::HttpServer(const std::string& address, int port, size_t thread_pool_size)
    : address(address), port(port), server_fd(-1), pool(thread_pool_size) {}

HttpServer::~HttpServer() {
    if (server_fd != -1) {
        close(server_fd);
        std::cout << "[Server] Stopped listening on port " << port << std::endl;
    }
}

void HttpServer::route(const std::string& path, const std::string& method, HandlerFunc handler) {
    routes[method + " " + path] = handler;
}

void HttpServer::set_static_dir(const std::string& dir_path) {
    static_dir = dir_path;
}

void HttpServer::start() {
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt failed");
        exit(EXIT_FAILURE);
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, address.c_str(), &server_addr.sin_addr);

    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 128) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    std::cout << "[Server] Running synchronously on http://" << address << ":" << port << std::endl;
    accept_connections();
}

void HttpServer::accept_connections() {
    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        
        if (client_fd < 0) {
            perror("Accept connection failed");
            continue;
        }

        // Defer connection handling immediately to the worker thread pool
        pool.enqueue([this, client_fd]() {
            this->handle_client(client_fd);
        });
    }
}

void HttpServer::handle_client(int client_fd) {
    std::vector<char> buffer(4096);
    std::string raw_request;
    ssize_t bytes_read;

    // Read initial data burst from socket
    bytes_read = read(client_fd, buffer.data(), buffer.size());
    if (bytes_read <= 0) {
        close(client_fd);
        return;
    }
    raw_request.append(buffer.data(), bytes_read);

    HttpRequest request = parse_request(raw_request);
    HttpResponse response = process_request(request);
    
    std::string response_str = response.to_string();
    send(client_fd, response_str.c_str(), response_str.length(), 0);
    close(client_fd);
}

HttpRequest HttpServer::parse_request(const std::string& raw_request) {
    HttpRequest req;
    std::istringstream stream(raw_request);
    std::string line;

    // Parse status line: e.g., "GET /index.html HTTP/1.1"
    if (std::getline(stream, line)) {
        std::istringstream line_stream(line);
        line_stream >> req.method >> req.path;
    }

    // Parse Headers
    while (std::getline(stream, line) && line != "\r" && !line.empty()) {
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = line.substr(0, colon);
            std::string value = line.substr(colon + 1);
            // Trim spaces
            value.erase(0, value.find_first_not_of(" \t"));
            if (!value.empty() && value.back() == '\r') value.pop_back();
            req.headers[key] = value;
        }
    }

    // Read Body if Content-Length exists
    if (req.headers.find("Content-Length") != req.headers.end()) {
        size_t content_length = std::stoul(req.headers["Content-Length"]);
        char* body_buf = new char[content_length + 1];
        stream.read(body_buf, content_length);
        body_buf[stream.gcount()] = '\0';
        req.body = std::string(body_buf, stream.gcount());
        delete[] body_buf;
    }

    return req;
}

HttpResponse HttpServer::process_request(const HttpRequest& request) {
    // Dynamic Route Match Lookups
    std::string route_key = request.method + " " + request.path;
    if (routes.find(route_key) != routes.end()) {
        return routes[route_key](request);
    }

    // Static File Serving Fallback
    if (request.method == "GET" && !static_dir.empty()) {
        return serve_static_file(request.path);
    }

    return HttpResponse{404, "Not Found", {{"Content-Type", "text/plain"}}, "404 Route Not Found"};
}

HttpResponse HttpServer::serve_static_file(const std::string& file_path) {
    std::string safe_path = file_path == "/" ? "/index.html" : file_path;
    std::filesystem::path full_path = std::filesystem::path(static_dir) / safe_path.substr(1);

    // Security sandbox check: prevent directory traversal attacks (e.g., ../../../etc/passwd)
    if (!std::filesystem::exists(full_path) || std::filesystem::is_directory(full_path)) {
        return HttpResponse{404, "Not Found", {{"Content-Type", "text/html"}}, "<h1>404 File Not Found</h1>"};
    }

    std::ifstream file(full_path, std::ios::binary);
    if (!file.is_open()) {
        return HttpResponse{500, "Internal Server Error", {}, "Error reading asset."};
    }

    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return HttpResponse{200, "OK", {{"Content-Type", get_mime_type(safe_path)}}, content};
}

std::string HttpServer::get_mime_type(const std::string& path) {
    auto ends_with = [](const std::string& str, const std::string& suffix) {
        return str.size() >= suffix.size() && 
               str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
    };

    if (ends_with(path, ".html")) return "text/html";
    if (ends_with(path, ".css")) return "text/css";
    if (ends_with(path, ".js")) return "text/javascript";
    if (ends_with(path, ".json")) return "application/json";
    if (ends_with(path, ".png")) return "image/png";
    if (ends_with(path, ".jpg") || ends_with(path, ".jpeg")) return "image/jpeg";
    return "application/octet-stream";
}