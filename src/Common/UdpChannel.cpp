#include "UdpChannel.h"
#include <cstdio>

UdpChannel::UdpChannel() : DnsAutomate(ChannelId, 2)
{
}

void UdpChannel::Initialize()
{
    OnStart(DnsEvent::StartChannel, static_cast<PROC_FUN_PTR>(&UdpChannel::OnStartChannel));
}

void UdpChannel::Start()
{
    SendSignal(ChannelId, DnsEvent::StartChannel);
}

void UdpChannel::OnStartChannel()
{
    // U prvoj fazi provjeravamo samo razmjenu poruka unutar jezgra.
    SetState(Ready);
    std::puts("UdpChannel: Ready (FSM only, no socket)");
    SendSignal(ProtocolId, DnsEvent::ChannelReady);
}
