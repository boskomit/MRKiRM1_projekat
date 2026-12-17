#include "DnsName.h"
#include "UserAuto.h"
#include <cstdio>

UserAuto::UserAuto(FSMSystem& system)
    : DnsAutomate(UserId, 2), System(system)
{
}

void UserAuto::Initialize()
{
    OnStart(DnsEvent::ClientReady, static_cast<PROC_FUN_PTR>(&UserAuto::OnClientReady));
    InitEventProc(Ready, static_cast<uint16>(DnsEvent::ShowResult),
        static_cast<PROC_FUN_PTR>(&UserAuto::OnResult));
}

void UserAuto::OnClientReady()
{
    SetState(Ready);
    std::puts("UserAuto: Ready");
    System.StopSystem();
}

void UserAuto::Submit(std::string name)
{
    if (!NormalizeName(name))
    {
        std::puts("Invalid name");
        return;
    }

    // Kernel oslobađa bafer otkazanog tajmera tek po isteku tri sekunde.
    // Razmak od 100 ms ostavlja dovoljno od 50 malih bafera i pri dugom unosu.
    const DWORD elapsed = GetTickCount() - LastSubmit;
    if (elapsed < 100)
        Sleep(100 - elapsed);
    LastSubmit = GetTickCount();
    DnsQuery query;
    memcpy(query.Name, name.c_str(), name.size() + 1);
    SendQuery(ProtocolId, DnsEvent::ResolveName, query);
    // Unos je izvan obrade događaja. Petlja se vraća tek nakon rezultata.
    System.Start();
}

void UserAuto::OnResult()
{
    DnsQuery query;
    if (ReadQuery(query))
    {
        std::printf("[%u] %s -> ", query.Id, query.Name);
        const auto ip = query.Address;
        if (query.Result == DnsResult::Found)
            std::printf("%u.%u.%u.%u\n", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
        else
            std::puts(query.Result == DnsResult::Timeout ? "Timeout" : "NameNotFound");
    }
    System.StopSystem();
}
