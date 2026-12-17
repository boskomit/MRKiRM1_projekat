#include "DnsServer.h"
#include <cstdio>

DnsServer::DnsServer(FSMSystem& system, ServerRole role)
    : DnsAutomate(ProtocolId, 2), System(system), Role(role)
{
}

void DnsServer::Initialize()
{
    OnStart(DnsEvent::ChannelReady, static_cast<PROC_FUN_PTR>(&DnsServer::OnChannelReady));
}

void DnsServer::OnChannelReady()
{
    SetState(Ready);
    std::puts(Role == ServerRole::Local ? "DnsServer (local): Ready" : "DnsServer (root): Ready");
    System.StopSystem();
}
