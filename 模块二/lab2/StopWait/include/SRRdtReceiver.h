#ifndef SR_RDT_RECEIVER_H
#define SR_RDT_RECEIVER_H
#include "RdtReceiver.h"
#include <deque>

class SRRdtReceiver : public RdtReceiver
{
private:
    int expectSequenceNumberRcvd; // 期待收到的下一个报文序号
    Packet lastAckPkt;            // 上次发送的确认报文
    int winBase;                  // 窗口基序号
    int winLenth;                 // 窗口大小
    int seqWidth;                 // 报文序号大小
    std::deque<SRPacket> window;  // 接收窗口

public:
    SRRdtReceiver();
    virtual ~SRRdtReceiver();

public:
    void receive(const Packet &packet); // 接收报文，将被NetworkService调用
};

#endif