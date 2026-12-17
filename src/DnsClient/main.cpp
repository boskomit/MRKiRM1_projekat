#include <iostream>
#include <string>
#include "DnsClient.h"
#include "UserAuto.h"
#include "DemoChannel.h"

int main(int argc, char* argv[])
{
    const bool demo = argc >= 2 && std::string(argv[1]) == "--demo";
    if (demo)
    {
        ++argv;
        --argc;
    }
    bool automatic = argc >= 2 && std::string(argv[1]) == "--auto";
    if (argc > 1 && !automatic)
    {
        std::cerr << "Usage: DnsClient.exe [--demo] [--auto [name ...]]\n";
        return 2;
    }

    FSMSystem system(3, 1);
    DnsClient client;
    UserAuto user(system);
    UdpChannel network;
    DemoChannel simulation;
    UdpChannel& channel = demo ? simulation : network;
    if (!demo && !network.Open(system, 0))
        return 4;
    if (RunStartup(system, client, channel, &user) != 0)
        return 1;

    if (demo)
        std::cout << "DEMO: simulated replies for portal.test and mail.test, no UDP.\n";
    if (automatic)
    {
        if (argc == 2 && demo)
            for (auto name : { "portal.test", "mail.test", "unknown.test", "timeout.test" })
                user.Submit(name);
        if (argc == 2 && !demo)
            for (auto name : { "portal.test", "mail.test", "mail.test", "unknown.test" })
                user.Submit(name);
        for (int i = 2; i < argc; ++i)
            user.Submit(argv[i]);
    }
    else
    {
        std::string name;
        while (std::cout << "Name (exit to quit): " && std::getline(std::cin, name) && name != "exit")
            user.Submit(name);
    }
    return 0;
}
