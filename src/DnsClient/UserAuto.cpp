#include "UserAuto.h"
#include <cstdio>

UserAuto::UserAuto(FSMSystem& system)
    : DnsAutomate(UserId, 2), System(system)
{
}

void UserAuto::Initialize()
{
    OnStart(DnsEvent::ClientReady, static_cast<PROC_FUN_PTR>(&UserAuto::OnClientReady));
}

void UserAuto::OnClientReady()
{
    SetState(Ready);
    std::puts("UserAuto: Ready");
    System.StopSystem();
}
