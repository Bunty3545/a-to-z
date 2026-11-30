#ifndef IPC_SERVER_HPP
#define IPC_SERVER_HPP

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <string>
#include <functional>
#include <atomic>

typedef std::function<std::string(const std::string&)> CommandHandler;

class IPCServer {
public:
    IPCServer();
    ~IPCServer();

    bool Start(int port, CommandHandler handler);
    void Stop();
    bool BroadcastEvent(const std::string& eventJson, int targetPort = 54321);

private:
    SOCKET m_socket;
    int m_port;
    CommandHandler m_handler;
    std::atomic<bool> m_running;
    HANDLE m_hWorkerThread;

    static DWORD WINAPI ThreadStaticEntry(LPVOID lpParam);
    void WorkerLoop();
};

#endif // IPC_SERVER_HPP
