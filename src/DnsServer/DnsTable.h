#pragma once

#include <cstdint>
#include <istream>
#include <string>
#include <unordered_map>

class DnsTable
{
public:
    using Address = std::uint32_t;

    bool Load(std::istream& input, std::string& error);
    bool Find(const std::string& name, Address& address) const;
    bool Store(const std::string& name, Address address);
    std::size_t Size() const;

private:
    std::unordered_map<std::string, Address> Entries;
    static bool Normalize(std::string& name);
};
