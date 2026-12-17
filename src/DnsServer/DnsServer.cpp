#include <fstream>
#include "DnsServer.h"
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
}

void DnsServer::OnChannelReady()
{
    SetState(Ready);
    std::puts(Role == ServerRole::Local ? "DnsServer (local): Ready" : "DnsServer (root): Ready");
    System.StopSystem();
}
