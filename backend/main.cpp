// BrewTech Smart Cafe  HTTP Server
// Single-threaded, raw-socket HTTP/1.1 server di port 8080.
// Tanpa library eksternal.  Cara kompilasi (MSYS2 UCRT64):
// g++ -stdc++17 -O2 -Wall -o cafe_server main.cpp -lws2_32

#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  typedef int socklen_t;
  #define CLOSE_SOCKET(s) closesocket(s)
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #define SOCKET int
  #define INVALID_SOCKET (-1)
  #define SOCKET_ERROR   (-1)
  #define CLOSE_SOCKET(s) close(s)
#endif

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>

#include "server.h"   // CafeSystem (includes order.h, barista.h, queue.h, stack.h)

// Konstanta 
static const int PORT        = 8080;
static const int BACKLOG     = 16;
static const int RECV_BUF    = 8192;

// Global CafeSystem instance 
static CafeSystem cafe;

// Fungsi Helper String 
static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Pengekstrak field JSON Sederhana 
// Mencari kemunculan pertama "key":"value" atau "key":number dalam string JSON.
static std::string jsonGetString(const std::string& json, const std::string& key) {
    std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return "";
    pos += needle.size();
    // skip whitespace and colon
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == ':')) ++pos;
    if (pos >= json.size()) return "";
    if (json[pos] == '"') {
        ++pos;
        std::string val;
        while (pos < json.size() && json[pos] != '"') {
            if (json[pos] == '\\' && pos + 1 < json.size()) {
                ++pos;
                switch (json[pos]) {
                    case '"':  val += '"';  break;
                    case '\\': val += '\\'; break;
                    case 'n':  val += '\n'; break;
                    case 'r':  val += '\r'; break;
                    case 't':  val += '\t'; break;
                    default:   val += json[pos]; break;
                }
            } else {
                val += json[pos];
            }
            ++pos;
        }
        return val;
    }
    // number / bool
    size_t end = pos;
    while (end < json.size() && json[end] != ',' && json[end] != '}' && json[end] != ']')
        ++end;
    return trim(json.substr(pos, end - pos));
}

// Parsing array items dari JSON body 
// Format yang diharapkan: "items":[{"name":"...","price":28000},...]
static std::vector<OrderItem> parseItems(const std::string& body) {
    std::vector<OrderItem> items;
    size_t arrStart = body.find("\"items\"");
    if (arrStart == std::string::npos) return items;
    arrStart = body.find('[', arrStart);
    if (arrStart == std::string::npos) return items;
    size_t arrEnd = body.find(']', arrStart);
    if (arrEnd == std::string::npos) return items;

    std::string arr = body.substr(arrStart + 1, arrEnd - arrStart - 1);

    // Split by object boundaries
    size_t pos = 0;
    while (pos < arr.size()) {
        size_t objStart = arr.find('{', pos);
        if (objStart == std::string::npos) break;
        size_t objEnd = arr.find('}', objStart);
        if (objEnd == std::string::npos) break;
        std::string obj = arr.substr(objStart, objEnd - objStart + 1);

        OrderItem item;
        item.name  = jsonGetString(obj, "name");
        std::string priceStr = jsonGetString(obj, "price");
        item.price = priceStr.empty() ? 0.0 : std::stod(priceStr);

        if (!item.name.empty()) items.push_back(item);
        pos = objEnd + 1;
    }
    return items;
}

// HTTP response builder 
static std::string buildResponse(int code, const std::string& body,
                                  const std::string& contentType = "application/json") {
    std::string status;
    switch (code) {
        case 200: status = "200 OK";          break;
        case 204: status = "204 No Content";  break;
        case 400: status = "400 Bad Request"; break;
        case 404: status = "404 Not Found";   break;
        case 405: status = "405 Method Not Allowed"; break;
        default:  status = "500 Internal Server Error"; break;
    }

    std::ostringstream ss;
    ss << "HTTP/1.1 " << status << "\r\n";
    ss << "Content-Type: " << contentType << "; charset=utf-8\r\n";
    ss << "Content-Length: " << body.size() << "\r\n";
    ss << "Access-Control-Allow-Origin: *\r\n";
    ss << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    ss << "Access-Control-Allow-Headers: Content-Type\r\n";
    ss << "Connection: close\r\n";
    ss << "\r\n";
    ss << body;
    return ss.str();
}

