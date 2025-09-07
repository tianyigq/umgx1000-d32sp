// =======================================
// Unit   : socket 对象 (KYSockObj.h)
// Version: 2.0.4.0 (build 2010.11.04)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYSockObj_H_
#define _KYSockObj_H_

#ifndef _WIN32
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#else
#pragma  comment(lib, "WS2_32.lib")
#endif
#include "KYHandles.h"
#include "KYMemBlock.h"
#include "KYAsynchRun.h"


// KYLib 2.0 开始使用 KYLib 命名空间
namespace KYLib
{

class TKYBaseSocket;
class TKYSockRecvThread;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 重定义 socket 相关的类型 */

#ifdef _WIN32
typedef SOCKET          TSocket;
typedef sockproto       TSockProto;
#else
typedef int             TSocket;
//typedef sockproto       TSockProto;
#endif
typedef linger          TLinger;

typedef fd_set          TFDSet;
typedef timeval         TTimeVal;

typedef in_addr         TInAddr;
typedef sockaddr        TSockAddr;
typedef sockaddr_in     TSockAddrIn;

typedef netent          TNetEnt;
typedef hostent         THostEnt;
typedef servent         TServEnt;
typedef protoent        TProtoEnt;

#ifdef _WIN32
typedef OVERLAPPED      TOverlapped;
#endif

// TCP keep-alive option
typedef struct
{
   Longword             OnOff;         // 开关 {0: 不检测, 1: 检测}
   Longword             IdleTime;      // 首次 KeepAlive 检测前的TCP空闲时间(毫秒)
   Longword             Interval;      // 两次 KeepAlive 检测间的时间间隔(毫秒)
} TTCPKeepAlive;

// TOnSocketEvent 事件类型
typedef void (TObject::*TDoSocketEvent)(void* Sender, TKYBaseSocket* ASocket);
typedef struct
{
   TDoSocketEvent       Method;
   void*                Object;
} TOnSocketEvent;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 常量定义 */

// 常量
#define Sock_BufferSize                8192              // Socket 接收缓冲区尺寸
#ifndef INVALID_SOCKET
#define INVALID_SOCKET                 -1                // 无效 socket 句柄
#endif
#ifndef SOCKET_ERROR
#define SOCKET_ERROR                   -1                // Socket 错误
#endif

// 异常信息
const char* const SockExcept_Startup   = "WSAStartup failure";

// socket 函数名(Function name)
const char* const SockFN_Socket        = "socket";
const char* const SockFN_Shutdown      = "shutdown";
const char* const SockFN_CloseSocket   = "closesocket";
const char* const SockFN_Connect       = "connect";
const char* const SockFN_Bind          = "bind";
const char* const SockFN_Listen        = "listen";
const char* const SockFN_Accept        = "accept";
const char* const SockFN_Select        = "select";
const char* const SockFN_Recv          = "recv";
const char* const SockFN_Send          = "send";
const char* const SockFN_RecvFrom      = "recvfrom";
const char* const SockFN_SendTo        = "sendto";
const char* const SockFN_GetSockOpt    = "getsockopt";
const char* const SockFN_SetSockOpt    = "setsockopt";
const char* const SockFN_IOCtlSocket   = "ioctlsocket";
const char* const SockFN_GetSockName   = "getsockname";
const char* const SockFN_GetPeerName   = "getpeername";
const char* const SockFN_GetHostName   = "gethostname";
const char* const SockFN_GetHostByAddr = "gethostbyaddr";
const char* const SockFN_GetHostByName = "gethostbyname";

// 地址常量
const KYString    Sock_LocalHost       = "LOCALHOST";
const KYString    Sock_LocalAddr       = "127.0.0.1";
const KYString    Sock_Broadcast       = "255.255.255.255";

// 错误信息
const KYString    SockErr_Call         = "call <socket::%s> error: %s (%d)";
const KYString    SockErr_NonOpened    = "socket is not opened";
const KYString    SockErr_NotAddress   = "the address is empty";
const KYString    SockErr_NotAccept    = "accept thread create failure";
const KYString    SockErr_NotChange    = "can't change attrib on opened socket";
const KYString    SockErr_NotCreate    = "can't create new socket";

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 公共函数 */

// 检查返回值
int   CheckSocketResult(int AResult, const char* AName, KYString& AError);

// 关闭并释放 socket 接收线程
void  FreeKYSockRecvThread(TKYSockRecvThread* &AThread, Longword ATimeout = 15000);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYBaseSocket - Socket 基类 */

class TKYBaseSocket
{
   friend class TKYSockRecvThread;

public:
   // Socket 协议项
   typedef struct
   {
      Byte           Type;             // 类型
      Byte           Domain;           // 协议族
      Word           Protocol;         // 协议
   } TProto;

public:
   TKYBaseSocket();
   virtual ~TKYBaseSocket();

