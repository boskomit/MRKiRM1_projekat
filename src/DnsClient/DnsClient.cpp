#include "DnsClient.h"
#include <cstdio>

DnsClient::DnsClient()
    : DnsAutomate(ProtocolId, WaitingForReply + 1)
{
}

void DnsClient::Initialize()
{
    OnStart(DnsEvent::ChannelReady, static_cast<PROC_FUN_PTR>(&DnsClient::OnChannelReady));
}

void DnsClient::OnChannelReady()
{
    SetState(Ready);
    std::puts("DnsClient: Ready");
    SendSignal(UserId, DnsEvent::ClientReady);
}
