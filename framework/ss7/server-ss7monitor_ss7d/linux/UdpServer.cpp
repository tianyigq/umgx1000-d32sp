//++++++++START+++++++++modified by wy , for linux transplant Wed May  5 13:50:06 CST 2004
//
#include "platform/compat.h"
#include "TcpIp.h"
#include "UdpServer.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <string.h>
#define   THREAD_TYPE(x)      LPVOID
#define   SOCKET_REUSEADDR(slisten) \
    do{\
        int  opt =1 ;\
        if(setsockopt(slisten,SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)))\
        { \
            close(slisten);\
            return FALSE; \
        }\
    }while(0)

#define SOCKET_NONBLOCK(sclient)\
    do{\
        fcntl(sclient,F_SETFL,(fcntl(sclient,F_GETFL,0)|O_NONBLOCK));\
    }while(0)

#if 0
#ifdef __cplusplus
extern "C"
{
#endif
#endif


#define _DEBUG
#ifdef _DEBUG
#define DbgString(x)\
    do{\
        fprintf(stderr,"\n%s",x);\
    }while(0)
#else
#define DbgString(x)
#endif

    Ss7Info_T  Ss7Info;
    Ss7Info_T  ClientSs7Info;

    unsigned int  UdpPort = 5150;

    int      Link_Status06;
    int bUdpClientRun;
    int bUdpServerRun;
    pthread_t thread_id;
    pthread_t thread_id_client;
    extern BOOL bRestart;
    extern BOOL m_linkerror_exit;

    void* ProcessUDP(LPVOID lpParam);
    void* ProcessClient(LPVOID lpParam);
    extern void GrabSs7Info(Ss7Info_T* pSs7Info);

    static int sListen;
    static int sClient;

    int  InitUdpServer()
    {

        struct sockaddr_in InternetAddr;
        Link_Status06 = 0;

        if ((sListen = socket(AF_INET, SOCK_DGRAM, 0)) == -1)
        {
            return FALSE;
        }

        if ((sClient = socket(AF_INET, SOCK_DGRAM, 0)) == -1)
        {

            return FALSE;
        }

        SOCKET_NONBLOCK(sClient);

        SOCKET_REUSEADDR(sListen);

        InternetAddr.sin_family = AF_INET;
        InternetAddr.sin_addr.s_addr = htonl(INADDR_ANY);
        InternetAddr.sin_port = htons(UdpPort);

        if (bind(sListen, (struct sockaddr*) &InternetAddr, sizeof(InternetAddr)) == -1)
        {
            return FALSE;
        }

        bUdpClientRun = 1;

        bUdpServerRun = 1;
        pthread_create(&thread_id, 0, ProcessUDP, &sListen);
        pthread_create(&thread_id_client, 0, ProcessClient, &sClient);
        pthread_detach(thread_id);
        pthread_detach(thread_id_client);
        return TRUE;
    }

    int CloseUdpServer()
    {
        Link_Status06 = 0;
        bUdpClientRun = 0;
        bUdpServerRun = 0;
        pthread_cancel(thread_id);
        pthread_cancel(thread_id_client);

        if (sClient > 0)
        {
            close(sClient);
            sClient = -1;
        }

        if (sListen > 0)
        {
            close(sListen);
            sListen = -1;
        }

        //fprintf(stderr,"CloseUdpServer ok");
    }

    void* ProcessClient(LPVOID lpParam)
    {

        struct sockaddr_in ServerAddr;
        char* pCmd = "GetSs7Info";
        int rcvlen;
        char buf[1024];
        int  client = *(int*)lpParam;
        Ss7Info_T*  pSs7Info = (Ss7Info_T*)buf;
        socklen_t client_len;
        //bzero(&ServerAddr,sizeof(ServerAddr));
        memset(&ServerAddr, 0, sizeof(ServerAddr));
        client_len = sizeof(ServerAddr);
        ServerAddr.sin_family = AF_INET;
        ServerAddr.sin_port = htons(UdpPort);
        ServerAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

        struct timeval timeout;

        for (;bUdpClientRun;)
        {
            timeout.tv_sec = 0;
            timeout.tv_usec = 100 * 1000;
            //usleep(1000*1000);
            select(0, NULL, NULL, NULL, &timeout);
#if 0
            GrabSs7Info(&ClientSs7Info);

            for (int Ss7LinkNo = 0;Ss7LinkNo < ClientSs7Info.Ss7LinkNo; Ss7LinkNo++)
            {
                fprintf(stderr, "\n@Ss7LinkInfo[%u]{LinkStatus:0x%04x}",
                        Ss7LinkNo,
                        ClientSs7Info.Ss7LinkInfo[Ss7LinkNo].Link_Status);

                if (ClientSs7Info.Ss7LinkInfo[Ss7LinkNo].Link_Status == 0x0006)
                {

                    if (Link_Status06++ > 5)
                    {
                        kill(getpid(), SIGUSR1);

                        if (Link_Status06 > 9)
                        {
                            kill(getpid(), SIGKILL);
                        }

                    }
                }
            }

#endif
#if 0
            if (sendto(client, pCmd, 11, 0, (struct sockaddr*)&ServerAddr, client_len) != -1)
            {
                if ((rcvlen = recvfrom(client, buf, 1024, 0, (struct sockaddr*) & ServerAddr, &client_len)) != -1)
                {



                    for (int Ss7LinkNo = 0;Ss7LinkNo < pSs7Info->MaxLink; Ss7LinkNo++)
                    {
                        fprintf(stderr, "\n@LinkInfo[%u]{LinkStatus:0x%04x}", Ss7LinkNo, pSs7Info->LinkInfo[Ss7LinkNo].Link_Status);

                        if (pSs7Info->LinkInfo[Ss7LinkNo].Link_Status == 0x0006)
                        {
#if 1

                            if (Link_Status06++ > 5)
                            {
                                //Link_Status06=0;
                                //kill(getpid(),SIGUSR1);
                                if (Link_Status06 > 10)
                                {
                                    if (m_linkerror_exit)
                                    {
                                        kill(getpid(), SIGKILL);
                                    }
                                }

                                //bRestart=1;
                            }

#endif
                        }
                        else if (pSs7Info->LinkInfo[Ss7LinkNo].Link_Status == 0x0005)
                        {
#if 1
                            Link_Status06 = 0;
#endif
                            //bRestart=1;

                        }
                    }

                    fprintf(stderr,

                            "\n{bMaster:%u,bGw2Connected=%u,GwState=%u}",
                            pSs7Info->bMaster,
                            pSs7Info->bGw2Connected,
                            pSs7Info->GwState);

                    for (int Ss7ClientNo = 0;Ss7ClientNo < pSs7Info->MaxClient ; Ss7ClientNo++)
                    {
                        fprintf(stderr, "\n@ClientInfo[%u]{Ip:%s,bConnected:%u}", Ss7ClientNo, inet_ntoa(pSs7Info->ClientInfo[Ss7ClientNo].IpAddr), pSs7Info->ClientInfo[Ss7ClientNo].bConnected);
                    }


                }

            }

#endif

        }

    }


    void* ProcessUDP(LPVOID lpParam)
    {
        int  listen = *(int*)lpParam;
        char rcvbuf[1024];
        int  rcvlen;
        socklen_t client_len;

        struct sockaddr_in  client;

        for (;bUdpServerRun;)
        {

            rcvlen = recvfrom(listen, rcvbuf, sizeof(rcvbuf), 0,
                              (struct sockaddr*) & client, &client_len);

            switch (rcvlen)
            {
            case 0:
                //fprintf(stderr,"\nPort Scan");
                usleep(100);
                break;
            case -1:
                //fprintf(stderr,"\nERR");
                break;
            default:

                if (strcmp(rcvbuf, "GetSs7Info") == 0)
                {
                    GrabSs7Info(&Ss7Info);
                    sendto(listen, &Ss7Info,
                           sizeof(Ss7Info), 0,
                           (struct sockaddr*)&client,
                           client_len);
                    break;
                }

            }

        }

        return NULL;
    }


#if 0
#ifdef __cplusplus
}

#endif
#endif
