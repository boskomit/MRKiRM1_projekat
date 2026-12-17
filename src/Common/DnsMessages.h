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
    ShowResult,
    SocketInput,
    StopChannel
};

enum class ServerRole { Local, Root };
enum class DnsResult { Pending = 0, Found = 1, NameNotFound = 2, Timeout = 3 };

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
constexpr unsigned MaxPending = 128;
constexpr unsigned MaxQueued = 16;
constexpr unsigned ReplySeconds = 3;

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

void PrintResult(const DnsQuery& query);
