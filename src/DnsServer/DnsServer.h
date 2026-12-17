#pragma once
#include "DnsAutomate.h"

class DnsServer : public DnsAutomate
{
public:
    DnsServer(FSMSystem& system, ServerRole role);
    void Initialize() override;

private:
    FSMSystem& System;
    ServerRole Role;
    void OnChannelReady();
};
