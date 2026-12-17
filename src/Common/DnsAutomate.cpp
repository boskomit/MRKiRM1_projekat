#include "DnsAutomate.h"
#include "UdpChannel.h"

// Jedno sanduče po procesu. Kernel bira primaoca prema tipu i broju instance.
DnsAutomate::DnsAutomate(AutomateId id, uint8 stateCount)
    : FiniteStateMachine(id, 0, 1, stateCount, 8)
{
}

MessageInterface* DnsAutomate::GetMessageInterface(uint32 id)
{
    if (id != 0)
        throw TErrorObject(__LINE__, __FILE__, 0x01010400);
    return &Coding;
}

void DnsAutomate::SetDefaultHeader(uint8 coding)
{
    SetMsgInfoCoding(coding);
    SetMessageFromData();
}

void DnsAutomate::SetDefaultFSMData()
{
    SetState(Starting);
}

void DnsAutomate::OnStart(DnsEvent event, PROC_FUN_PTR handler)
{
    SetDefaultFSMData();
    InitEventProc(Starting, static_cast<uint16>(event), handler);
}

void DnsAutomate::SendSignal(AutomateId target, DnsEvent event)
{
    PrepareNewMessage(0, static_cast<uint16>(event));
    SetMsgToAutomate(target);
    SetMsgObjectNumberTo(0);
    SendMessage(GetMbxId());
}

bool DnsAutomate::IsReady()
{
    return GetState() == Ready;
}

int RunStartup(FSMSystem& system, DnsAutomate& protocol, DnsAutomate* user)
{
    UdpChannel channel;
    uint32 counts[] = { 50, 50, 50, 10 };
    uint32 lengths[] = { 128, 256, 512, 1024 };
    LogAutomateNew::SysClearLogFlag();
    system.InitKernel(4, counts, lengths);
    system.Add(&protocol, ProtocolId, 1);
    system.Add(&channel, ChannelId, 1);
    if (user)
        system.Add(user, UserId, 1);

    channel.Start();
    system.Start();
    return channel.IsReady() && protocol.IsReady() && (!user || user->IsReady()) ? 0 : 1;
}
