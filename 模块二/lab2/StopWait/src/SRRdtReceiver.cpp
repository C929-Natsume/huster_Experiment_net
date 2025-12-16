#include "Global.h"
#include "SRRdtReceiver.h"

SRRdtReceiver::SRRdtReceiver() : expectSequenceNumberRcvd(0), winBase(0), winLenth(4), seqWidth(8)
{
    lastAckPkt.acknum = -1; // 初始状态下，上次发送的确认包的确认序号为-1，使得当第一个接受的数据包出错时该确认报文的确认号为-1
    lastAckPkt.checksum = 0;
    lastAckPkt.seqnum = -1; // 忽略该字段
    for (int i = 0; i < Configuration::PAYLOAD_SIZE; i++)
    {
        lastAckPkt.payload[i] = '.';
    }
    lastAckPkt.checksum = pUtils->calculateCheckSum(lastAckPkt);
    for (int i = 0; i < winLenth; i++)
    {
        SRPacket srpkt;
        window.push_back(srpkt); // 初始化接收窗口
    }
}

SRRdtReceiver::~SRRdtReceiver()
{
}

void SRRdtReceiver::receive(const Packet &packet)
{
    // 检查校验和是否正确
    int checkSum = pUtils->calculateCheckSum(packet);

    if (checkSum == packet.checksum)
    {
        int offset = (packet.seqnum - this->winBase + this->seqWidth) % this->seqWidth;
        if (offset < this->winLenth && !window.at(offset).acknowledged)
        {
            window.at(offset).pkt = packet;
            window.at(offset).acknowledged = true;

            std::cout << "RecWindow before:";
            for (int i = 0; i < this->window.size(); i++)
            {
                if (this->window.at(i).acknowledged)
                {
                    std::cout << this->window.at(i).pkt.seqnum << " ";
                }
                else
                {
                    std::cout << "_ ";
                }
            }
            std::cout << std::endl;

            pUtils->printPacket("接收方正确收到发送方的报文", packet);

            while (window.front().acknowledged)
            {
                Message msg;
                memcpy(msg.data, window.front().pkt.payload, sizeof(window.front().pkt.payload));
                pns->delivertoAppLayer(RECEIVER, msg);
                this->winBase = (this->winBase + 1) % seqWidth;
                SRPacket srpkt;
                srpkt.acknowledged = false;
                srpkt.pkt.seqnum = -1;
                window.pop_front();
                window.push_back(srpkt);
            }

            std::cout << "RecWindow after:";
            for (int i = 0; i < this->window.size(); i++)
            {
                if (this->window.at(i).acknowledged)
                {
                    std::cout << this->window.at(i).pkt.seqnum << " ";
                }
                else
                {
                    std::cout << "_ ";
                }
            }
            std::cout << std::endl;

            lastAckPkt.acknum = packet.seqnum; // 确认序号等于收到的报文序号
            lastAckPkt.checksum = pUtils->calculateCheckSum(lastAckPkt);
            pUtils->printPacket("接收方发送确认报文", lastAckPkt);
            pns->sendToNetworkLayer(SENDER, lastAckPkt); // 调用模拟网络环境的sendToNetworkLayer，通过网络层发送确认报文到对方
        }
        else
        {
            pUtils->printPacket("接收方没有正确收到发送方的报文,报文重复", packet);
            lastAckPkt.acknum = packet.seqnum; // 重新发送上次的确认报文
            lastAckPkt.checksum = pUtils->calculateCheckSum(lastAckPkt);
            pUtils->printPacket("接收方重新发送上次的确认报文", lastAckPkt);
            pns->sendToNetworkLayer(SENDER, lastAckPkt); // 调用模拟网络环境的sendToNetworkLayer，通过网络层发送上次的确认报文
            return;
        }
    }
    else
    {
        pUtils->printPacket("接收方没有正确收到发送方的报文,数据校验错误", packet);
        pUtils->printPacket("接收方重新发送上次的确认报文", lastAckPkt);
        pns->sendToNetworkLayer(SENDER, lastAckPkt); // 调用模拟网络环境的sendToNetworkLayer，通过网络层发送上次的确认报文
        return;
    }
}