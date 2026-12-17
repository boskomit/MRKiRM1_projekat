#include "DnsClient.h"
#include "UserAuto.h"

int main()
{
    FSMSystem system(3, 1);
    DnsClient client;
    UserAuto user(system);
    return RunStartup(system, client, &user);
}
