#include <iostream>
#include <cstring>
#include "Check.h"
#include "DnsPacket.h"
#include "../DnsClient/DnsClient.h"

namespace
{
    void TestPacket()
    {
        DnsQuery query;
        query.Id = 0x01020304;
        query.Result = DnsResult::Found;
        query.Address = 0xC000020A;
        strcpy_s(query.Name, "Portal.Test.");
        auto bytes = DnsPacket::Encode(query);
        const unsigned char header[] = {68,83,1,1,1,2,3,4,192,0,2,10};
        Check(bytes.size() == 24);
        Check(std::memcmp(bytes.data(), header, sizeof(header)) == 0);

        DnsQuery decoded;
        int size = static_cast<int>(bytes.size());
        Check(DnsPacket::Decode(bytes.data(), size, decoded));
        Check(decoded.Id == query.Id && decoded.Address == query.Address);
        Check(decoded.Result == DnsResult::Found);
        Check(std::strcmp(decoded.Name, "portal.test") == 0);
        for (int length = 0; length <= DnsPacket::HeaderSize; ++length)
            Check(!DnsPacket::Decode(bytes.data(), length, decoded));
        bytes[3] = 4;
        Check(!DnsPacket::Decode(bytes.data(), size, decoded));
        bytes[3] = 0;
        Check(!DnsPacket::Decode(bytes.data(), size, decoded));
        std::cout << "DNS packet tests passed\n";
    }

    class MessageFactory : public DnsAutomate
    {
    public:
        explicit MessageFactory(AutomateId id) : DnsAutomate(id, 2) {}

        void Initialize() override
        {
            SetState(Ready);
            InitEventProc(Ready, static_cast<uint16>(DnsEvent::SendDatagram),
                static_cast<PROC_FUN_PTR>(&MessageFactory::Capture));
            InitEventProc(Ready, static_cast<uint16>(DnsEvent::ShowResult),
                static_cast<PROC_FUN_PTR>(&MessageFactory::Capture));
            InitEventProc(Ready, static_cast<uint16>(DnsEvent::ClientReady),
                static_cast<PROC_FUN_PTR>(&MessageFactory::DoNothing));
        }

        void StartClient() { SendSignal(ProtocolId, DnsEvent::ChannelReady); }

        void Inject(DnsEvent event, DnsQuery query)
        {
            SendQuery(ProtocolId, event, query);
        }

        DnsQuery Output;

    private:
        void Capture() { Check(ReadQuery(Output)); }
    };

    class TestSystem : public FSMSystem
    {
    public:
        explicit TestSystem(bool manual) : FSMSystem(3, 1), Manual(manual) {}

        void Step(AutomateId target, DnsEvent event, const char* label)
        {
            std::cout << label << std::endl;
            if (Manual)
            {
                std::string line;
                std::cout << "Press Enter to process one message..." << std::flush;
                Check(std::getline(std::cin, line));
            }
            auto message = GetMsg(0);
            Check(message);
            if (GetMsgToAutomate(message) != target || GetMsgObjectNumberTo(message) != 0 ||
                GetUint16(message + MSG_CODE) != static_cast<uint16>(event))
            {
                DiscardMsg(message);
                throw std::runtime_error("Unexpected FSM message");
            }
            Automates[target][0]->Process(message);
        }

    private:
        bool Manual;
    };

    class StepClient : public DnsClient
    {
    public:
        void Initialize() override
        {
            DnsClient::Initialize();
            // Pauze korisnika ne smiju izazvati istek tokom ručnog prolaska.
            InitTimerBlock(0, 3600, static_cast<uint16>(DnsEvent::QueryTimeout));
        }
    };

    void TestClient(bool manual)
    {
        TestSystem system(manual);
        StepClient client;
        MessageFactory user(UserId), channel(ChannelId);
        InitDnsKernel(system);
        system.Add(&client, ProtocolId, 1);
        system.Add(&channel, ChannelId, 1);
        system.Add(&user, UserId, 1);
        channel.StartClient();
        system.Step(ProtocolId, DnsEvent::ChannelReady, "1. ChannelReady -> client");
        Check(client.IsReady());
        system.Step(UserId, DnsEvent::ClientReady, "2. ClientReady -> user");

        DnsQuery query;
        strcpy_s(query.Name, "portal.test");
        user.Inject(DnsEvent::ResolveName, query);
        system.Step(ProtocolId, DnsEvent::ResolveName, "3. ResolveName -> client");
        Check(client.IsWaiting());
        system.Step(ChannelId, DnsEvent::SendDatagram, "4. SendDatagram -> channel");
        DnsQuery reply = channel.Output;
        Check(reply.Id == 1 && reply.Peer == LocalServer);
        Check(reply.Result == DnsResult::Pending && !std::strcmp(reply.Name, query.Name));
        reply.Address = 0xC000020A;
        reply.Result = DnsResult::Found;
        auto wrong = reply;
        wrong.Id++;
        channel.Inject(DnsEvent::DatagramReceived, wrong);
        channel.Inject(DnsEvent::DatagramReceived, reply);
        system.Step(ProtocolId, DnsEvent::DatagramReceived, "5. Wrong ID -> still waiting");
        Check(client.IsWaiting());
        system.Step(ProtocolId, DnsEvent::DatagramReceived, "6. Valid reply -> ready");
        Check(client.IsReady());
        system.Step(UserId, DnsEvent::ShowResult, "7. ShowResult -> user");
        Check(user.Output.Id == reply.Id && user.Output.Address == reply.Address);
        Check(user.Output.Result == DnsResult::Found);
        std::cout << "Client FSM tests passed\n";
    }
}

int main(int argc, char* argv[])
{
    if (argc > 2 || (argc == 2 && std::strcmp(argv[1], "--step")))
    {
        std::cerr << "Usage: DnsTests.exe [--step]\n";
        return 2;
    }
    try
    {
        TestTable();
        TestPacket();
        TestClient(argc == 2);
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Test failed: " << error.what() << '\n';
        return 1;
    }
}
