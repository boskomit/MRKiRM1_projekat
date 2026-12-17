#pragma once
#include "DnsTable.h"
#include "DnsAutomate.h"

class DnsServer : public DnsAutomate
{
public:
    DnsServer(FSMSystem& system, ServerRole role);
    bool LoadTable();
    void Initialize() override;

private:
    FSMSystem& System;
    ServerRole Role;
    DnsTable Table;
    struct Request
    {
        DnsQuery Original;
        DWORD Started;
    };
    std::unordered_map<std::uint32_t, Request> Pending;
    std::uint32_t NextId = 0;
    static constexpr uint16 SweepTimer = 0;
    static constexpr DWORD RootTimeoutMs = 2000;
    void OnChannelReady();
    void OnDatagram();
    void Forward(DnsQuery query);
    void OnRootReply(const DnsQuery& reply);
    void OnSweep();
    void Reply(DnsQuery query, DnsResult result, std::uint32_t address = 0);
};
