#include "Global.h"
#include "TCPRdtSender.h"
#include <iostream>

TCPSender::TCPSender() : expectSequenceNumberSend(0), waitingState(false), winLenth(4), winBase(0), seqWidth(8), ackedCount(0)
{
}

TCPSender::~TCPSender()
{
}

bool TCPSender::getWaitingState()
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

bool TCPSender::send(const Message &message)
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
    this->window.push_back(this->packetWaitingAck); // 将数据包加入发送窗口
    pUtils->printPacket("发送方发送报文", this->packetWaitingAck);

    if (this->winBase == this->expectSequenceNumberSend) // 如果窗口基序号等于当前发送序号，启动定时器
    {
        pns->startTimer(SENDER, Configuration::TIME_OUT, this->winBase); // 启动发送方定时器
    }
    pns->sendToNetworkLayer(RECEIVER, this->packetWaitingAck); // 调用模拟网络环境的sendToNetworkLayer，通过网络层发送到对方

    this->expectSequenceNumberSend = (this->expectSequenceNumberSend + 1) % (this->seqWidth); // 更新发送序号
    return true;
}

void TCPSender::receive(const Packet &ackPkt)
{
    if (this->window.empty()) // 如果发送窗口为空，直接返回
    {
        return;
    }
    int checkSum = pUtils->calculateCheckSum(ackPkt);
    if (checkSum == ackPkt.checksum)
    {
        if ((ackPkt.acknum - this->winBase + this->seqWidth) % this->seqWidth < this->window.size())
        {
            std::cout << "window before:";
            for (int i = 0; i < this->window.size(); i++)
            {
                std::cout << this->window.at(i).seqnum << " ";
            }
            std::cout << std::endl;
            pUtils->printPacket("发送方正确收到确认", ackPkt);

            pns->stopTimer(SENDER, this->winBase); // 关闭base定时器
            while (this->winBase != (ackPkt.acknum + 1) % this->seqWidth)
            {
                window.pop_front();
                this->winBase = (this->winBase + 1) % this->seqWidth;
            } // 更新窗口，移除已确认的数据包

            std::cout << "window after:";
            for (int i = 0; i < this->window.size(); i++)
            {
                std::cout << this->window.at(i).seqnum << " ";
            }
            std::cout << std::endl;

            this->ackedCount = 0;
            if (window.size() != 0)
            {
                pns->startTimer(SENDER, Configuration::TIME_OUT, this->winBase); // 以基准包的序号开启计时器
            }
        }
        else
        {
            pUtils->printPacket("发送方收到重复确认", ackPkt);
            this->ackedCount++;
            if (this->ackedCount >= 3 && !this->window.empty()) // 收到3个重复ACK，快速重传
            {
                pns->setRunMode(0); // 切换到VERBOS模式打印信息
                pUtils->printPacket("发送方收到3个重复确认，快速重传报文", this->window.front());
                pns->sendToNetworkLayer(RECEIVER, this->window.front());
                this->ackedCount = 0; // 重传后重置计数器
                pns->setRunMode(1);   // 切换回安静模式
            }
        }
        return;
    }
    else
    {
        pUtils->printPacket("发送方收到损坏的确认报文", ackPkt);
        return;
    }
}

void TCPSender::timeoutHandler(int seqNum)
{
    pns->stopTimer(SENDER, seqNum);
    pns->startTimer(SENDER, Configuration::TIME_OUT, seqNum);
    pUtils->printPacket("发送方定时器时间到，重发报文", this->window.front());
    pns->sendToNetworkLayer(RECEIVER, this->window.front());
}