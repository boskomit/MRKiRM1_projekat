#pragma once
#include "DnsAutomate.h"

class DnsClient : public DnsAutomate
{
public:
    DnsClient();
    void Initialize() override;
    bool IsWaiting() { return GetState() == WaitingForReply; }

private:
    enum : uint8 { WaitingForReply = Ready + 1 };
    static constexpr uint16 ReplyTimer = 0;
    DnsQuery Current;
    uint32 LastId = 0;
    void OnChannelReady();
    void OnResolve();
    void OnReply();
    void OnTimeout();
    void Finish(DnsResult result);
};
