#pragma once
#include "UdpChannel.h"

// Privremena zamjena za mrežu pri provjeri klijentskog automata.
class DemoChannel : public UdpChannel
{
public:
    void Initialize() override;

private:
    void OnRequest();
};
