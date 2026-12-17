#include "DnsServer.h"
#include "UdpChannel.h"
#include "ServerDemo.h"
#include <cstdio>
#include <cstring>

int main(int argc, char* argv[])
{
    if (argc == 2 && std::strcmp(argv[1], "--demo") == 0)
        return RunServerDemo();
    if (argc != 2 || (std::strcmp(argv[1], "local") && std::strcmp(argv[1], "root")))
    {
        std::fputs("Usage: DnsServer.exe local|root|--demo\n", stderr);
        return 2;
    }

    ServerRole role = std::strcmp(argv[1], "local") == 0 ? ServerRole::Local : ServerRole::Root;
    FSMSystem system(2, 1);
    DnsServer server(system, role);
    if (!server.LoadTable())
        return 3;
    UdpChannel channel;
    return RunStartup(system, server, channel);
}
