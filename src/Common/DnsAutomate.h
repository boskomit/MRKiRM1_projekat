#pragma once

#include "fsm.h"
#include "fsmSystem.h"
#include "stdMsgpc16pl16.h"
#include "DnsMessages.h"

class DnsAutomate : public FiniteStateMachine
{
public:
    DnsAutomate(AutomateId id, uint8 stateCount);
    bool IsReady();

protected:
    enum State : uint8 { Starting, Ready };
    void SendSignal(AutomateId target, DnsEvent event);
    void SendQuery(AutomateId target, DnsEvent event, DnsQuery query);
    bool ReadQuery(DnsQuery& query);
    void OnStart(DnsEvent event, PROC_FUN_PTR handler);

private:
    stdMsg_pc16_pl16 Coding;
    MessageInterface* GetMessageInterface(uint32 id) override;
    void SetDefaultHeader(uint8 coding) override;
    void SetDefaultFSMData() override;
};

class UdpChannel;
int RunStartup(FSMSystem& system, DnsAutomate& protocol, UdpChannel& channel,
    DnsAutomate* user = nullptr);
