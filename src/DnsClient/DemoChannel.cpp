#include "DemoChannel.h"
#include <cstring>

void DemoChannel::Initialize()
{
    UdpChannel::Initialize();
    InitEventProc(Ready, static_cast<uint16>(DnsEvent::SendDatagram),
        static_cast<PROC_FUN_PTR>(&DemoChannel::OnRequest));
}

void DemoChannel::OnRequest()
{
    DnsQuery query;
    if (!ReadQuery(query) || std::strcmp(query.Name, "timeout.test") == 0)
        return;

    // Namjerno šaljemo pogrešan ID da bismo provjerili odbacivanje odgovora.
    if (std::strcmp(query.Name, "stale.test") == 0)
        --query.Id;

    query.Result = DnsResult::Found;
    if (std::strcmp(query.Name, "portal.test") == 0)
        query.Address = 0xC000020A;
    else if (std::strcmp(query.Name, "mail.test") == 0)
        query.Address = 0xC633640A;
    else
        query.Result = DnsResult::NameNotFound;
    SendQuery(ProtocolId, DnsEvent::DatagramReceived, query);
}
