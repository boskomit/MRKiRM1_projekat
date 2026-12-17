#include "ServerDemo.h"
#include "DnsServer.h"
#include "UdpChannel.h"
#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
    constexpr uint32 LocalInstance = 0;
    constexpr uint32 RootInstance = 1;

    // Zaustavljanje poslije svakog izlaza omogućava kontrolu redoslijeda isporuke.
    class ServerChannel : public UdpChannel
    {
    public:
        explicit ServerChannel(FSMSystem& system) : System(system) {}

        void Initialize() override
        {
            UdpChannel::Initialize();
            InitEventProc(Ready, static_cast<uint16>(DnsEvent::SendDatagram),
                static_cast<PROC_FUN_PTR>(&ServerChannel::OnSend));
        }

        void StartRoot()
        {
            SendSignal(ProtocolId, DnsEvent::ChannelReady, RootInstance);
            System.Start();
        }

        void Deliver(DnsQuery query, Endpoint from, uint32 instance)
        {
            query.Peer = from;
            SendQuery(ProtocolId, DnsEvent::DatagramReceived, query, instance);
        }

        DnsQuery Next()
        {
            System.Start();
            return Output;
        }

    private:
        FSMSystem& System;
        DnsQuery Output;

        void OnSend()
        {
            ReadQuery(Output);
            System.StopSystem();
        }
    };

    void PrintReply(const DnsQuery& reply)
    {
        std::printf("Client %u [%u] %s -> ", reply.Peer.Port, reply.Id, reply.Name);
        auto ip = reply.Address;
        if (reply.Result == DnsResult::Found)
            std::printf("%u.%u.%u.%u\n", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
        else
            std::puts(reply.Result == DnsResult::Timeout ? "Timeout" : "NameNotFound");
    }

    DnsQuery Ask(ServerChannel& channel, uint16 port, uint32 id, const char* name)
    {
        DnsQuery query;
        query.Id = id;
        strcpy_s(query.Name, name);
        channel.Deliver(query, {LocalServer.Ip, port}, LocalInstance);
        auto output = channel.Next();
        if (output.Peer == RootServer)
            std::printf("Forward [%u] %s\n", output.Id, output.Name);
        else
            PrintReply(output);
        return output;
    }

    void RunBatch(ServerChannel& channel)
    {
        std::vector<DnsQuery> replies;
        uint16 port = 5001;
        for (auto name : { "mail.test", "files.test", "portal.test", "unknown.test" })
        {
            auto request = Ask(channel, port++, 1, name);
            if (request.Peer == RootServer)
            {
                channel.Deliver(request, LocalServer, RootInstance);
                replies.push_back(channel.Next());
            }
        }

        // Prvo isporučujemo posljednji odgovor korijenskog servera.
        for (auto it = replies.rbegin(); it != replies.rend(); ++it)
        {
            channel.Deliver(*it, RootServer, LocalInstance);
            PrintReply(channel.Next());
        }
    }

    void Repeat(ServerChannel& channel, const char* name, uint32 id)
    {
        auto request = Ask(channel, 5005, id, name);
        if (request.Peer == RootServer)
        {
            channel.Deliver(request, LocalServer, RootInstance);
            channel.Deliver(channel.Next(), RootServer, LocalInstance);
            PrintReply(channel.Next());
        }
    }
}

int RunServerDemo()
{
    FSMSystem system(2, 1);
    DnsServer local(system, ServerRole::Local);
    DnsServer root(system, ServerRole::Root);
    ServerChannel channel(system);
    if (!local.LoadTable() || !root.LoadTable())
        return 3;

    InitDnsKernel(system);
    system.Add(&local, ProtocolId, 2);
    system.Add(&root, ProtocolId);
    system.Add(&channel, ChannelId, 1);
    channel.Start();
    system.Start();
    channel.StartRoot();

    RunBatch(channel);
    Repeat(channel, "mail.test", 2);
    Repeat(channel, "unknown.test", 3);

    auto lost = Ask(channel, 5006, 4, "timeout.test");
    if (lost.Peer == RootServer)
    {
        // Pogrešan izvor, ime i ID ne smiju završiti zahtjev.
        lost.Result = DnsResult::Found;
        channel.Deliver(lost, LocalServer, LocalInstance);
        auto wrong = lost;
        strcpy_s(wrong.Name, "wrong.test");
        channel.Deliver(wrong, RootServer, LocalInstance);
        auto wrongId = lost;
        ++wrongId.Id;
        channel.Deliver(wrongId, RootServer, LocalInstance);
        PrintReply(channel.Next());
        // Ispravan, ali zakašnjeli odgovor ne smije popuniti keš.
        channel.Deliver(lost, RootServer, LocalInstance);
        Repeat(channel, "timeout.test", 5);
    }
    Repeat(channel, "portal.test", 6);
    return 0;
}