   // 属性
   virtual bool      Active() const;                        // default: false
   void*             Data() const      { return FData; }    // default: NULL
   TProto            Proto() const     { return FProto; }   // default: {stStream, pfUnspec, spIP}
   TSocket           Handle() const    { return FHandle; }

   // 取当前 IP 地址
   KYString          LocalAddr() const;

   // 取当前端口号
   long              LocalPort() const;

   // 取远端的主机名, 可能会很慢, 不建议调用
   KYString          RemoteHost();

   // 取远端的 IP 地址
   KYString          RemoteAddr() const;

   // 取远端的端口号
   long              RemotePort() const;

   // 设置属性
   void              SetData(void* AData)    { FData = AData; }
   void              SetProto(const TProto& AProto);
   void              SetActive(bool AValue)  { if (AValue) Open(); else Close(); }

   // 加锁
   virtual void      Lock() const;

   // 解锁
   virtual void      Unlock() const;

   // 打开
   virtual bool      Open();

   // 关闭
   virtual void      Close();

   // 发送数据
   long              SendBuffer(const void* ABuffer, long ACount) const
                     { return send(FHandle, (const char*)ABuffer, ACount, 0); }

   // 发送无连接的数据
   long              SendBuffer(const KYString& AHost, long APort,
                                    const void* ABuffer, long ACount) const;

   // 发送数据
   long              SendText(const KYString& AText) const
                     { return SendBuffer((char*)AText, AText.Length()); }

   // 发送无连接的数据
   long              SendText(const KYString& AHost, long APort,
                              const KYString& AText) const
                     { return SendBuffer(AHost, APort, (char*)AText, AText.Length()); }

   // 接收数据长度
   long              RecvLength() const;

   // 接收数据
   long              RecvBuffer(void* ABuffer, long ACount) const
                     { return recv(FHandle, (char*)ABuffer, ACount, 0); }

   // 接收无连接的数据
   long              RecvBuffer(void* ABuffer, long ACount,
                            KYString& APeerIP, long& APeerPort) const;

   // 接收数据
   KYString          RecvText() const;

   // 接收无连接的数据
   KYString          RecvText(KYString& APeerIP, long& APeerPort) const;

protected:
   bool              DoOpen();
   void              DoClose(bool ANeedShutdown = false);

protected:
   // 事件
   TNotifyEvent      OnDestroy;

   TProto            FProto;
   TSocket           FHandle;

private:
   void*             FData;
   KYString          FRemoteHost;

public:
   // 本地主机名
   static KYString   LocalHost();

   // 根据句柄取当前 IP 和端口号
   static bool       LocalIPPort(TSocket AHandle, KYString& AIP, long& APort);

   // 根据句柄取远端 IP 和端口号
   static bool       RemoteIPPort(TSocket AHandle, KYString& AIP, long& APort);

   // 查找主机名并返回地址
   static TInAddr    LookupHost(const KYString& AHost);

   // 解析主机名的 IP 地址
   static KYString   ResolveHost(const KYString& AHost);

