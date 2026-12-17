#include "DnsMessages.h"
#include <cstdio>

void PrintResult(const DnsQuery& query)
{
    std::printf("[%u] %s -> ", query.Id, query.Name);
    const auto ip = query.Address;
    if (query.Result == DnsResult::Found)
        std::printf("%u.%u.%u.%u\n", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255);
    else if (query.Result == DnsResult::Timeout)
        std::puts("Timeout");
    else if (query.Result == DnsResult::NameNotFound)
        std::puts("NameNotFound");
    else
        std::puts("Pending");
}
