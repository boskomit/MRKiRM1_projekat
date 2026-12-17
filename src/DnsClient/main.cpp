#include <iostream>
#include <string>
#include "DnsClient.h"
#include "UserAuto.h"
#include "DemoChannel.h"

int main(int argc, char* argv[])
{
    bool automatic = argc >= 2 && std::string(argv[1]) == "--auto";
    if (argc > 1 && !automatic)
    {
        std::cerr << "Usage: DnsClient.exe [--auto [name ...]]\n";
        return 2;
    }

    FSMSystem system(3, 1);
    DnsClient client;
    UserAuto user(system);
    DemoChannel channel;
    if (RunStartup(system, client, channel, &user) != 0)
        return 1;

    std::cout << "DEMO: simulated replies for portal.test and mail.test, no UDP.\n";
    if (automatic)
    {
        if (argc == 2)
            for (auto name : { "portal.test", "mail.test", "unknown.test", "timeout.test" })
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
