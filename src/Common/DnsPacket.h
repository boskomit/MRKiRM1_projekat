#pragma once
#include "DnsMessages.h"
#include <string>

namespace DnsPacket
{
    constexpr int HeaderSize = 12;
    constexpr int MaxSize = HeaderSize + 253;
    std::string Encode(const DnsQuery& query);
    bool Decode(const char* data, int size, DnsQuery& query);
}
