#include "HttpServer.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>

void create_mock_web_assets() {
    std::filesystem::create_directory("www");
    
    std::ofstream html("www/index.html");
    html << "<!DOCTYPE html><html><head><link rel='stylesheet' href='style.css'></head>"
         << "<body><h1>Hello from C++ High Performance Server</h1>"
         << "<p>Static file resolution system functional!</p></body></html>";

    std::ofstream css("www/style.css");
    css << "body { font-family: sans-serif; background: #f0f2f5; text-align: center; padding-top: 50px; }\n"
        << "h1 { color: #1a73e8; }";
}

int main() {
    // Scaffold system environments
    create_mock_web_assets();

    // Spawn server bound to localhost loopback on Port 8080 with 4 worker threads
    HttpServer server("127.0.0.1", 8080, 4);

    // Point the static asset middleware layer to our sandbox folder
    server.set_static_dir("www");

    // Declare a Dynamic REST JSON API Endpoint Route 
    server.route("/api/status", "GET", [](const HttpRequest& req) {
        HttpResponse res;
        res.status_code = 200;
        res.status_message = "OK";
        res.headers["Content-Type"] = "application/json";
        res.body = "{\"status\":\"healthy\",\"engine\":\"C++17 ThreadPool\",\"uptime\":\"nominal\"}";
        return res;
    });

    // Declare a Echo POST route handler parsing incoming request payload strings
    server.route("/api/echo", "POST", [](const HttpRequest& req) {
        HttpResponse res;
        res.status_code = 200;
        res.status_message = "OK";
        res.headers["Content-Type"] = "text/plain";
        res.body = "Server received payload data: " + req.body;
        return res;
    });

    server.start();
    return 0;
}