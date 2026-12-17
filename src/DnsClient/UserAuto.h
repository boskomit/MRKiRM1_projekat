#pragma once
#include "DnsAutomate.h"

class UserAuto : public DnsAutomate
{
public:
    explicit UserAuto(FSMSystem& system);
    void Initialize() override;

private:
    FSMSystem& System;
    void OnClientReady();
};
