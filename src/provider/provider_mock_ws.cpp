#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

static WSADATA wsaData;
static SOCKET s_sock = INVALID_SOCKET;
static bool s_connected = false;

static const char* kDefaultDataSourceUrl = "ws://127.0.0.1:8765";

const char* provider_mock_ws_data_source_url(void) {
    const char* url = std::getenv("DATA_SOURCE_URL");
    if (url != nullptr && url[0] != '\0') return url;
    return kDefaultDataSourceUrl;
}

bool provider_mock_ws_connect(void) {
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) return false;

    s_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s_sock == INVALID_SOCKET) return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8765);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(s_sock, (sockaddr*)&addr, sizeof(addr)) != 0) {
        closesocket(s_sock);
        s_sock = INVALID_SOCKET;
        return false;
    }

    /* WebSocket handshake */
    const char* key = "dGhlIHNhbXBsZSBub25jZQ=="; /* fixed key for simplicity */
    char request[512];
    snprintf(request, sizeof(request),
        "GET / HTTP/1.1\r\n"
        "Host: 127.0.0.1:8765\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: %s\r\n"
        "Sec-WebSocket-Version: 13\r\n"
        "\r\n", key);

    if (send(s_sock, request, (int)strlen(request), 0) <= 0) return false;

    char buf[1024];
    int len = recv(s_sock, buf, sizeof(buf) - 1, 0);
    if (len <= 0) return false;
    buf[len] = '\0';

    s_connected = (strstr(buf, "101 Switching Protocols") != nullptr);
    return s_connected;
}

void provider_mock_ws_disconnect(void) {
    if (s_sock != INVALID_SOCKET) {
        closesocket(s_sock);
        s_sock = INVALID_SOCKET;
    }
    s_connected = false;
    WSACleanup();
}

bool provider_mock_ws_is_connected(void) {
    return s_connected;
}