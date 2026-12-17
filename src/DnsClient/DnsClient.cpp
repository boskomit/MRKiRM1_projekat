#include "DnsClient.h"
#include <cstdio>
#include <cstring>

DnsClient::DnsClient()
    : DnsAutomate(ProtocolId, WaitingForReply + 1)
{
}

void DnsClient::Initialize()
{
    OnStart(DnsEvent::ChannelReady, static_cast<PROC_FUN_PTR>(&DnsClient::OnChannelReady));
    InitEventProc(Ready, static_cast<uint16>(DnsEvent::ResolveName),
        static_cast<PROC_FUN_PTR>(&DnsClient::OnResolve));
    InitEventProc(WaitingForReply, static_cast<uint16>(DnsEvent::DatagramReceived),
        static_cast<PROC_FUN_PTR>(&DnsClient::OnReply));
    InitEventProc(WaitingForReply, static_cast<uint16>(DnsEvent::QueryTimeout),
        static_cast<PROC_FUN_PTR>(&DnsClient::OnTimeout));
    InitTimerBlock(ReplyTimer, ReplySeconds, static_cast<uint16>(DnsEvent::QueryTimeout));
}

void DnsClient::OnChannelReady()
{
    SetState(Ready);
    std::puts("DnsClient: Ready");
    SendSignal(UserId, DnsEvent::ClientReady);
}

void DnsClient::OnResolve()
{
    if (!ReadQuery(Current))
        return;
    Current.Id = ++LastId;
    Current.Peer = LocalServer;
    SetState(WaitingForReply);
    StartTimer(ReplyTimer);
    SendQuery(ChannelId, DnsEvent::SendDatagram, Current);
}

void DnsClient::OnReply()
{
    DnsQuery reply;
    // Zakašnjeli odgovor ne smije zaustaviti tajmer tekućeg upita.
    if (!ReadQuery(reply) || !(reply.Peer == LocalServer) || reply.Id != Current.Id ||
        std::strcmp(reply.Name, Current.Name) != 0)
        return;
    if (reply.Result != DnsResult::Found && reply.Result != DnsResult::NameNotFound &&
        reply.Result != DnsResult::Timeout)
        return;

    StopTimer(ReplyTimer);
    Current.Address = reply.Address;
    Finish(reply.Result);
}

void DnsClient::OnTimeout()
{
    ResetTimer(ReplyTimer);
    Finish(DnsResult::Timeout);
}

void DnsClient::Finish(DnsResult result)
{
    Current.Result = result;
    SetState(Ready);
    SendQuery(UserId, DnsEvent::ShowResult, Current);
}
