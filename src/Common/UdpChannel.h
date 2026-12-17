#pragma once
#include <atomic>
#include <thread>
#include "DnsAutomate.h"

class UdpChannel : public DnsAutomate
{
public:
    UdpChannel();
    ~UdpChannel() override;
    bool Open(FSMSystem& system, uint16 port);
    void RequestStop();
    void Initialize() override;
    void Start();

private:
    SOCKET Socket = INVALID_SOCKET;
    bool WinsockStarted = false;
    FSMSystem* System = nullptr;
    std::thread Receiver;
    std::atomic<bool> Running{false};
    std::atomic<unsigned> Queued{0};
    void ReceiveLoop();
    void PostEvent(DnsEvent event, const DnsQuery* query = nullptr);
    void OnInput();
    void OnSend();
    void OnStop();
    void OnStartChannel();
};
