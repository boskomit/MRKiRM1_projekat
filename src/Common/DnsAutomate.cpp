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

void DnsAutomate::SendSignal(AutomateId target, DnsEvent event, uint32 instance)
{
    PrepareNewMessage(0, static_cast<uint16>(event));
    SetMsgToAutomate(target);
    SetMsgObjectNumberTo(instance);
    SendMessage(GetMbxId());
}

bool DnsAutomate::IsReady()
{
    return GetState() == Ready;
}

constexpr uint16 QueryParam = 1;

void DnsAutomate::SendQuery(AutomateId target, DnsEvent event, DnsQuery query, uint32 instance)
{
    PrepareNewMessage(sizeof(query) + 8, static_cast<uint16>(event));
    SetMsgToAutomate(target);
    SetMsgObjectNumberTo(instance);
    AddParam(QueryParam, sizeof(query), reinterpret_cast<uint8*>(&query));
    SendMessage(GetMbxId());
}

bool DnsAutomate::ReadQuery(DnsQuery& query)
{
    uint32 length = 0;
    uint8* data = GetParam(QueryParam, length);
    if (!data || length != sizeof(query))
        return false;
    memcpy(&query, data, sizeof(query));
    return memchr(query.Name, '\0', sizeof(query.Name)) != nullptr;
}

void InitDnsKernel(FSMSystem& system)
{
    // Jedan prolaz tajmera može odjednom poslati odgovore za sve aktivne upite.
    uint32 counts[] = { 50, 50, MaxPending + 8 * MaxQueued, 10 };
    uint32 lengths[] = { 128, 256, 512, 1024 };
    LogAutomateNew::SysClearLogFlag();
    system.InitKernel(4, counts, lengths, 0, Timer100ms);
}

int RunStartup(FSMSystem& system, DnsAutomate& protocol, UdpChannel& channel, DnsAutomate* user)
{
    InitDnsKernel(system);
    system.Add(&protocol, ProtocolId, 1);
    system.Add(&channel, ChannelId, 1);
    if (user)
        system.Add(user, UserId, 1);

    channel.Start();
    system.Start();
    return channel.IsReady() && protocol.IsReady() && (!user || user->IsReady()) ? 0 : 1;
}
