#include "ipc_server.hpp"
#include <iostream>

IPCServer::IPCServer()
    : m_socket(INVALID_SOCKET),
      m_port(0),
      m_handler(nullptr),
      m_running(false),
      m_hWorkerThread(NULL) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
}

IPCServer::~IPCServer() {
    Stop();
    WSACleanup();
}

DWORD WINAPI IPCServer::ThreadStaticEntry(LPVOID lpParam) {
    IPCServer* pThis = reinterpret_cast<IPCServer*>(lpParam);
    if (pThis) {
        pThis->WorkerLoop();
    }
    return 0;
}

bool IPCServer::Start(int port, CommandHandler handler) {
    if (m_running) return true;

    m_port = port;
    m_handler = handler;

    m_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (m_socket == INVALID_SOCKET) {
        return false;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serverAddr.sin_port = htons(port);

    if (bind(m_socket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(m_socket);
        m_socket = INVALID_SOCKET;
        return false;
    }

    m_running = true;
    m_hWorkerThread = CreateThread(
        NULL,
        0,
        ThreadStaticEntry,
        this,
        0,
        NULL
    );

    return (m_hWorkerThread != NULL);
}

void IPCServer::Stop() {
    if (m_running) {
        m_running = false;
        if (m_socket != INVALID_SOCKET) {
            closesocket(m_socket);
            m_socket = INVALID_SOCKET;
        }
        if (m_hWorkerThread != NULL) {
            WaitForSingleObject(m_hWorkerThread, 1000);
            CloseHandle(m_hWorkerThread);
            m_hWorkerThread = NULL;
        }
    }
}

void IPCServer::WorkerLoop() {
    char buffer[2048];
    sockaddr_in clientAddr;
    int clientAddrLen = sizeof(clientAddr);

    while (m_running) {
        int bytesReceived = recvfrom(
            m_socket,
            buffer,
            sizeof(buffer) - 1,
            0,
            (sockaddr*)&clientAddr,
            &clientAddrLen
        );

        if (bytesReceived > 0) {
            buffer[bytesReceived] = '\0';
            std::string cmd(buffer);

            std::string response = "UNKNOWN";
            if (m_handler) {
                response = m_handler(cmd);
            }

            // Send back reply
            sendto(
                m_socket,
                response.c_str(),
                static_cast<int>(response.length()),
                0,
                (sockaddr*)&clientAddr,
                clientAddrLen
            );
        } else {
            if (!m_running) break;
        }
    }
}

bool IPCServer::BroadcastEvent(const std::string& eventJson, int targetPort) {
    SOCKET broadcastSock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (broadcastSock == INVALID_SOCKET) return false;

    sockaddr_in targetAddr;
    targetAddr.sin_family = AF_INET;
    targetAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    targetAddr.sin_port = htons(targetPort);

    int sent = sendto(
        broadcastSock,
        eventJson.c_str(),
        static_cast<int>(eventJson.length()),
        0,
        (sockaddr*)&targetAddr,
        sizeof(targetAddr)
    );

    closesocket(broadcastSock);
    return (sent != SOCKET_ERROR);
}
