#include "DnsTable.h"
#include <sstream>
#include <winsock2.h>
#include <ws2tcpip.h>

bool DnsTable::Normalize(std::string& name)
{
    // Završna tačka i veličina slova ne mijenjaju identitet imena.
    if (!name.empty() && name.back() == '.')
        name.pop_back();
    if (name.empty() || name.size() > 253)
        return false;

    unsigned length = 0;
    bool hyphen = false;
    for (char& ch : name)
    {
        if (ch == '.')
        {
            if (!length || hyphen)
                return false;
            length = 0;
            continue;
        }

        if (ch >= 'A' && ch <= 'Z')
            ch += 'a' - 'A';
        hyphen = ch == '-';
        if (hyphen && !length)
            return false;
        if (!hyphen && !(ch >= 'a' && ch <= 'z') && !(ch >= '0' && ch <= '9'))
            return false;
        if (++length > 63)
            return false;
    }
    return length && !hyphen;
}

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
        if (!(row >> ip) || (row >> extra) || !Normalize(name))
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
    if (!Normalize(key))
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
    if (!Normalize(key))
        return false;
    Entries[key] = address;
    return true;
}

std::size_t DnsTable::Size() const
{
    return Entries.size();
}
