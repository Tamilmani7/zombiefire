#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <thread>
#include <algorithm>

#pragma comment(lib, "Ws2_32.lib")

using namespace std;

string get_content_type(const string& path) {
    if (path.find(".html") != string::npos) return "text/html";
    if (path.find(".css") != string::npos) return "text/css";
    if (path.find(".js") != string::npos) return "application/javascript";
    if (path.find(".png") != string::npos) return "image/png";
    if (path.find(".jpg") != string::npos || path.find(".jpeg") != string::npos) return "image/jpeg";
    if (path.find(".gif") != string::npos) return "image/gif";
    if (path.find(".svg") != string::npos) return "image/svg+xml";
    if (path.find(".ico") != string::npos) return "image/x-icon";
    if (path.find(".json") != string::npos) return "application/json";
    return "application/octet-stream";
}

void handle_client(SOCKET clientSocket) {
    char buffer[8192];
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived <= 0) {
        closesocket(clientSocket);
        return;
    }
    buffer[bytesReceived] = '\0';
    
    string request(buffer);
    string method, path, version, body;
    
    // Simple Request Header/Body Parsing
    size_t bodyPos = request.find("\r\n\r\n");
    if (bodyPos != string::npos) {
        body = request.substr(bodyPos + 4);
    }

    istringstream iss(request);
    iss >> method >> path >> version;

    cout << "[" << method << "] " << path << endl;

    if (path == "/" || path == "") path = "/index.html";

    // API Endpoint Handlers
    if (path.find("/api/") == 0) {
        string response_body;
        if (path == "/api/login") {
            cout << "Login request: " << body << endl;
            response_body = "{\"status\":\"success\", \"message\":\"Logged in to C++ Backend\"}";
        } else if (path == "/api/progress") {
            cout << "Progress received: " << body << endl;
            response_body = "{\"status\":\"success\", \"saved\":true}";
        } else {
            response_body = "{\"status\":\"error\", \"message\":\"Endpoint not found\"}";
        }

        ostringstream response;
        response << "HTTP/1.1 200 OK\r\n"
                 << "Content-Type: application/json\r\n"
                 << "Access-Control-Allow-Origin: *\r\n"
                 << "Content-Length: " << response_body.length() << "\r\n"
                 << "Connection: close\r\n\r\n"
                 << response_body;
        send(clientSocket, response.str().c_str(), (int)response.str().length(), 0);
    } else {
        // Serve static files from 'public' directory
        string cleanPath = path;
        size_t queryPos = cleanPath.find('?');
        if (queryPos != string::npos) cleanPath = cleanPath.substr(0, queryPos);

        string full_path = "public" + cleanPath;
        ifstream file(full_path, ios::binary);
        
        if (file.is_open()) {
            ostringstream ss;
            ss << file.rdbuf();
            string file_content = ss.str();
            string content_type = get_content_type(cleanPath);
            
            ostringstream response;
            response << "HTTP/1.1 200 OK\r\n"
                     << "Content-Type: " << content_type << "\r\n"
                     << "Content-Length: " << file_content.length() << "\r\n"
                     << "Connection: close\r\n\r\n"
                     << file_content;
            send(clientSocket, response.str().c_str(), (int)response.str().length(), 0);
        } else {
            // 404 - Fallback to index.html for SPA if it looks like a route (doesn't contain a dot)
            if (cleanPath.find('.') == string::npos) {
                ifstream indexFile("public/index.html", ios::binary);
                if (indexFile.is_open()) {
                    ostringstream ss;
                    ss << indexFile.rdbuf();
                    string body_content = ss.str();
                    ostringstream response;
                    response << "HTTP/1.1 200 OK\r\n"
                             << "Content-Type: text/html\r\n"
                             << "Content-Length: " << body_content.length() << "\r\n"
                             << "Connection: close\r\n\r\n"
                             << body_content;
                    send(clientSocket, response.str().c_str(), (int)response.str().length(), 0);
                    closesocket(clientSocket);
                    return;
                }
            }

            string error_body = "404 Not Found";
            ostringstream response;
            response << "HTTP/1.1 404 Not Found\r\n"
                     << "Content-Type: text/plain\r\n"
                     << "Content-Length: " << error_body.length() << "\r\n"
                     << "Connection: close\r\n\r\n"
                     << error_body;
            send(clientSocket, response.str().c_str(), (int)response.str().length(), 0);
        }
    }
    closesocket(clientSocket);
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "WSAStartup failed." << endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cerr << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress;
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(8080);

    if (bind(serverSocket, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) == SOCKET_ERROR) {
        cerr << "Bind failed on port 8080." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        cerr << "Listen failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "========================================" << endl;
    cout << "🚀 C++ GAME BACKEND RUNNING" << endl;
    cout << "Server listening on http://localhost:8080" << endl;
    cout << "========================================" << endl;

    while (true) {
        SOCKET clientSocket = accept(serverSocket, nullptr, nullptr);
        if (clientSocket != INVALID_SOCKET) {
            // Handle client in a new thread
            thread(handle_client, clientSocket).detach();
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
