#pragma once
#include <cstdint>

// Tipovi automata u sistemu. Instance istog tipa imaju različite brojeve.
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

struct Endpoint
{
    std::uint32_t Ip;
    std::uint16_t Port;

    bool operator==(const Endpoint& other) const
    {
        return Ip == other.Ip && Port == other.Port;
    }
};

constexpr Endpoint LocalServer{ 0x7F000001, 5300 };
constexpr Endpoint RootServer{ 0x7F000001, 5400 };

// Interni parametar kernela. Mrežni format se definiše odvojeno.
struct DnsQuery
{
    std::uint32_t Id = 0;
    char Name[254] = {};
    DnsResult Result = DnsResult::Pending;
    std::uint32_t Address = 0;
    // Na prijemu označava pošiljaoca, a pri slanju odredište.
    Endpoint Peer{};
};