   // 初始化 socket
   static bool       InitSocket(TSockAddrIn& Addr, const KYString& AHost,
                                        long APort, bool AnyAddr = false);

   // 取错误码及错误信息
   static int        LastError(const char* AName, KYString& AError)
                     { return CheckSocketResult(-1, AName, AError); }

   // 新建 socket
   static TSocket    NewSocket(const TProto& AProto)
                     { return socket(AProto.Domain, AProto.Type, AProto.Protocol); }

   // 关闭 socket
   static bool       CloseSocket(TSocket AHandle, bool ANeedShutdown = false);

   // 连接 socket
   static bool       Connect(TSocket AHandle, const KYString& AHost, long APort)
                     {
                        TSockAddrIn recAddr;
                        return InitSocket(recAddr, AHost, APort, false)
                              && (connect(AHandle, (TSockAddr*)&recAddr,
                                          sizeof(recAddr)) == 0);
                     }

   // 试着句柄绑定 IP 和端口号
   static bool       TryBind(TSocket AHandle, const KYString& AHost, long APort)
                     {
                        TSockAddrIn recAddr;
                        return InitSocket(recAddr, AHost, APort, true)
                              && (bind(AHandle, (TSockAddr*)&recAddr,
                                       sizeof(recAddr)) == 0);
                     }

   // 打开侦听
   static bool       Listen(TSocket AHandle, long AQueueSize = SOMAXCONN)
                     { return (listen(AHandle, AQueueSize) == 0); }

   // 接受连接
   static TSocket    Accept(TSocket AHandle, TSockAddrIn* Addr = NULL);

   // 设置 KeepAlive 参数
   // 1. AHandle     Socket 句柄
   // 2. AIsAlive    是否 KeepAlive 检测
   // 3. AIdle       首次 KeepAlive 检测前的TCP空闲时间(秒)
   // 4. AInterval   两次 KeepAlive 检测间的时间间隔(秒)
   // 5. ACount      检测尝试的次数, 如果检测包收到响应了, 则后面几次不再发送
   static void       SetKeepAlive(TSocket AHandle, bool AIsAlive,  long AIdle,
                                                   long AInterval, long ACount);

   // 设置 Linger 时长
   // 1. AHandle     Socket 句柄
   // 2. ALinger     拖延时长(秒), 若 ALinger < 0 则 SO_DONTLINGER
   static void       SetLinger(TSocket AHandle, long ALinger);

public:
   // Socket 类型值(Type)
   static const Byte stStream;         // stream socket
   static const Byte stDatagram;       // datagram socket
   static const Byte stRaw;            // raw-protocol interface
   static const Byte stRDM;            // reliably-delivered message
   static const Byte stSeqPacket;      // sequenced packet stream
   static const Byte stPacket;         // linux specific way of getting packets at
                                       // the dev level.  For writing rarp and
                                       // other similar things on the user level

