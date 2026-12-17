#pragma once
#include "DnsAutomate.h"

class UdpChannel : public DnsAutomate
{
public:
    UdpChannel();
    void Initialize() override;
    void Start();

private:
    void OnStartChannel();
};
