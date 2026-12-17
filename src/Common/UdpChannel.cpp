#include <winsock2.h>
#include "UdpChannel.h"
#include "DnsPacket.h"
#include <cstdio>
#include <cstring>

namespace
{
    sockaddr_in MakeAddress(Endpoint peer)
    {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(peer.Ip);
        address.sin_port = htons(peer.Port);
        return address;
    }

    bool SocketError(const char* operation, int code = WSAGetLastError())
    {
        std::fprintf(stderr, "%s failed (WinSock %d)\n", operation, code);
        return false;
    }
}

UdpChannel::UdpChannel() : DnsAutomate(ChannelId, 2)
{
}

UdpChannel::~UdpChannel()
{
    Running = false;
    if (Receiver.joinable())
        Receiver.join();
    if (Socket != INVALID_SOCKET)
        closesocket(Socket);
    if (WinsockStarted)
        WSACleanup();
}

bool UdpChannel::Open(FSMSystem& system, uint16 port)
{
    WSADATA data{};
    int error = WSAStartup(MAKEWORD(2, 2), &data);
    if (error)
        return SocketError("WSAStartup", error);
    WinsockStarted = true;
    System = &system;
    Socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (Socket == INVALID_SOCKET)
        return SocketError("socket");

    auto address = MakeAddress({ LocalServer.Ip, port });
    if (bind(Socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR)
        return SocketError("bind");
    int length = sizeof(address);
    if (getsockname(Socket, reinterpret_cast<sockaddr*>(&address), &length) == SOCKET_ERROR)
        return SocketError("getsockname");

    // Kratak rok omogućava gašenje prijemne niti i kada nema saobraćaja.
    DWORD timeout = 100;
    if (setsockopt(Socket, SOL_SOCKET, SO_RCVTIMEO,
        reinterpret_cast<const char*>(&timeout), sizeof(timeout)) == SOCKET_ERROR)
        return SocketError("setsockopt");
    std::printf("UDP 127.0.0.1:%u\n", ntohs(address.sin_port));
    return true;
}

void UdpChannel::Initialize()
{
    OnStart(DnsEvent::StartChannel, static_cast<PROC_FUN_PTR>(&UdpChannel::OnStartChannel));
    if (Socket == INVALID_SOCKET)
        return;

    InitEventProc(Ready, static_cast<uint16>(DnsEvent::SendDatagram),
        static_cast<PROC_FUN_PTR>(&UdpChannel::OnSend));
    InitEventProc(Ready, static_cast<uint16>(DnsEvent::SocketInput),
        static_cast<PROC_FUN_PTR>(&UdpChannel::OnInput));
    InitEventProc(Ready, static_cast<uint16>(DnsEvent::StopChannel),
        static_cast<PROC_FUN_PTR>(&UdpChannel::OnStop));
}

void UdpChannel::Start()
{
    SendSignal(ChannelId, DnsEvent::StartChannel);
}

void UdpChannel::OnStartChannel()
{
    SetState(Ready);
    SendSignal(ProtocolId, DnsEvent::ChannelReady);
    if (Socket != INVALID_SOCKET)
    {
        Running = true;
        Receiver = std::thread(&UdpChannel::ReceiveLoop, this);
    }
    else
        std::puts("UdpChannel: demo (no socket)");
}

void UdpChannel::ReceiveLoop()
{
    while (Running)
    {
        char bytes[DnsPacket::MaxSize];
        sockaddr_in source{};
        int length = sizeof(source);
        int size = recvfrom(Socket, bytes, sizeof(bytes), 0,
            reinterpret_cast<sockaddr*>(&source), &length);
        if (size == SOCKET_ERROR)
        {
            int error = WSAGetLastError();
            if (error == WSAETIMEDOUT || error == WSAECONNRESET || error == WSAEMSGSIZE)
                continue;
            SocketError("recvfrom", error);
            break;
        }

        DnsQuery query;
        if (ntohl(source.sin_addr.s_addr) != LocalServer.Ip ||
            !DnsPacket::Decode(bytes, size, query))
            continue;
        query.Peer = { ntohl(source.sin_addr.s_addr), ntohs(source.sin_port) };
        // Ograniči broj datagrama koji čekaju obradu dok klijent čita unos.
        if (Queued < MaxQueued && Running)
        {
            ++Queued;
            PostEvent(DnsEvent::SocketInput, &query);
        }
    }
}

void UdpChannel::PostEvent(DnsEvent event, const DnsQuery* query)
{
    // Spoljne niti koriste zaseban bafer, bez pristupa polju NewMessage automata.
    const uint16 size = query ? sizeof(DnsQuery) : 0;
    uint8* message = GetBuffer(MSG_HEADER_LENGTH + size);
    std::memset(message, 0, MSG_HEADER_LENGTH);
    SetMsgToAutomate(ChannelId, message);
    SetMsgCode(static_cast<uint16>(event), message);
    SetMsgInfoLength(size, message);
    if (query)
        std::memcpy(message + MSG_INFO, query, size);
    SendMessage(GetMbxId(), message);
}

void UdpChannel::OnInput()
{
    DnsQuery query;
    std::memcpy(&query, GetCurrentMessage() + MSG_INFO, sizeof(query));
    --Queued;
    SendQuery(ProtocolId, DnsEvent::DatagramReceived, query);
}

void UdpChannel::OnSend()
{
    DnsQuery query;
    if (!ReadQuery(query))
        return;
    auto address = MakeAddress(query.Peer);
    auto bytes = DnsPacket::Encode(query);
    if (sendto(Socket, bytes.data(), static_cast<int>(bytes.size()), 0,
        reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR)
        SocketError("sendto");
}

void UdpChannel::RequestStop()
{
    Running = false;
    // Posljednja poruka za gašenje mora stići poslije prijemne niti.
    if (Receiver.joinable())
        Receiver.join();
    PostEvent(DnsEvent::StopChannel);
}

void UdpChannel::OnStop()
{
    System->StopSystem();
}
