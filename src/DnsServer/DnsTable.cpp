#include "../Common/DnsName.h"
#include "DnsTable.h"
#include <sstream>
#include <winsock2.h>
#include <ws2tcpip.h>

bool DnsTable::Load(std::istream& input, std::string& error)
{
    // Zamijeni postojeću tabelu tek kada su svi redovi ispravni.
    DnsTable pending;
    std::string line;
    unsigned number = 0;
    error.clear();
    while (std::getline(input, line))
    {
        ++number;
        if (number == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0)
            line.erase(0, 3);

        std::istringstream row(line.substr(0, line.find('#')));
        std::string name, ip, extra;
        if (!(row >> name))
            continue;

        IN_ADDR binary{};
        const std::string prefix = "Line " + std::to_string(number) + ": ";
        if (!(row >> ip) || (row >> extra) || !NormalizeName(name))
            error = prefix + "expected a valid name and one IPv4 address";
        else if (ip.find('\0') != std::string::npos || InetPtonA(AF_INET, ip.c_str(), &binary) != 1)
            error = prefix + "invalid IPv4 address";
        else if (!pending.Entries.emplace(name, ntohl(binary.s_addr)).second)
            error = prefix + "duplicate name " + name;

        if (!error.empty())
            return false;
    }

    if (input.bad() || !input.eof())
    {
        error = "Could not read table";
        return false;
    }
    Entries.swap(pending.Entries);
    return true;
}

bool DnsTable::Find(const std::string& name, Address& address) const
{
    std::string key = name;
    if (!NormalizeName(key))
        return false;
    auto entry = Entries.find(key);
    if (entry == Entries.end())
        return false;
    address = entry->second;
    return true;
}

bool DnsTable::Store(const std::string& name, Address address)
{
    std::string key = name;
    if (!NormalizeName(key))
        return false;
    Entries[key] = address;
    return true;
}

std::size_t DnsTable::Size() const
{
    return Entries.size();
}