   // Socket 协议族值(Protocol family)
   static const Byte pfUnspec;         // unspecified
   static const Byte pfLocal;          // Local to host (pipes and file-domain)
   static const Byte pfUnix;           // POSIX name for PF_LOCAL
   static const Byte pfFile;           // Another non-standard name for PF_LOCAL
   static const Byte pfINet;           // IP protocol family: UDP, TCP, etc.
   static const Byte pfAX25;           // Amateur Radio AX.25
   static const Byte pfImpLink;        // arpanet imp addresses
   static const Byte pfPup;            // pup protocols: e.g. BSP
   static const Byte pfCHAOS;          // mit CHAOS protocols
   static const Byte pfNS;             // XEROX NS protocols
   static const Byte pfIPX;            // Novell Internet Protocol
   static const Byte pfISO;            // ISO protocols
   static const Byte pfOSI;            // OSI is ISO
   static const Byte pfECMA;           // european computer manufacturers
   static const Byte pfDataKit;        // datakit protocols
   static const Byte pfCCITT;          // CCITT protocols, X.25 etc
   static const Byte pfSNA;            // IBM SNA
   static const Byte pfDECNet;         // DEC net
   static const Byte pfDLI;            // Direct data link interface
   static const Byte pfLAT;            // LAT
   static const Byte pfHyLink;         // NSC Hyperchannel
   static const Byte pfAppleTalk;      // Appletalk DDP
   static const Byte pfNetROM;         // Amateur radio NetROM
   static const Byte pfBridge;         // Multiprotocol bridge
   static const Byte pfATMPVC;         // ATM PVCs
   static const Byte pfX25;            // Reserved for X.25 project
   static const Byte pfINet6;          // IP version 6
   static const Byte pfRose;           // Amateur Radio X.25 PLP
   static const Byte pfDECnet;         // Reserved for DECnet project
   static const Byte pfNetBEUI;        // Alias to emulate 4.4BSD
   static const Byte pfSecurity;       // Security callback pseudo AF
   static const Byte pfKey;            // key management API
   static const Byte pfNetLink;        // emulate 4.4BSD
   static const Byte pfRoute;          // Alias to emulate 4.4BSD
   static const Byte pfPacket;         // Packet family
   static const Byte pfAsh;            // Ash
   static const Byte pfEcoNet;         // Acorn Econet
   static const Byte pfATMSVC;         // ATM SVCs
   static const Byte pfIRDA;           // IRDA sockets
   static const Byte pfPPPoX;          // PPPoX sockets
   static const Byte pfWANPipe;        // Wanpipe API sockets
   static const Byte pfBluetooth;      // Bluetooth sockets
   static const Byte pfIUCV;           // IUCV sockets
   static const Byte pfRxRPC;          // RxRPC sockets
   static const Byte pfVoiceView;      // VoiceView
   static const Byte pfFireFox;        // FireFox
   static const Byte pfUnknown1;       // Somebody is using this!
   static const Byte pfBan;            // Banyan

   static const Byte pfMax;            // protocol familiy maximum value

   // Socket 协议值(Protocol)
   static const Word spIP;             // dummy for IP
   static const Word spICMP;           // control message protocol
   static const Word spIGMP;           // group management protocol
   static const Word spGGP;            // Gateway-to-Gateway protocol
   static const Word spTCP;            // TCP
   static const Word spPUP;            // PUP
   static const Word spUDP;            // user datagram protocol
   static const Word spIDP;            // xns IDP
   static const Word spND;             // UNOFFICIAL net disk proto
   static const Word spRaw;            // raw IP packet

   static const Word spMax;            // protocol maximum value

private:
   // TKYBaseSocket 的静态成员初始化类
   static class TInitialization
   {
   public:
      TInitialization();
      ~TInitialization();
   } Inner_Initialization;

   friend class TInitialization;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYSocketBuffer - Socket 读写缓冲区类 */

class TKYSocketBuffer
{
public:
   TKYSocketBuffer(TKYBaseSocket* ASocket  = NULL,
                         Longword ATimeout = 30000);
   virtual ~TKYSocketBuffer();

   // 属性
   TKYBaseSocket*    Socket() const    { return FSocket; }
   Longword          Timeout() const   { return FTimeout; }

   // 设置属性
   void              SetSocket(TKYBaseSocket* ASocket){ FSocket  = ASocket; }
   void              SetTimeout(Longword ATimeout)    { FTimeout = ATimeout; }

   // 等待读数据, 若返回 true 则表示接收缓冲区有数据可读
   bool              WaitForRead(Longword ATimeout) const;

   // 等待写数据, 若返回 true 则表示发送缓冲区有数据可写
   bool              WaitForWrite(Longword ATimeout) const;

   // 读数据(最长等待 Timeout() 毫秒)
   long              Read(void* ABuffer, long ACount) const;

