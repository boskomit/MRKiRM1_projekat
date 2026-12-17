#include <iostream>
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
    const auto peer = role == ServerRole::Local ? LocalServer : RootServer;
    if (!channel.Open(system, peer.Port))
        return 4;
    if (RunStartup(system, server, channel) != 0)
        return 1;

    std::thread dispatcher([&system] { system.Start(); });
    std::cout << "Serving UDP. Type exit to stop." << std::endl;
    std::string line;
    while (std::getline(std::cin, line) && line != "exit")
        std::cout << "Type exit to stop." << std::endl;
    channel.RequestStop();
    dispatcher.join();
    return 0;
}
