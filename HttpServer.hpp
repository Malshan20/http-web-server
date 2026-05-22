#ifndef HTTP_SERVER_HPP
#define HTTP_SERVER_HPP

#include <string>
#include <unordered_map>
#include <functional>
#include "ThreadPool.hpp"

struct HttpRequest {
    std::string method;
    std::string path;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
};

struct HttpResponse {
    int status_code;
    std::string status_message;
    std::unordered_map<std::string, std::string> headers;
    std::string body;

    std::string to_string() const {
        std::string res = "HTTP/1.1 " + std::to_string(status_code) + " " + status_message + "\r\n";
        for (const auto& [key, value] : headers) {
            res += key + ": " + value + "\r\n";
        }
        res += "Content-Length: " + std::to_string(body.length()) + "\r\n";
        res += "\r\n" + body;
        return res;
    }
};

using HandlerFunc = std::function<HttpResponse(const HttpRequest&)>;

class HttpServer {
public:
    HttpServer(const std::string& address, int port, size_t thread_pool_size);
    ~HttpServer();
    
    void start();
    void route(const std::string& path, const std::string& method, HandlerFunc handler);
    void set_static_dir(const std::string& dir_path);

private:
    std::string address;
    int port;
    int server_fd;
    ThreadPool pool;
    std::string static_dir;
    
    // Key format: "METHOD /path"
    std::unordered_map<std::string, HandlerFunc> routes;

    void accept_connections();
    void handle_client(int client_fd);
    HttpRequest parse_request(const std::string& raw_request);
    HttpResponse process_request(const HttpRequest& request);
    HttpResponse serve_static_file(const std::string& file_path);
    std::string get_mime_type(const std::string& path);
};

#endif