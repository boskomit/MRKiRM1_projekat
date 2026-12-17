#pragma once
#include <cstdint>

// Svaki proces ima jedan protokolski automat i jedan UDP kanal.
enum AutomateId : unsigned char
{
    ProtocolId,
    ChannelId,
    UserId
};

enum class DnsEvent : unsigned short
{
    StartChannel = 1,
    ChannelReady,
    ClientReady,
    ResolveName,
    SendDatagram,
    DatagramReceived,
    QueryTimeout,
    ShowResult
};

enum class ServerRole { Local, Root };
enum class DnsResult { Pending, Found, NameNotFound, Timeout };

// Interni parametar kernela. Mrežni format se definiše odvojeno.
struct DnsQuery
{
    std::uint32_t Id = 0;
    char Name[254] = {};
    DnsResult Result = DnsResult::Pending;
    std::uint32_t Address = 0;
};
