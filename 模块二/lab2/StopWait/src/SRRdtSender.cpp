#include "Global.h"
#include "SRRdtSender.h"
#include <iostream>

SRSender::SRSender() : expectSequenceNumberSend(0), waitingState(false), winLenth(4), winBase(0), seqWidth(8)
{
}

SRSender::~SRSender()
{
}

bool SRSender::getWaitingState()
{
    if (this->window.size() >= this->winLenth)
    {
        this->waitingState = true;
    }
    else
    {
        this->waitingState = false;
    }
    return waitingState;
}

bool SRSender::send(const Message &message)
{
    if (this->getWaitingState())
    {
        return false;
    }

    this->packetWaitingAck.acknum = -1; // 忽略该字段
    this->packetWaitingAck.seqnum = this->expectSequenceNumberSend;
    this->packetWaitingAck.checksum = 0;
    memcpy(this->packetWaitingAck.payload, message.data, sizeof(message.data));
    this->packetWaitingAck.checksum = pUtils->calculateCheckSum(this->packetWaitingAck);
    SRPacket srpkt;
    srpkt.pkt = this->packetWaitingAck;
    this->window.push_back(srpkt); // 将数据包加入发送窗口
    pUtils->printPacket("发送方发送报文", this->packetWaitingAck);

    pns->startTimer(SENDER, Configuration::TIME_OUT, this->expectSequenceNumberSend); // 启动发送方定时器
    pns->sendToNetworkLayer(RECEIVER, this->packetWaitingAck);                        // 调用模拟网络环境的sendToNetworkLayer，通过网络层发送到对方

    this->expectSequenceNumberSend = (this->expectSequenceNumberSend + 1) % (this->seqWidth); // 更新发送序号
    return true;
}

void SRSender::receive(const Packet &ackPkt)
{
    if (this->window.empty()) // 如果发送窗口为空，直接返回
    {
        return;
    }
    int checkSum = pUtils->calculateCheckSum(ackPkt);
    if (checkSum == ackPkt.checksum)
    {
        int offset = (ackPkt.acknum - this->winBase + this->seqWidth) % this->seqWidth;
        if (offset < this->window.size() && !this->window[offset].acknowledged)
        {
            std::cout << "SendWindow before:";
            for (int i = 0; i < this->window.size(); i++)
            {
                std::cout << this->window.at(i).pkt.seqnum << " ";
            }
            std::cout << std::endl;

            this->window[offset].acknowledged = true;                // 标记该数据包已被确认
            pns->stopTimer(SENDER, this->window[offset].pkt.seqnum); // 停止该数据包的定时器
            pUtils->printPacket("发送方正确收到确认", ackPkt);

            // 移动窗口基序号，移除已确认的数据包
            while (!this->window.empty() && this->window.front().acknowledged)
            {
                this->window.pop_front();                               // 移除已确认的数据包
                this->winBase = (this->winBase + 1) % (this->seqWidth); // 更新窗口基序号
            }

            std::cout << "SendWindow after:";
            for (int i = 0; i < this->window.size(); i++)
            {
                std::cout << this->window.at(i).pkt.seqnum << " ";
            }
            std::cout << std::endl;
        }
        else
        {
            // 重复确认，忽略
            pUtils->printPacket("发送方收到重复确认", ackPkt);
        }
    }
    else
    {
        pUtils->printPacket("发送方收到损坏的确认", ackPkt);
    }
}

void SRSender::timeoutHandler(int seqNum)
{
    pns->stopTimer(SENDER, seqNum);
    pns->startTimer(SENDER, Configuration::TIME_OUT, seqNum); // 重启发送方定时器

    int offset = (seqNum - this->winBase + this->seqWidth) % this->seqWidth;
    if (offset < this->window.size())
    {
        SRPacket &srpkt = this->window[offset];
        pns->sendToNetworkLayer(RECEIVER, srpkt.pkt); // 重新发送数据包
        pUtils->printPacket("发送方定时器时间到，重发报文", srpkt.pkt);
    }
}