// Handler Rute (Route Handler) 
static std::string handleRequest(const std::string& method,
                                  const std::string& path,
                                  const std::string& body) {
    // CORS preflight
    if (method == "OPTIONS") {
        return buildResponse(204, "");
    }

    // GET /api/state
    if (method == "GET" && path == "/api/state") {
        return buildResponse(200, cafe.getState());
    }

    // GET /api/stats
    if (method == "GET" && path == "/api/stats") {
        return buildResponse(200, cafe.getStats());
    }

    // POST /api/order
    if (method == "POST" && path == "/api/order") {
        std::vector<OrderItem> items = parseItems(body);
        if (items.empty()) {
            return buildResponse(400, "{\"error\":\"No items provided\"}");
        }
        std::string typeStr = jsonGetString(body, "type");
        OrderType otype = (typeStr == "To Go") ? OrderType::ToGo : OrderType::DineIn;
        std::string result = cafe.placeOrder(items, otype);
        return buildResponse(200, result);
    }

    // POST /api/process
    if (method == "POST" && path == "/api/process") {
        std::string orderId = jsonGetString(body, "orderId");
        if (orderId.empty()) {
            return buildResponse(400, "{\"error\":\"orderId required\"}");
        }
        bool ok = cafe.processOrder(orderId);
        if (!ok) {
            return buildResponse(400, "{\"error\":\"Order not found or not processable\"}");
        }
        return buildResponse(200, "{\"success\":true}");
    }

    // POST /api/undo
    if (method == "POST" && path == "/api/undo") {
        return buildResponse(200, cafe.undoLastOrder());
    }

    return buildResponse(404, "{\"error\":\"Not found\"}");
}

// Parsing HTTP request mentah 
static void parseRequest(const std::string& raw,
                          std::string& method,
                          std::string& path,
                          std::string& body) {
    method.clear(); path.clear(); body.clear();

    size_t lineEnd = raw.find("\r\n");
    if (lineEnd == std::string::npos) lineEnd = raw.find('\n');
    if (lineEnd == std::string::npos) return;

    std::string requestLine = raw.substr(0, lineEnd);
    std::istringstream rl(requestLine);
    std::string httpVer;
    rl >> method >> path >> httpVer;

    // Find header/body separator (\r\n\r\n or \n\n)
    size_t sep = raw.find("\r\n\r\n");
    if (sep != std::string::npos) {
        body = raw.substr(sep + 4);
    } else {
        sep = raw.find("\n\n");
        if (sep != std::string::npos) {
            body = raw.substr(sep + 2);
        }
    }
}

// Main 
int main() {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }
#endif

    SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSock == INVALID_SOCKET) {
        fprintf(stderr, "socket() failed\n");
        return 1;
    }

    // Allow port reuse
    int opt = 1;
#ifdef _WIN32
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR,
               (const char*)&opt, sizeof(opt));
#else
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(PORT);

    if (bind(serverSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        fprintf(stderr, "bind() failed on port %d\n", PORT);
        CLOSE_SOCKET(serverSock);
        return 1;
    }

    if (listen(serverSock, BACKLOG) == SOCKET_ERROR) {
        fprintf(stderr, "listen() failed\n");
        CLOSE_SOCKET(serverSock);
        return 1;
    }

    printf("==============================================\n");
    printf("  BrewTech Smart Cafe — Backend Server\n");
    printf("  Listening on http://localhost:%d\n", PORT);
    printf("  Press Ctrl+C to stop.\n");
    printf("==============================================\n");
    fflush(stdout);

    // Loop Penerimaan Koneksi (Accept Loop) 
    while (true) {
        sockaddr_in clientAddr{};
        socklen_t   clientLen = sizeof(clientAddr);
        SOCKET clientSock = accept(serverSock, (sockaddr*)&clientAddr, &clientLen);
        if (clientSock == INVALID_SOCKET) continue;

        // Receive request (read until we have headers + full body)
        char buf[RECV_BUF];
        std::string raw;
        int received;

        // Read until we have the full HTTP request.
        // For small requests (all our API calls), one recv is enough.
        // We keep reading if the buffer was completely filled.
        do {
            received = recv(clientSock, buf, sizeof(buf) - 1, 0);
            if (received > 0) {
                buf[received] = '\0';
                raw += buf;
            }
        } while (received == (int)(sizeof(buf) - 1));

        // Parse & handle
        std::string method, path, body;
        parseRequest(raw, method, path, body);

        std::string response;
        if (method.empty()) {
            response = buildResponse(400, "{\"error\":\"Bad request\"}");
        } else {
            response = handleRequest(method, path, body);
        }

        // Send response
        const char* ptr = response.c_str();
        int remaining   = (int)response.size();
        while (remaining > 0) {
            int sent = send(clientSock, ptr, remaining, 0);
            if (sent <= 0) break;
            ptr       += sent;
            remaining -= sent;
        }

        CLOSE_SOCKET(clientSock);
    }

    CLOSE_SOCKET(serverSock);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