   // 写数据(最长等待 Timeout() 毫秒)
   long              Write(const void* ABuffer, long ACount) const;

protected:
private:
   TKYEvent*         FEvent;
   TKYBaseSocket*    FSocket;
   Longword          FTimeout;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYSockRecvThread - Socket 接收线程类 */

class TKYSockRecvThread: public TThread
{
   // Socket 项
   typedef struct
   {
      void*          Sender;
      TSocket        Handle;
      TKYBaseSocket* Socket;
   } TSockItem, *PSockItem;

public:
   TKYSockRecvThread();
   virtual ~TKYSockRecvThread();

   // 自定义数据, 默认值为: NULL
   void*             Data() const         { return FData; }

   // 根据索引读取 socket 项, AIndex 取值范围: [0..Count()-1]
   TKYBaseSocket*    Item(long AIndex) const;

   // 加入接收线程的 socket 项数
   long              Count() const;

   // 等待接收超时(毫秒), 默认值为: 5000
   // 除第一项以外, 后面加入线程项到开始接收时长大概为 Timeout() / 2
   Longword          Timeout() const      { return FTimeout; }

   // 设置自定义数据
   void              SetData(void* AData) { FData = AData; }

   // 设置等待接收超时(毫秒)
   // 若是一个接收线程负责多路 socket 接收, 建议不要设太长时间
   void              SetTimeout(Longword ATimeout) { FTimeout = ATimeout; }

   // 通知线程开始接收, 即在调用 Add(...) 方法之后, 需要调用 Notify() 通知
   void              Notify() const;

   // 关闭线程, 建议 FreeKYSockRecvThread 释放线程
   void              Close();

   // 清除所有接收 socket 项
   void              Clear();

   // 判断 socket 项是否存在
   bool              IsExist(TKYBaseSocket* ASocket) const;

   // 加入 socket 项
   bool              Add(void* Sender, TKYBaseSocket* ASocket);

   // 删除 socket 项
   bool              Delete(TKYBaseSocket* ASocket);

   // 事件
   TNotifyEvent      OnThreadStart;       // 线程开始时激发的事件
   TNotifyEvent      OnThreadEnd;         // 线程结束前激发的事件
   TNotifyEvent      OnTimeout;           // 接收超时时激发的事件
   TOnSocketEvent    OnReceive;           // 接收到数据时激发的事件

protected:
   virtual void      Execute();

   void              LockRead() const     { FLockRW->LockRead(); }
   void              UnlockRead() const   { FLockRW->UnlockRead(); }

   void              LockWrite() const    { FLockRW->LockWrite(); }
   void              UnlockWrite() const  { FLockRW->UnlockWrite(); }

private:
   void              DoCompareOfSocket(const TSockItem* AItem1,
                                       const TSockItem* AItem2, int& ACompare);
   void              DoCompareOfHandle(const TSockItem* AItem1,
                                       const TSockItem* AItem2, int& ACompare);
   void              DoDeletion(TSockItem* AItem);

   void              DoSocketDestroy(void* Sender);
   void              DoSocketRecv(TSocket AHandle, bool AClosed = false);

#ifdef _WIN32
   long              ReadFDSet();
#else
   void              AddCtrlItems(THandle AEpoll);
   void              AddCtrlSocket(TSocket AHandle);
#endif
   void              WaitSocketRecv();

private:
   TKYLockRW*        FLockRW;
   TKYEvent*         FNotify;
   TKYList*          FItemsOfSocket;
   TKYList*          FItemsOfHandle;

   void*             FData;
#ifdef _WIN32
   TFDSet*           FFDSet;
   long              FFDCount;
#else
   THandle           FEpoll;
   KYString          FEvents;
   long              FMaxSize;
#endif
   Longword          FTimeout;

protected:
   // 分配和释放 TSockItem
   static TSockItem* NewItem()   { return (TSockItem*)Inner_ItemManager->New(); }
   static void       DeleteItem(TSockItem* AItem)
                     {
                        if (Inner_ItemManager != NULL)
                           Inner_ItemManager->Delete(AItem);
                     }

private:
   // Socket 项管理器, 存放项 TSockItem
   static TKYMemBlock*  Inner_ItemManager;

