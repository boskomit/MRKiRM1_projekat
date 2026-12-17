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
    void OnChannelReady();
};
