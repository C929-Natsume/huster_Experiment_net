#pragma once
#include "winsock2.h"
#include <stdio.h>
#include <iostream>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

void sendResponse(char *filename, char *extname, SOCKET s);
void sendData(char *filename, SOCKET s);

int main()
{
    WSADATA wsaData;
    bool first_connetion = true;

    // 初始化Winsock
    int nRc = WSAStartup(0x0202, &wsaData);
    if (nRc)
    {
        cout << "Winsock初始化失败" << endl;
        WSAGetLastError();
        return -1;
    }
    if (wsaData.wVersion != 0x0202)
    {
        cout << "Winsock版本不正确" << endl;
        WSAGetLastError();
        return -1;
    }
    cout << "Winsock初始化成功" << endl;

    // 监听socket
    SOCKET srvSocket;
    sockaddr_in srvAddr, clientAddr;
    // 创建监听socket
    srvSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (srvSocket == INVALID_SOCKET)
    {
        cout << "Socket创建失败" << endl;
        WSAGetLastError();
        return -1;
    }
    cout << "Socket创建成功" << endl;

    int srvPort; // 监听端口号
    cout << "请输入监听端口号：";
    cin >> srvPort;
    char srvIP[20]; // 监听IP地址
    cout << "请输入监听IP地址：";
    cin >> srvIP;
    srvAddr.sin_family = AF_INET;
    srvAddr.sin_port = htons(srvPort);
    srvAddr.sin_addr.s_addr = inet_addr(srvIP);

    // 主目录路径
    char fileAddr[40], fileName[40];
    cout << "请输入主目录：";
    cin >> fileAddr;

    // 监听绑定
    nRc = bind(srvSocket, (LPSOCKADDR)&srvAddr, sizeof(srvAddr));
    if (nRc == SOCKET_ERROR)
    {
        cout << "Socket绑定失败" << endl;
        WSAGetLastError();
        return -1;
    }
    cout << "Socket绑定成功" << endl;

    // 设置监听状态
    nRc = listen(srvSocket, 5);
    if (nRc == SOCKET_ERROR)
    {
        cout << "设置监听状态失败" << endl;
        WSAGetLastError();
        return -1;
    }
    cout << "设置监听状态成功" << endl;

    // 客户端地址
    clientAddr.sin_family = AF_INET;
    int addrLen = sizeof(clientAddr);

    while (TRUE)
    {
        // 接受客户端连接请求，产生会话socket
        SOCKET clientSocket = accept(srvSocket, (LPSOCKADDR)&clientAddr, &addrLen);
        if (clientSocket == INVALID_SOCKET)
        {
            cout << "与客户连接失败" << endl;
            WSAGetLastError();
            continue;
        }
        cout << "与客户连接成功" << endl;
        cout << "客户端IP地址：" << inet_ntoa(clientAddr.sin_addr) << endl;
        cout << "客户端端口号：" << htons(clientAddr.sin_port) << endl;

        // 设置接收缓冲区
        char recvBuf[4096];
        // 接收数据
        nRc = recv(clientSocket, recvBuf, 4096, 0);
        if (nRc == SOCKET_ERROR)
        {
            cout << "接收数据失败" << endl;
            WSAGetLastError();
            closesocket(clientSocket);
            continue;
        }
        cout << "接收数据成功" << endl;
        cout << "从客户端收到" << nRc << "字节数据:\n"
             << recvBuf << endl;

        // 获取请求的文件名和后缀
        char file_name[30] = "", ext_name[10] = "";
        // 解析请求行，获取请求的文件名和后缀
        for (int i = 0; i < nRc; i++)
        {
            if (recvBuf[i] == '/')
            {
                int j = 0;
                i++;
                while (i < nRc && recvBuf[i] != ' ')
                {
                    file_name[j++] = recvBuf[i++];
                }
                file_name[j] = '\0';
                break;
            }
        }
        for (int i = 0; i < nRc; i++)
        {
            if (recvBuf[i] == '.')
            {
                int j = 0;
                i++;
                while (i < nRc && recvBuf[i] != ' ')
                {
                    ext_name[j++] = recvBuf[i++];
                }
                ext_name[j] = '\0';
                break;
            }
        }
        cout << "请求文件名：" << file_name << endl;
        cout << "请求文件后缀：" << ext_name << endl;
        cout << "主目录路径：" << fileAddr << endl;
        cout << "完整文件路径：";

        // 组合完整文件路径
        strcpy(fileName, fileAddr);
        if (fileAddr[strlen(fileAddr) - 1] != '/')
            strcat(fileName, "/");
        strcat(fileName, file_name);
        cout << fileName << endl;

        // 处理HTTP请求并发送响应
        sendResponse(fileName, ext_name, clientSocket);
        sendData(fileName, clientSocket);

        // 关闭会话socket
        closesocket(clientSocket);
    }

    // 关闭监听socket
    closesocket(srvSocket);
    WSACleanup();
    return 0;
}

