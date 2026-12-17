#pragma once
#include "DnsAutomate.h"

class DnsClient : public DnsAutomate
{
public:
    DnsClient();
    void Initialize() override;

private:
    enum : uint8 { WaitingForReply = Ready + 1 };
    void OnChannelReady();
};
