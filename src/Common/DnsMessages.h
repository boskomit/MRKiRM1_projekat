#pragma once

// Svaki proces ima jedan protokolski automat i jedan UDP kanal.
enum AutomateId : unsigned char
{
    ProtocolId,
    ChannelId,
    UserId
};

enum class DnsEvent : unsigned short
{
    StartChannel = 1,
    ChannelReady,
    ClientReady,
    ResolveName,
    SendDatagram,
    DatagramReceived,
    QueryTimeout,
    ShowResult
};

enum class ServerRole { Local, Root };
enum class DnsResult { Found, NameNotFound, Timeout };
