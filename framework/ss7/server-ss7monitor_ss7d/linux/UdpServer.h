
#ifndef UDPSERVER_H
#define UDPSERVER_H

#pragma pack(1)
#define M_MSGLEN    16

typedef struct _ClientInfo_T
{

    struct in_addr IpAddr; //ss7 client ip address
    unsigned int bConnected; //1:connected ,0:disconnect
}ClientInfo_T, *pClientInfo_T;

typedef struct  _Mtp2_Status
{
    WORD  Link_Status;
    WORD  L2_Obstacle;
    WORD  Poc_Obstacle;
    WORD  LSC_Link_Error;
    WORD  CFSN;
    WORD  Error_Type;
    WORD  Change_Move_Completed;
}Mtp2_Status_T, *pMtp2_Status_T;

typedef struct _Ss7Info_T
{
    unsigned int  MaxLink;
    unsigned int  MaxClient;
    unsigned int  bMaster;
    unsigned int  bGw2Connected;
    unsigned int  GwState;
    Mtp2_Status_T LinkInfo[MAX_SS7LINK];
    ClientInfo_T ClientInfo[MAX_SS7_CLIENT];
}Ss7Info_T, *pSs7Info_T;

#pragma pack()
#endif
