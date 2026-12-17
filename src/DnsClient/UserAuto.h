#pragma once
#include <string>
#include "DnsAutomate.h"

class UserAuto : public DnsAutomate
{
public:
    explicit UserAuto(FSMSystem& system);
    void Initialize() override;
    void Submit(std::string name);

private:
    FSMSystem& System;
    DWORD LastSubmit = 0;
    void OnClientReady();
    void OnResult();
};