   // TKYSockRecvThread 的静态成员初始化类
   static class TInitialization
   {
   public:
      TInitialization();
      ~TInitialization();
   } Inner_Initialization;

   friend class TInitialization;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYSockRecvThreads - Socket 接收线程集类 */

class TKYSockRecvThreads
{
   // Socket 线程项
   typedef struct
   {
      long                 ID;
      TKYBaseSocket*       Socket;
      TKYSockRecvThread*   Thread;
   } TItem, *PItem;

public:
   TKYSockRecvThreads(long AMaxCount = 0, long ACacheSize = 10);
   virtual ~TKYSockRecvThreads();

   // 属性
   long              Count() const     { return FThreads->Count(); } // default: 0
   Longword          Timeout() const   { return FTimeout; }          // default: 5000
   long              MaxCount() const  { return FMaxCount; }         // default: AMaxCount
   long              CacheSize() const { return FCacheSize; }        // default: ACacheSize

   // 设置接收线程超时(毫秒)
   void              SetTimeout(Longword ATimeout);

   // 设置接收线程的最大个数, 0 表示无限制, 即每 Add(...) 单独分配一个线程
   void              SetMaxCount(long AMaxCount);

   // 设置接收线程缓冲池尺寸
   void              SetCacheSize(long ACacheSize);

   // 清除所有接收线程
   void              ClearThreads();

   // 判断 socket 项是否存在
   bool              IsExist(TKYBaseSocket* ASocket) const;

   // 加入 socket 项
   bool              Add(void* Sender, TKYBaseSocket* ASocket);

   // 删除 socket 项
   bool              Delete(TKYBaseSocket* ASocket);

   // 事件
   TNotifyEvent      OnThreadStart;    // 线程开始时激发的事件
   TNotifyEvent      OnThreadEnd;      // 线程结束前激发的事件
   TNotifyEvent      OnTimeout;        // 接收超时时激发的事件
   TOnSocketEvent    OnReceive;        // 接收到数据时激发的事件

protected:
   void              Lock() const      { FLock->Enter(); }
   void              Unlock() const    { FLock->Leave(); }

private:
   void              DoThreadStart(void* Sender);
   void              DoThreadEnd(void* Sender);
   void              DoTimeout(void* Sender);
   void              DoReceive(void* Sender, TKYBaseSocket* ASocket);

   void              DoCompare(const TItem* AItem1, const TItem* AItem2, int& ACompare);
   void              DoDeletion(TItem* AItem);

   long              AssignThread();
   void              DessignThread(long AID);

   void              DeleteSockets(long AID);

   void              DoAsynchFreeThread(TKYSockRecvThread* AThread);
   void              DoFreeThread(TKYSockRecvThread* AThread)
                     { FAsynchRun->AddCustom((TKYAsynchRun::TDoCustom)
                                             &TKYSockRecvThreads::DoAsynchFreeThread,
                                             this, AThread); }

private:
   TKYAsynchRun*     FAsynchRun;
   TKYCritSect*      FLock;
   TKYList*          FSockets;
   TKYHandles*       FThreads;
   TKYQueue*         FCaches;
   Longword          FTimeout;
   long              FMaxCount;
   long              FCacheSize;
   bool              FFreeing;

protected:
   // 分配和释放 TItem
   static TItem*     NewItem()   { return (TItem*)Inner_ItemManager->New(); }
   static void       DeleteItem(TItem* AItem)
                     {
                        if (Inner_ItemManager != NULL)
                           Inner_ItemManager->Delete(AItem);
                     }

private:
   // Socket 线程项管理器, 存放项 TItem
   static TKYMemBlock*  Inner_ItemManager;

   // TKYSockRecvThreads 的静态成员初始化类
   static class TInitialization
   {
   public:
      TInitialization();
      ~TInitialization();
   } Inner_Initialization;

   friend class TInitialization;
};

}

#endif