void sendResponse(char *filename, char *extname, SOCKET s)
{
    if (filename[0] == '/' && filename[1] == 0)
    {
        cout << "默认访问index.html文件" << endl;
        strcpy(filename, "./index.html");
        strcpy(extname, "html");
    }
    if (filename[0] == '/')
    {
        char temp[2] = ".";
        strcat(temp, filename);
        strcpy(filename, temp);
    }
    char contentType[20] = "";
    if (strcmp(extname, "html") == 0)
        strcpy(contentType, "text/html");
    if (strcmp(extname, "gif") == 0)
        strcpy(contentType, "image/gif");
    if (strcmp(extname, "jpg") == 0)
        strcpy(contentType, "image/jpeg");
    if (strcmp(extname, "jpeg") == 0)
        strcpy(contentType, "image/jpeg");
    if (strcmp(extname, "png") == 0)
        strcpy(contentType, "image/png");

    char sendContentType[40] = "Content-Type: ";
    strcat(sendContentType, contentType);
    strcat(sendContentType, "\r\n");

    const char *okFind = "HTTP/1.1 200 OK\r\n";           // 200 OK
    const char *notFind = "HTTP/1.1 404 NOT FOUND\r\n";   // 404 Not Found
    const char *forbidden = "HTTP/1.1 403 FORBIDDEN\r\n"; // 403 Forbidden

    if (strcmp(filename, "./test/private.txt") == 0)
    { // 403 禁止访问
        if (send(s, forbidden, strlen(forbidden), 0) == SOCKET_ERROR)
        {
            cout << "发送失败！" << endl;
            return;
        }
        if (send(s, sendContentType, strlen(sendContentType), 0) == SOCKET_ERROR)
        {
            cout << "发送失败！" << endl;
            return;
        }
        cout << "403 客户端请求禁止访问文件！" << endl;
        return;
    }

    FILE *fp = fopen(filename, "rb");
    if (fp == NULL)
    { // 404 无法查找到文件
        if (send(s, notFind, strlen(notFind), 0) == SOCKET_ERROR)
        {
            cout << "发送失败！" << endl;
            return;
        }
        cout << "404 客户端请求文件未找到！" << endl;
        return;
    }
    else
    { // 200 文件查找成功
        if (send(s, okFind, strlen(okFind), 0) == SOCKET_ERROR)
        {
            cout << "发送失败！" << endl;
            return;
        }
        cout << "200 客户端请求文件查找成功！" << endl;
    }
    if (contentType)
    {
        if (send(s, sendContentType, strlen(sendContentType), 0) == SOCKET_ERROR)
        {
            cout << "发送失败！" << endl;
            return;
        }
    }
    if (send(s, "\r\n", 2, 0) == SOCKET_ERROR)
    {
        cout << "发送失败！" << endl;
        return;
    }
    return;
}

void sendData(char *filename, SOCKET s)
{
    FILE *fp = fopen(filename, "rb");
    if (fp == NULL)
    {
        cout << "文件打开失败，无法发送数据！" << endl;
        return;
    }

    fseek(fp, 0L, SEEK_END);
    int dataLen = ftell(fp);
    char *p = (char *)malloc(dataLen + 1);
    fseek(fp, 0L, SEEK_SET);
    fread(p, dataLen, 1, fp);
    if (send(s, p, dataLen, 0) == SOCKET_ERROR)
    {
        cout << "发送数据失败！" << endl;
        free(p);
    }

    cout << "发送数据成功！共发送" << dataLen << "字节数据。" << endl;
    fclose(fp);
    return;
}