#pragma once
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <cstring>
#include "Util.h"
#include "Hospital.h"
using namespace std;

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
typedef SOCKET Sock;
#define CLOSE_SOCKET closesocket
#define BAD_SOCKET INVALID_SOCKET
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
typedef int Sock;
#define CLOSE_SOCKET close
#define BAD_SOCKET (-1)
#endif

class Server {
private:
    int port;
    Hospital& hospital;

    string getContentType(string path) {
        size_t dot = path.rfind('.');
        string extension = (dot == string::npos) ? "" : path.substr(dot);

        if (extension == ".html") return "text/html; charset=utf-8";
        if (extension == ".css")  return "text/css; charset=utf-8";
        if (extension == ".js")   return "application/javascript; charset=utf-8";
        return "text/plain; charset=utf-8";
    }

    void sendAll(Sock client, string data) {
        int sent = 0;
        int total = (int)data.length();
        while (sent < total) {
            int count = send(client, data.c_str() + sent, total - sent, 0);
            if (count <= 0) {
                break;
            }
            sent += count;
        }
    }

    void sendReply(Sock client, string status, string type, string body) {
        string header = "HTTP/1.1 " + status + "\r\n"
            + "Content-Type: " + type + "\r\n"
            + "Content-Length: " + to_string(body.length()) + "\r\n"
            + "Cache-Control: no-store\r\n"
            + "Connection: close\r\n\r\n";
        sendAll(client, header + body);
    }

    void serveFile(Sock client, string path) {
        if (path == "/") {
            path = "/index.html";
        }
        if (path.find("..") != string::npos) {
            sendReply(client, "403 Forbidden", "text/plain", "Forbidden");
            return;
        }

        ifstream file(("web" + path).c_str(), ios::binary);
        if (!file) {
            sendReply(client, "404 Not Found", "text/plain", "Not found");
            return;
        }

        stringstream content;
        content << file.rdbuf();
        sendReply(client, "200 OK", getContentType(path), content.str());
    }

    void handleClient(Sock client) {
        string raw = "";
        char buffer[4096];
        size_t headerEnd = string::npos;

        while (headerEnd == string::npos) {
            int received = recv(client, buffer, (int)sizeof(buffer), 0);
            if (received <= 0) {
                break;
            }
            raw.append(buffer, received);
            headerEnd = raw.find("\r\n\r\n");
        }

        if (headerEnd == string::npos) {
            CLOSE_SOCKET(client);
            return;
        }

        string head = raw.substr(0, headerEnd);
        string body = raw.substr(headerEnd + 4);

        int contentLength = 0;
        size_t position = toLowerText(head).find("content-length:");
        if (position != string::npos) {
            contentLength = atoi(head.c_str() + position + 15);
        }

        while ((int)body.length() < contentLength) {
            int received = recv(client, buffer, (int)sizeof(buffer), 0);
            if (received <= 0) {
                break;
            }
            body.append(buffer, received);
        }

        istringstream firstLine(head);
        string method = "";
        string target = "";
        firstLine >> method >> target;

        string path = target;
        string data = "";
        size_t question = target.find('?');
        if (question != string::npos) {
            path = target.substr(0, question);
            data = target.substr(question + 1);
        }
        if (method == "POST") {
            data = body.substr(0, contentLength);
        }

        if (path.substr(0, 5) == "/api/") {
            sendReply(client, "200 OK", "text/plain; charset=utf-8", hospital.handleApi(method, path, data));
        }
        else if (method == "GET") {
            serveFile(client, path);
        }
        else {
            sendReply(client, "404 Not Found", "text/plain", "Not found");
        }

        CLOSE_SOCKET(client);
    }

public:
    Server(int portNumber, Hospital& hospitalRef) : port(portNumber), hospital(hospitalRef) {}

    int run() {
#ifdef _WIN32
        WSADATA wsaData;
        WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
        Sock server = socket(AF_INET, SOCK_STREAM, 0);
        if (server == BAD_SOCKET) {
            cout << "Could not create socket." << endl;
            return 1;
        }

        int yes = 1;
        setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof(yes));

        sockaddr_in address;
        memset(&address, 0, sizeof(address));
        address.sin_family = AF_INET;
        address.sin_port = htons((unsigned short)port);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        if (bind(server, (sockaddr*)&address, sizeof(address)) != 0) {
            cout << "Port " << port << " is busy." << endl;
            return 1;
        }
        listen(server, 16);

        cout << "MediAssist web server running at http://localhost:" << port << endl;
        cout << "Press Ctrl+C to stop." << endl;

#ifdef _WIN32
        // Opens the dashboard in the default browser (Windows only)
        system("start http://localhost:8080");
#endif

        while (true) {
            Sock client = accept(server, NULL, NULL);
            if (client == BAD_SOCKET) {
                continue;
            }
            handleClient(client);
        }
        return 0;
    }
};
