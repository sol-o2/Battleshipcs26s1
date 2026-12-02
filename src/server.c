#include "server.h"

#include "http.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#define SERVER_PORT 8080
#define SERVER_REQUEST_CAPACITY (HTTP_MAX_REQUEST_BYTES + 1)

static volatile LONG shutdown_requested = 0;

static BOOL WINAPI handle_console_control(DWORD control_type)
{
    if (control_type != CTRL_C_EVENT &&
        control_type != CTRL_BREAK_EVENT &&
        control_type != CTRL_CLOSE_EVENT &&
        control_type != CTRL_LOGOFF_EVENT &&
        control_type != CTRL_SHUTDOWN_EVENT) {
        return FALSE;
    }

    InterlockedExchange(&shutdown_requested, 1);
    return TRUE;
}

static bool send_all(SOCKET client, const char *data, size_t length)
{
    size_t sent = 0;
    while (sent < length) {
        const size_t remaining = length - sent;
        const int chunk = remaining > INT_MAX ? INT_MAX : (int)remaining;
        const int result = send(client, data + sent, chunk, 0);
        if (result == SOCKET_ERROR || result == 0) {
            return false;
        }
        sent += (size_t)result;
    }
    return true;
}

static void send_error_response(
    SOCKET client,
    unsigned int status,
    const char *reason,
    const char *message
)
{
    char response[512];
    const int length = snprintf(
        response,
        sizeof(response),
        "HTTP/1.1 %u %s\r\n"
        "Content-Type: text/plain; charset=utf-8\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n\r\n%s",
        status,
        reason,
        strlen(message),
        message
    );
    if (length > 0 && (size_t)length < sizeof(response)) {
        (void)send_all(client, response, (size_t)length);
    }
}

static void serve_client(SOCKET client, GameState *game)
{
    const DWORD receive_timeout_ms = 10000;
    (void)setsockopt(
        client,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (const char *)&receive_timeout_ms,
        sizeof(receive_timeout_ms)
    );

    char request_data[SERVER_REQUEST_CAPACITY];
    size_t received_total = 0;
    HttpRequest request;
    size_t required_length = 0;
    HttpParseResult parse_result = HTTP_PARSE_INCOMPLETE;

    while (received_total < HTTP_MAX_REQUEST_BYTES) {
        const size_t capacity = HTTP_MAX_REQUEST_BYTES - received_total;
        const int received = recv(
            client,
            request_data + received_total,
            (int)capacity,
            0
        );
        if (received == SOCKET_ERROR || received == 0) {
            return;
        }
        received_total += (size_t)received;
        parse_result = http_parse_request(
            request_data,
            received_total,
            &request,
            &required_length
        );
        if (parse_result != HTTP_PARSE_INCOMPLETE) {
            break;
        }
    }

    if (parse_result == HTTP_PARSE_TOO_LARGE ||
        (parse_result == HTTP_PARSE_INCOMPLETE &&
         received_total >= HTTP_MAX_REQUEST_BYTES)) {
        send_error_response(client, 413, "Content Too Large", "Request too large.");
        return;
    }
    if (parse_result != HTTP_PARSE_COMPLETE) {
        send_error_response(client, 400, "Bad Request", "Malformed HTTP request.");
        return;
    }

    StringBuffer response;
    string_buffer_initialize(&response);
    if (!http_handle_request(game, &request, &response)) {
        string_buffer_destroy(&response);
        send_error_response(
            client,
            500,
            "Internal Server Error",
            "The request could not be completed."
        );
        return;
    }
    if (!send_all(client, response.data, response.length)) {
        fprintf(stderr, "Failed to send an HTTP response.\n");
    }
    string_buffer_destroy(&response);
}

int server_run(GameState *game)
{
    if (game == NULL) {
        fprintf(stderr, "Cannot start the server without a game state.\n");
        return 1;
    }

    WSADATA winsock_data;
    const int startup_result = WSAStartup(MAKEWORD(2, 2), &winsock_data);
    if (startup_result != 0) {
        fprintf(stderr, "WSAStartup failed: %d\n", startup_result);
        return 1;
    }

    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket == INVALID_SOCKET) {
        fprintf(stderr, "socket failed: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    struct sockaddr_in address;
    ZeroMemory(&address, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(SERVER_PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(
            server_socket,
            (const struct sockaddr *)&address,
            sizeof(address)
        ) == SOCKET_ERROR) {
        fprintf(
            stderr,
            "Could not bind to 127.0.0.1:%d: %d\n",
            SERVER_PORT,
            WSAGetLastError()
        );
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }
    if (listen(server_socket, SOMAXCONN) == SOCKET_ERROR) {
        fprintf(stderr, "listen failed: %d\n", WSAGetLastError());
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    (void)InterlockedExchange(&shutdown_requested, 0);
    if (!SetConsoleCtrlHandler(handle_console_control, TRUE)) {
        fprintf(stderr, "Could not register the shutdown handler.\n");
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    puts("Battleship server listening at http://127.0.0.1:8080");
    puts("Press Ctrl+C to stop the server.");
    while (InterlockedCompareExchange(&shutdown_requested, 0, 0) == 0) {
        fd_set read_sockets;
        FD_ZERO(&read_sockets);
        FD_SET(server_socket, &read_sockets);
        struct timeval wait_interval = {1, 0};
        const int ready = select(
            0, &read_sockets, NULL, NULL, &wait_interval
        );
        if (ready == SOCKET_ERROR) {
            if (InterlockedCompareExchange(&shutdown_requested, 0, 0) == 0) {
                fprintf(stderr, "select failed: %d\n", WSAGetLastError());
            }
            break;
        }
        if (ready == 0) {
            continue;
        }

        const SOCKET client = accept(server_socket, NULL, NULL);
        if (client == INVALID_SOCKET) {
            if (InterlockedCompareExchange(&shutdown_requested, 0, 0) == 0) {
                fprintf(stderr, "accept failed: %d\n", WSAGetLastError());
            }
            break;
        }

        serve_client(client, game);
        closesocket(client);
    }

    (void)SetConsoleCtrlHandler(handle_console_control, FALSE);
    closesocket(server_socket);
    WSACleanup();
    return 0;
}

#else

int server_run(GameState *game)
{
    (void)game;
    fprintf(stderr, "The Battleship HTTP server requires Windows and Winsock2.\n");
    return 1;
}

#endif
