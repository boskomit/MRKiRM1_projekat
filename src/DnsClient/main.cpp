#include <iostream>
#include <memory>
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
    std::unique_ptr<UdpChannel> channel;
    if (demo)
        channel = std::make_unique<DemoChannel>();
    else
        channel = std::make_unique<UdpChannel>();
    if (!demo && !channel->Open(system, 0))
        return 4;
    if (RunStartup(system, client, *channel, &user) != 0)
        return 1;

    if (demo)
        std::cout << "DEMO: simulated replies for portal.test and mail.test, no UDP.\n";
    if (automatic)
    {
        if (argc == 2)
        {
            user.Submit("portal.test");
            user.Submit("mail.test");
            if (!demo)
                user.Submit("mail.test");
            user.Submit("unknown.test");
            if (demo)
                user.Submit("timeout.test");
        }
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
