#include "DnsPacket.h"
#include "DnsName.h"
#include <cstring>
#include <winsock2.h>

std::string DnsPacket::Encode(const DnsQuery& query)
{
    // Zaglavlje: oznaka DS, verzija, rezultat, ID i IPv4 u mrežnom poretku.
    std::string bytes("DS\x01", 3);
    bytes.push_back(static_cast<char>(query.Result));
    const auto id = htonl(query.Id);
    const auto address = htonl(query.Address);
    bytes.append(reinterpret_cast<const char*>(&id), sizeof(id));
    bytes.append(reinterpret_cast<const char*>(&address), sizeof(address));
    bytes.append(query.Name);
    return bytes;
}

bool DnsPacket::Decode(const char* data, int size, DnsQuery& query)
{
    if (size <= HeaderSize || size > MaxSize || std::memcmp(data, "DS\x01", 3) != 0)
        return false;
    const auto status = static_cast<unsigned char>(data[3]);
    if (status > static_cast<unsigned char>(DnsResult::Timeout))
        return false;

    std::string name(data + HeaderSize, size - HeaderSize);
    if (!NormalizeName(name))
        return false;

    std::uint32_t id, address;
    std::memcpy(&id, data + 4, sizeof(id));
    std::memcpy(&address, data + 8, sizeof(address));
    query.Id = ntohl(id);
    query.Address = ntohl(address);
    query.Result = static_cast<DnsResult>(status);
    std::memcpy(query.Name, name.c_str(), name.size() + 1);
    return query.Result == DnsResult::Found || query.Address == 0;
}
