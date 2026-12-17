#include <fstream>
#include "DnsServer.h"
#include "DnsName.h"
#include <cstring>
#include <cstdio>

DnsServer::DnsServer(FSMSystem& system, ServerRole role)
    : DnsAutomate(ProtocolId, 2), System(system), Role(role)
{
}

bool DnsServer::LoadTable()
{
    // Debug i Release koriste isti Config, bez obzira na radni direktorijum.
    wchar_t path[32768];
    DWORD length = GetModuleFileNameW(nullptr, path, _countof(path));
    if (length == 0 || length >= _countof(path))
    {
        std::fputs("Cannot locate DnsServer.exe\n", stderr);
        return false;
    }

    std::wstring file(path, length);
    file.resize(file.find_last_of(L'\\') + 1);
    file += L"..\\Config\\";
    file += Role == ServerRole::Local ? L"LocalDns.txt" : L"RootDns.txt";
    std::ifstream input(file.c_str());
    std::string error;
    if (!input.is_open())
        error = "Cannot open table";
    else if (Table.Load(input, error))
    {
        std::printf("Loaded %zu entries from %ls\n", Table.Size(), file.c_str());
        return true;
    }
    std::fprintf(stderr, "%ls: %s\n", file.c_str(), error.c_str());
    return false;
}

void DnsServer::Initialize()
{
    OnStart(DnsEvent::ChannelReady, static_cast<PROC_FUN_PTR>(&DnsServer::OnChannelReady));
    InitEventProc(Ready, static_cast<uint16>(DnsEvent::DatagramReceived),
        static_cast<PROC_FUN_PTR>(&DnsServer::OnDatagram));
    if (Role == ServerRole::Local)
    {
        SetTimerResolution(Timer100ms);
        InitTimerBlock(SweepTimer, 1, static_cast<uint16>(DnsEvent::QueryTimeout));
        InitEventProc(Ready, static_cast<uint16>(DnsEvent::QueryTimeout),
            static_cast<PROC_FUN_PTR>(&DnsServer::OnSweep));
    }
}

void DnsServer::OnChannelReady()
{
    SetState(Ready);
    std::puts(Role == ServerRole::Local ? "DnsServer (local): Ready" : "DnsServer (root): Ready");
    System.StopSystem();
}

void DnsServer::OnDatagram()
{
    DnsQuery query;
    if (!ReadQuery(query) || !query.Peer.Port)
        return;
    if (query.Result != DnsResult::Pending)
    {
        if (Role == ServerRole::Local && query.Peer == RootServer)
            OnRootReply(query);
        return;
    }

    std::string name = query.Name;
    if (!NormalizeName(name))
        return;
    std::printf("Query [%u] %s from port %u\n", query.Id, name.c_str(), query.Peer.Port);
    std::memcpy(query.Name, name.c_str(), name.size() + 1);
    DnsTable::Address address;
    if (Table.Find(name, address))
        Reply(query, DnsResult::Found, address);
    else if (Role == ServerRole::Root)
        Reply(query, DnsResult::NameNotFound);
    else
        Forward(query);
}

void DnsServer::Forward(DnsQuery query)
{
    if (Pending.size() >= MaxPending)
    {
        Reply(query, DnsResult::Timeout);
        return;
    }
    // Različiti klijenti mogu koristiti isti ID. Prema korijenu dodjeljujemo svoj.
    do
    {
        ++NextId;
    } while (!NextId || Pending.count(NextId));

    Pending.emplace(NextId, Request{query, GetTickCount()});
    if (!IsTimerRunning(SweepTimer))
        StartTimer(SweepTimer);
    query.Id = NextId;
    query.Peer = RootServer;
    query.Address = 0;
    std::printf("To root [%u] %s\n", query.Id, query.Name);
    SendQuery(ChannelId, DnsEvent::SendDatagram, query);
}

void DnsServer::OnRootReply(const DnsQuery& reply)
{
    auto entry = Pending.find(reply.Id);
    if (entry == Pending.end() || std::strcmp(entry->second.Original.Name, reply.Name) != 0)
        return;
    if (reply.Result != DnsResult::Found && reply.Result != DnsResult::NameNotFound)
        return;

    if (GetTickCount() - entry->second.Started >= RootTimeoutMs)
    {
        Reply(entry->second.Original, DnsResult::Timeout);
        Pending.erase(entry);
        return;
    }
    if (reply.Result == DnsResult::Found && Table.Store(reply.Name, reply.Address))
        std::printf("Cached %s\n", reply.Name);
    Reply(entry->second.Original, reply.Result, reply.Address);
    Pending.erase(entry);
}

void DnsServer::OnSweep()
{
    // Jedan tajmer provjerava sve rokove. Klijent čeka tri sekunde.
    ResetTimer(SweepTimer);
    const DWORD now = GetTickCount();
    for (auto it = Pending.begin(); it != Pending.end(); )
    {
        if (now - it->second.Started < RootTimeoutMs)
        {
            ++it;
            continue;
        }
        Reply(it->second.Original, DnsResult::Timeout);
        it = Pending.erase(it);
    }
    if (!Pending.empty())
        StartTimer(SweepTimer);
}

void DnsServer::Reply(DnsQuery query, DnsResult result, std::uint32_t address)
{
    query.Result = result;
    query.Address = result == DnsResult::Found ? address : 0;
    std::printf("Reply [%u] %s to port %u\n", query.Id, query.Name, query.Peer.Port);
    std::fflush(stdout);
    SendQuery(ChannelId, DnsEvent::SendDatagram, query);
}
