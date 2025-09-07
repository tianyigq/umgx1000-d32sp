#include "/usr/local/include/cdk/cdk.h"
//#include "SS7Cfg.h"
#include <pthread.h>
#include <panel.h>
//public
#define PUBLIC1_YPOS 0
#define PUBLIC1_XPOS 1
#define PUBLIC2_YPOS 5
#define PUBLIC2_HEIGHT 11
#define PUBLIC3_YPOS 20
#define PUBLIC3_HEIGHT 1
#define MAINWIN_HEIGHT	42
#define MAINWIN_WIDTH	157
#define MAINWIN_XPOS 0
#define MAINWIN_YPOS 3
#define MAX_BORDER_HEIGHT 20
#define MAX_TEMP_LENGTH 50
#define MAX_POINTCODE_LEN 15
#define MAX_IP_LEN 20
#define MAX_SPCODE_LEN 3
//error message
#define SUBWIN_EORMESG_HEIGHT 9
#define SUBWIN_EORMESG_WIDTH 40
#define LBL_EORMESG_XPOS 1
#define LBL_EORMESG_YPOS 1
#define LBL_EORMESG_HEIGHT 7
#define LBL_EORMESGCON_XPOS 3
#define LBL_EORMESGCON_YPOS 2
#define BTN_EORMESG_XPOS 15
#define BTN_EORMESG_YPOS 4
#define BTN_EORMESG_HEIGHT 1
#define BTN_EORMESG_WIDTH 10
#define BTN_EORMESG_TTL_INFO ""
//success message
#define SUBWIN_SUCCMESG_HEIGHT 10
#define SUBWIN_SUCCMESG_WIDTH 40
#define LBL_SUCCMESG_BORDER_XPOS 1
#define LBL_SUCCMESG_BORDER_YPOS 1
#define MAX_SUCCMESG_BORDER_WIDTH 35
#define MAX_SUCCMESG_BORDER_HEIGHT 8
#define BTN_SUCCMESG_XPOS 5
#define BTN_SUCCMESG_YPOS 5
#define BTN_SUCCMESG_HEIGHT 1
#define BTN_SUCCMESG_WIDTH 30
#define BTN_SUCCMESG_TTL_INFO ""
#define LBL_SUCCMESGCON_XPOS 2
#define LBL_SUCCMESGCON_YPOS 3
//file selection
#define SUBWIN_FILE_HEIGHT 22
#define SUBWIN_FILE_WIDTH 50
#define MAX_FILE_BORDER_WIDTH 45
#define MAX_FILE_BORDER_HEIGHT 20
#define LBL_FILE_BORDER_XPOS 1
#define LBL_FILE_BORDER_YPOS 1
#define BTN_FILE_XPOS 10
#define BTN_FILE_YPOS 17
#define BTN_FILE_HEIGHT 1
#define BTN_FILE_WIDTH 30
#define BTN_FILE_TTL_INFO ""
#define ENT_FILE_XPOS 3
#define ENT_FILE_YPOS 16
#define ENT_FILE_TTL_INFO ""
#define ENT_FILE_LBL_INFO "File Name :"
#define ENT_FILE_FLD_WIDTH 30
#define SEl_FILE_XPOS 2
#define SEL_FILE_YPOS 2
#define SEL_FILE_HEIGHT 14
#define SEL_FILE_WIDTH 45
#define SEL_FILE_TTL_INFO ""
//basic
#define LBL_BASIC_BORDER_XPOS 1
#define LBL_BASIC_BORDER_YPOS 0
#define MAX_BASIC_BORDER_WIDTH 152
#define MAX_BASIC_BORDER_HEIGHT 5
#define LBL_BASICCONFIG_XPOS 1
#define LBL_CLIENTCONFIG_XPOS 1
#define LBL_LINKCONFIG_XPOS 30
#define LBL_LINKGRPCONFIG_XPOS 59
#define LBL_DPCCONFIG_XPOS 91
#define LBL_TUPCIC_XPOS 1
#define MENU_CICCONFIG_YPOS 10
#define TMP_OPC_XPOS 2
#define TMP_OPC_YPOS 1
#define TMP_OPC_LBL_INFO "OPC :"
#define TMP_OPC_TTL_INFO ""
#define TMP_SERVER1IP_XPOS 25
#define TMP_SERVER1IP_YPOS 1
#define TMP_SERVER1IP_LBL_INFO "Server1 IP :"
#define TMP_SERVER1IP_TTL_INFO ""
#define TMP_SERVER2IP_XPOS 60
#define TMP_SERVER2IP_YPOS 1
#define TMP_SERVER2IP_LBL_INFO "Server2 IP :"
#define TMP_SERVER2IP_TTL_INFO ""
#define ITEM_CODINGSTD_XPOS 95
#define ITEM_CODINGSTD_YPOS 1
#define ITEM_CODINGSTD_LBL_INFO "Coding Standard :"
#define ITEM_CODINGSTD_TTL_INFO ""
//client
#define LBL_CLIENT_BORDER_XPOS 1
#define LBL_CLIENT_BORDER_YPOS 5
#define MAX_CLIENT_BORDER_WIDTH 30
#define MAX_CLIENT_BORDER_HEIGHT 11
#define MAX_CLIENTITEMS 10
#define SUBWIN_CLIENT_HEIGHT 9 
#define SUBWIN_CLIENT_WIDTH 40
#define SEl_CLIENT_XPOS 2
#define SEL_CLIENT_YPOS 6
#define SEL_CLIENT_TTL_INFO "  Index   ip address   "
#define SEL_CLIENT_HEIGHT 6
#define SEL_CLIENT_WIDTH 30
#define BTN_CLIENT_XPOS 2
#define BTN_CLIENT_YPOS 12
#define BTN_CLIENT_TTL_INFO ""
#define BTN_CLIENT_HEIGHT 1
#define BTN_CLIENT_WIDTH 30
#define LBL_CLIENTSUB_XPOS 1
#define LBL_CLIENTSUB_YPOS 1
#define LBL_CLIENTSUB_HEIGHT 7
#define CLIENTSUB_TMP_CLIENTIP
#define CLIENTIPSUB_TMP_XPOS 10
#define CLIENTIPSUB_TMP_YPOS 2
#define CLIENTIPSUB_TMP_TTL_INFO ""
#define CLIENTIPSUB_TMP_LBL_INFO ""
#define BTN_CLIENTSUB_XPOS 10
#define BTN_CLIENTSUB_YPOS 4
#define BTN_CLIENTSUB_HEIGHT 1
#define BTN_CLIENTSUB_WIDTH 20
#define BTN_CLIENTSUB_TTL_INFO ""
//link
#define LBL_LINK_BORDER_XPOS 35
#define LBL_LINK_BORDER_YPOS 5
#define MAX_LINK_BORDER_WIDTH 30
#define MAX_LINK_BORDER_HEIGHT 11
#define MAX_LINKITEMS 10
#define MAX_LINKSUB_BORDER_HEIGHT 9
#define MAX_LINKSUB_BORDER_WIDTH 35
#define SEl_LINK_XPOS 36
#define SEL_LINK_YPOS 6 
#define SEL_LINK_HEIGHT 6
#define SEL_LINK_WIDTH 30
#define SEL_LINK_TTL_INFO "  Index    MAC"
#define BTN_LINK_XPOS 36
#define BTN_LINK_YPOS 12
#define BTN_LINK_HEIGHT 1
#define BTN_LINK_WIDTH 30
#define BTN_LINK_TTL_INFO ""
#define SUBWIN_LINK_HEIGHT 11
#define SUBWIN_LINK_WIDTH 40
#define LBL_LINKSUB_XPOS 1
#define LBL_LINKSUB_YPOS 1
#define TMP_LINKSUBCLT_XPOS 5
#define TMP_LINKSUBCLT_YPOS 2
#define TMP_LINKSUBCLT_TTL_INFO ""
#define TMP_LINKSUBCLT_LBL_INFO "The index of client  "
#define TMP_LINKSUBPCM_XPOS 5
#define TMP_LINKSUBPCM_YPOS 4
#define TMP_LINKSUBPCM_TTL_INFO ""
#define TMP_LINKSUBPCM_LBL_INFO "The index of PCM     "
#define BTN_LINKSUB_XPOS 10
#define BTN_LINKSUB_YPOS 6
#define BTN_LINKSUB_HEIGHT 1
#define BTN_LINKSUB_WIDTH 20
#define BTN_LINKSUB_TTL_INFO ""
//link group
#define LBL_LINKGRP_BORDER_XPOS 69
#define LBL_LINKGRP_BORDER_YPOS 5
#define MAX_LINKGRP_BORDER_WIDTH 35
#define MAX_LINKGRP_BORDER_HEIGHT 11
#define MAX_LINKGRPITEMS 10
#define MAX_LINKGRPSUB_BORDER_HEIGHT 13
#define MAX_LINKGRPSUB_BORDER_WIDTH 46
#define LBL_LINKGRPSUB_BORDER_XPOS 1
#define LBL_LINKGRPSUB_BORDER_YPOS 1
#define SEl_LINKGRP_XPOS 70
#define SEL_LINKGRP_YPOS 6
#define SEL_LINKGRP_HEIGHT 6
#define SEL_LINKGRP_WIDTH 35
#define SEL_LINKGRP_TTL_INFO "  Index   LinkIndex   OPC"
#define SEL_LINKGRP_LISTFORMAT1 "%d      %d         default"
#define SEL_LINKGRP_LISTFORMAT2 "%d      %d         %s"
#define SEL_LINKGRP_LISTFORMAT3 "%d      %d,%d       default"
#define SEL_LINKGRP_LISTFORMAT4 "%d      %d,%d       %s"
#define BTN_LINKGRP_XPOS 74
#define BTN_LINKGRP_YPOS 12
#define BTN_LINKGRP_HEIGHT 1
#define BTN_LINKGRP_WIDTH 31
#define BTN_LINKGRP_TTL_INFO ""
#define SUBWIN_LINKGRP_HEIGHT 15
#define SUBWIN_LINKGRP_WIDTH 51
#define TMP_LINKGRPSUBLINK1_XPOS 3
#define TMP_LINKGRPSUBLINK1_YPOS 2
#define TMP_LINKGRPSUBLINK1_TTL_INFO ""
#define TMP_LINKGRPSUBLINK1_LBL_INFO "The index of signaling "
#define TMP_LINKGRPSUBLINK2_XPOS 3
#define TMP_LINKGRPSUBLINK2_YPOS 4
#define TMP_LINKGRPSUBLINK2_TTL_INFO ""
#define TMP_LINKGRPSUBLINK2_LBL_INFO "The index of signaling "
#define TMP_LINKGRPSUBOPC_XPOS 3
#define TMP_LINKGRPSUBOPC_YPOS 6
#define TMP_LINKGRPSUBOPC_TTL_INFO ""
#define TMP_LINKGRPSUBOPC_LBL_INFO "Corresponding OPC          "
#define LBL_LINKGRPSUBDBL_XPOS 35
#define LBL_LINKGRPSUBDBL_YPOS 5
#define BTN_LINKGRPSUBDBL_XPOS 37
#define BTN_LINKGRPSUBDBL_YPOS 4
#define BTN_LINKGRPSUBDBL_HEIGHT 1
#define BTN_LINKGRPSUBDBL_WIDTH 11
#define BTN_LINKGRPSUBDBL_TTL_INFO ""
#define LBL_LINKGRPSUBDEF_XPOS 4
#define LBL_LINKGRPSUBDEF_YPOS 9
#define BTN_LINKGRPSUBDEF_XPOS 6
#define BTN_LINKGRPSUBDEF_YPOS 8
#define BTN_LINKGRPSUBDEF_HEIGHT 1
#define BTN_LINKGRPSUBDEF_WIDTH 12
#define BTN_LINKGRPSUBDEF_TTL_INFO ""
#define BTN_LINKGRPSUB_XPOS 10
#define BTN_LINKGRPSUB_YPOS 10
#define BTN_LINKGRPSUB_HEIGHT 1
#define BTN_LINKGRPSUB_WIDTH 30
#define BTN_LINKGRPSUB_TTL_INFO ""

//DPC
#define LBL_DPC_BORDER_XPOS 108
#define LBL_DPC_BORDER_YPOS 5
#define MAX_DPC_BORDER_WIDTH 45
#define MAX_DPC_BORDER_HEIGHT 11
#define MAX_DPCITEMS 10
#define SEL_DPC_LISTFORMAT1 "%d     direct link    %s       %d"
#define SEL_DPC_LISTFORMAT2 "%d       %s        %s       %d"
#define SUBWIN_DPC_HEIGHT 16
#define SUBWIN_DPC_WIDTH 50
#define LBL_DPCSUB_BORDER_XPOS 1
#define LBL_DPCSUB_BORDER_YPOS 1
#define MAX_DPCSUB_BORDER_WIDTH 45
#define MAX_DPCSUB_BORDER_HEIGHT 14
#define SEl_DPC_XPOS 109
#define SEL_DPC_YPOS 6
#define SEL_DPC_HEIGHT 6
#define SEL_DPC_WIDTH 45
#define SEL_DPC_TTL_INFO "  Index STP            SP         LinkGroup"
#define BTN_DPC_XPOS 109
#define BTN_DPC_YPOS 12 
#define BTN_DPC_HEIGHT 1
#define BTN_DPC_WIDTH 45
#define BTN_DPC_TTL_INFO ""
#define LBL_DPCSUBDIR_XPOS 5 
#define LBL_DPCSUBDIR_YPOS 3
#define BTN_DPCSUBDIR_XPOS 6
#define BTN_DPCSUBDIR_YPOS 2
#define BTN_DPCSUBDIR_HEIGHT 1
#define BTN_DPCSUBDIR_WIDTH 15
#define BTN_DPCSUBDIR_TTL_INFO ""
#define LBL_DPCSUBPRE_XPOS 30
#define LBL_DPCSUBPRE_YPOS 3
#define BTN_DPCSUBPRE_XPOS 31
#define BTN_DPCSUBPRE_YPOS 2
#define BTN_DPCSUBPRE_HEIGHT 1
#define BTN_DPCSUBPRE_WIDTH 15
#define BTN_DPCSUBPRE_TTL_INFO ""
#define TMP_DPCSUBSTP_XPOS 13
#define TMP_DPCSUBSTP_YPOS 5
#define TMP_DPCSUBSTP_TTL_INFO ""
#define TMP_DPCSUBSTP_LBL_INFO "STP Coding "
#define TMP_DPCSUBSP_XPOS 11
#define TMP_DPCSUBSP_YPOS 7
#define TMP_DPCSUBSP_TTL_INFO ""
#define TMP_DPCSUBSP_LBL_INFO "CO-SP Coding "
#define TMP_DPCSUBLINKGRP_XPOS 4
#define TMP_DPCSUBLINKGRP_YPOS 9
#define TMP_DPCSUBLINKGRP_TTL_INFO ""
#define TMP_DPCSUBLINKGRP_LBL_INFO "Index of link group "
#define BTN_DPCSUB_XPOS 15
#define BTN_DPCSUB_YPOS 11
#define BTN_DPCSUB_HEIGHT 1
#define BTN_DPCSUB_WIDTH 20
#define BTN_DPCSUB_TTL_INFO ""
//CIC
#define LBL_CIC_BORDER_XPOS 1
#define LBL_CIC_BORDER_YPOS 16
#define MAX_CIC_BORDER_WIDTH 152
#define MAX_CIC_BORDER_HEIGHT 20
#define FORMAT_CIC_RANGE "(CIC Range </B>%d<!B> - </B>%d<!B>)"
#define FORMAT_CIC_LIST "%d     %d     %d     %d-%d     IP[%d]:PCM[%d]     %s     %s"
#define SUBWIN_CIC_HEIGHT 15
#define SUBWIN_CIC_WIDTH 65
#define LBL_CICSUB_BORDER_XPOS 1
#define LBL_CICSUB_BORDER_YPOS 1
#define MAX_CICSUB_BORDER_WIDTH 60
#define MAX_CICSUB_BORDER_HEIGHT 13
#define MAX_CICITEMS 4096
#define LBL_CIC_XPOS 65
#define LBL_CIC_YPOS 33
#define LBL_CIC_HEIGHT 16
#define BTN_CICTAB_XPOS 2
#define BTN_CICTAB_YPOS 17
#define BTN_CICTAB_HEIGHT 1
#define BTN_CICTAB_WIDTH 35
#define BTN_CICTAB_TTL_INFO ""
#define SEl_CIC_XPOS 2
#define SEL_CIC_YPOS 20
#define SEL_CIC_HEIGHT 12
#define SEL_TUPCIC_WIDTH 152
#define SEL_CIC_TTL_INFO " Index      DPC      CIC_PCM        CIC           local PCM                 SP             STP"
#define BTN_CIC_XPOS 2
#define BTN_CIC_YPOS 32
#define BTN_CIC_HEIGHT 1
#define BTN_CIC_WIDTH 25
#define BTN_CIC_TTL_INFO ""
#define ENT_CIC_XPOS 32
#define ENT_CIC_YPOS 33
#define ENT_CIC_TTL_INFO ""
#define ENT_CIC_LBL_INFO "TUP message default send to "
#define ENT_CIC_FLD_WIDTH 5
#define TMP_CICSUBDPC_XPOS 3
#define TMP_CICSUBDPC_YPOS 2
#define TMP_CICSUBDPC_TTL_INFO ""
#define TMP_CICSUBDPC_LBL_INFO "#DPC :"
#define TMP_CICSUBCICPCM_XPOS 18
#define TMP_CICSUBCICPCM_YPOS 2
#define TMP_CICSUBCICPCM_TTL_INFO ""
#define TMP_CICSUBCICPCM_LBL_INFO "#CIC_PCM :"
#define LBL_CICSUBCIC_XPOS 38
#define LBL_CICSUBCIC_YPOS 3
#define LBL_CICSUBCOR_XPOS 4
#define LBL_CICSUBCOR_YPOS 5
#define TMP_CICSUBCLIENTIP_XPOS 3
#define TMP_CICSUBCLIENTIP_YPOS 6
#define TMP_CICSUBCLIENTIP_TTL_INFO ""
#define TMP_CICSUBCLIENTIP_LBL_INFO "Local #Client IP :"
#define TMP_CICSUBPCM_XPOS 30
#define TMP_CICSUBPCM_YPOS 6
#define TMP_CICSUBPCM_TTL_INFO ""
#define TMP_CICSUBPCM_LBL_INFO "#PCM :"
#define TMP_CICSUBCICPCMNUM_XPOS 3
#define TMP_CICSUBCICPCMNUM_YPOS 8
#define TMP_CICSUBCICPCMNUM_TTL_INFO ""
#define TMP_CICSUBCICPCMNUM_LBL_INFO "Add consective CIC_PCM with the number of :"
#define BTN_CICSUB_XPOS 20
#define BTN_CICSUB_YPOS 10
#define BTN_CICSUB_HEIGHT 1
#define BTN_CICSUB_WIDTH 20
#define BTN_CICSUB_TTL_INFO ""
//advanced config
#define LBL_ADV_XPOS 1
#define LBL_ADV_YPOS 36
#define LBL_NETSTART_XPOS 5
#define LBL_NETSTART_YPOS 38
#define BTN_NETSTART_XPOS 6
#define BTN_NETSTART_YPOS 37
#define BTN_NETSTART_HEIGHT 1
#define BTN_NETSTART_WIDTH 12
#define BTN_NETSTART_TTL_INFO ""
#define LBL_SENDTEST_XPOS 35
#define LBL_SENDTEST_YPOS 38
#define BTN_SENDTEST_XPOS 36
#define BTN_SENDTEST_YPOS 37
#define BTN_SENDTEST_HEIGHT 1
#define BTN_SENDTEST_WIDTH 20
#define BTN_SENDTEST_TTL_INFO ""
/**start*added by tlg for Q5313-40**2012.2.14*/ 	

#define LBL_MSU_XPOS 49
#define LBL_MSU_YPOS 18
#define BTN_MSU_XPOS 50
#define BTN_MSU_YPOS 17
#define BTN_MSU_HEIGHT 1
#define BTN_MSU_WIDTH 30
#define BTN_MSU_TTL_INFO ""

#define LBL_SNT_XPOS 84
#define LBL_SNT_YPOS 18
#define BTN_SNT_XPOS 85
#define BTN_SNT_YPOS 17
#define BTN_SNT_HEIGHT 1
#define BTN_SNT_WIDTH 30
#define BTN_SNT_TTL_INFO ""

#define LBL_SNM_XPOS 119
#define LBL_SNM_YPOS 18
#define BTN_SNM_XPOS 120
#define BTN_SNM_YPOS 17
#define BTN_SNM_HEIGHT 1
#define BTN_SNM_WIDTH 30
#define BTN_SNM_TTL_INFO ""

#define LBL_LinkStatus_XPOS 115
#define LBL_LinkStatus_YPOS 39
#define BTN_LinkStatus_XPOS 116
#define BTN_LinkStatus_YPOS 38
#define BTN_LinkStatus_HEIGHT 1
#define BTN_LinkStatus_WIDTH 35
#define BTN_LinkStatus_TTL_INFO ""


#define LBL_Translate_XPOS 115
#define LBL_Translate_YPOS 37
#define BTN_Translate_XPOS 116
#define BTN_Translate_YPOS 36
#define BTN_Translate_HEIGHT 1
#define BTN_Translate_WIDTH 30
#define BTN_Translate_TTL_INFO ""
/**end*added by tlg for Q5313-40**2012.2.14*/ 	
//
#define BTN_MAIN_XPOS 70
#define BTN_MAIN_YPOS 37
#define BTN_MAIN_HEIGHT 1
#define BTN_MAIN_WIDTH 40
#define BTN_MAIN_TTL_INFO ""

//config ini file
//Ss7SystemConfig
#define CONFIG_FILENAMEDEF "Ss7Server.ini"
#define CONFIG_SECNAME_SS7SYSTEMCONFIG "Ss7SystemConfig"
#define CONFIG_KEYNAME_OPC "OPC"
#define CONFIG_KEYVALUE_OPCDEF "1.2.3"
#define CONFIG_KEYNAME_SERVERIP "ServerIP"
#define CONFIG_KEYVALUE_SERVER1IPDEF "127.0.0.1"
#define CONFIG_KEYNAME_SECONDSERVERIP "SecondServerIP"
#define CONFIG_KEYVALUE_SECONDSERVERIPDEF "\0"
#define CONFIG_KEYNAME_PORT "Port"
#define CONFIG_KEYVALUE_PORTDEF 5150
#define CONFIG_KEYNAME_SPCODELEN "SpCodeLen"
#define CONFIG_KEYVALUE_SPCODELENDEF "24"
#define CONFIG_KEYNAME_CONFIGMTP3ASSTP "ConfigMtp3AsSTP"
#define CONFIG_KEYVALUE_CONFIGMTP3ASSTPDEF -1

#define CONFIG_KEYNAME_CONFIGMSU "ShowMSU"
#define CONFIG_KEYNAME_CONFIGSNT "ShowSNT"
#define CONFIG_KEYNAME_CONFIGSNM "ShowSNM"
#define CONFIG_KEYNAME_CONFIGLINKSTATUS  "ShowStatus"
#define CONFIG_KEYNAME_CONFIGAUTOTRANSLATE "AutoTranslate"

#define CONFIG_KEYVALUE_CONFIGMSUDEF 0
#define CONFIG_KEYVALUE_CONFIGSNTDEF 0
#define CONFIG_KEYVALUE_CONFIGSNMDEF 0
#define CONFIG_KEYVALUE_CONFIGLINKSTATUSDEF  0
#define CONFIG_KEYVALUE_CONFIGAUTOTRANSLATEDEF 1

//Ss7ClientInfo
#define CONFIG_SECNAME_SS7CLIENTINFO "Ss7ClientInfo"
#define CONFIG_KEYNAME_MAXSS7CLIENT "MaxSs7Client"
#define CONFIG_KEYVALUE_MAXCLIENTDEF 0
#define CONFIG_KEYNAME_IP "IP[%d]"
#define CONFIG_KEYVALUE_IPDEF "127.0.0.1"
//Ss7PcmLinkInfo
#define CONFIG_SECNAME_SS7PCMLINKINFO "Ss7PcmLinkInfo"
#define CONFIG_KEYNAME_MAXSS7PCM "MaxSs7Pcm" 
#define CONFIG_KEYVALUE_MAXLINKDEF 0
#define CONFIG_KEYNAME_SS7PCMLINK "Ss7PcmLink[%d]"
#define CONFIG_KEYVALUE_SS7PCMLINK "IP[%d],LocalPCM[%d]"
//LinkSetInfo
#define CONFIG_SECNAME_LINKSETINFO "LinkSetInfo"
#define CONFIG_KEYNAME_MAXLINKSET "MaxLinkSet"
#define CONFIG_KEYVALUE_MAXLINKSETDEF 0
#define CONFIG_KEYNAME_LINKSET "LinkSet[%d]"
#define CONFIG_KEYVALUE_LINKSET1 "Ss7PcmLink[%d]"
#define CONFIG_KEYVALUE_LINKSET2 "Ss7PcmLink[%d],%s"
#define CONFIG_KEYVALUE_LINKSET3 "Ss7PcmLink[%d]+Ss7PcmLink[%d]"
#define CONFIG_KEYVALUE_LINKSET4 "Ss7PcmLink[%d]+Ss7PcmLink[%d],%s"
//DPCInfo
#define CONFIG_SECNAME_DPCINFO "DPCInfo"
#define CONFIG_KEYNAME_MAXDPC "MaxDPC"
#define CONFIG_KEYVALUE_MAXDPCDEF 0
#define CONFIG_KEYNAME_DPC "DPC[%d]"
#define CONFIG_KEYVALUE_DPC "%s,LinkSet[%d]"
//UP_DPCInfo
#define CONFIG_SECNAME_UP_DPCINFO "UP_DPCInfo"
#define CONFIG_KEYNAME_MAXUP_DPC "MaxUP_DPC"
#define CONFIG_KEYVALUE_MAXUP_DPCDEF 0
#define CONFIG_KEYNAME_UP_DPC "UP_DPC[%d]"
#define CONFIG_KEYVALUE_UP_DPC "%s,LinkSet[%d]"
//TUPRouter
#define CONFIG_SECNAME_TUPROUTER "TUPRouter"
#define CONFIG_KEYNAME_DEFAULTTUPROUTERCLIENTIPID "DefaultTupRouterClientIpId"
#define CONFIG_KEYVALUE_DEFAULTTUPROUTERCLIENTIPIDDEF -1
#define CONFIG_KEYNAME_UPDPC_CICPCM "DPC[%d]:CIC_PCM[%d]"
#define CONFIG_KEYVALUE_UPDPC_CICPCM "IP[%d],LocalPCM[%d]"

#define CONFIG_KEYNAME_SENDSNT "SendSNT"
#define CONFIG_KEYVALUE_SENDSNTDEF 0

//ISUPRouter
#define CONFIG_SECNAME_ISUPROUTER "ISUPRouter"
#define CONFIG_KEYNAME_DEFAULTISUPROUTERCLIENTIPID "DefaultIsupRouterClientIpId"
#define CONFIG_KEYVALUE_DEFAULTISUPROUTERCLIENTIPIDDEF -1
//Monitor
#define CONFIG_SECNAME_MONITOR "Monitor"
#define CONFIG_KEYNAME_CONFIGASGATEWAY "ConfigAsGateway"
#define CONFIG_KEYVALUE_CONFIGASGATEWAYDEF 0
#define CONFIG_KEYNAME_RCVMSULISTMAXITEM "RcvMsuListMaxItem"
#define CONFIG_KEYNAME_TXMSULISTMAXITEM "TxMsuListMaxItem"
#define CONFIG_KEYVALUE_TXMSULISTMAXITEMDEF 50
#define CONFIG_KEYVALUE_RCVMSULISTMAXITEMDEF 50
enum {
BUTTON_ADD = 0,
BUTTON_MODIFY = 1,
BUTTON_DELETE = 2,
BUTTON_DEFAULT = 0,
BUTTON_OPEN = 1,
BUTTON_SAVE = 2,
BUTTON_SAVEAS = 3,
BUTTON_EXIT = 4,
BUTTON_OK = 0,
BUTTON_CANCEL = 1
};

enum {
	POINT_TWO = 2,
	POINT_THREE = 3
};

enum {
WIN_MAIN = 0,
WIN_CLIENT = 1,
WIN_LINK = 2,
WIN_LINKGRP = 3,
WIN_DPC = 4,
WIN_CIC = 5,
WIN_OPEN = 6,
WIN_SAVE = 7,
WIN_SAVEAS = 8,
WIN_EORMESG = 9,
WIN_SUCCMESG = 10,
WIN_MAX = 11
};

enum {
	TICK_UNSELECTED = 0,
	TICK_SELECTED = 1
};

enum {
	TAB_TUPCIC = 0,
	TAB_ISUPCIC = 1	
};

typedef struct Ss7SystemConfigtag
{
	char cArrOpc[MAX_POINTCODE_LEN];
	char cArrServerIp[MAX_IP_LEN];
	char cArrSecondServerIp[MAX_IP_LEN];
	int nPort;
	char cArrSpCodeLen[MAX_SPCODE_LEN];
	int nSendSnt;
	int nConfigAsGateway;
	int nConfigMtp3AsStp;
	int MSU;
	int SNT;
    int SNM;
    int LinkStatus;
	int AutoTranslate;
	int nMaxSs7Client;
	int nMaxSs7Pcm;
	int nMaxLinkSet;
	int nMaxDpc;
	int nMaxUpDpc;
	int nMaxTupRouter;//
	int nMaxIsupRouter;//
	int nDefaultTupRouterClientIpId;
	int nDefaultIsupRouterClientIpId;
	int nRcvMsuListMaxItem;
	int nTxMsuListMaxItem;
}SS7SYSTEMCONFIG;

typedef struct Ss7ClientInfotag
{
	char cArrIp[MAX_IP_LEN];
}SS7CLIENTINFO;

typedef struct Ss7PcmLinkInfotag
{
	int nIp;
	int nPcm;
}SS7PCMLINKINFO;

typedef struct LinkSetInfotag
{
	int nArrPcmLink[2];
	int nPcmLinkCount;
	bool bDefaultOpc;
	char cArrOpc[MAX_POINTCODE_LEN];
}LINKSETINFO;

typedef struct DPCInfotag
{
	char cArrStp[MAX_POINTCODE_LEN];
	char cArrSp[MAX_POINTCODE_LEN];
	int nLinkGrp;
}DPCINFO;

typedef struct TUPRoutertag
{
	int nDpc;
	int nCicPcm;
	int nIp;
	int nPcm;
}TUPROUTER;

typedef struct ISUPRoutertag
{
	int nDpc;
	int nCicPcm;
	int nIp;
	int nPcm;
}ISUPROUTER;

//public
PANEL *arrPan[WIN_MAX];
int nCurBtnEvent;
char g_cArrFName[256];//选中的文件目录路经
char g_cArrFNameTemp[256];//文件选择对话框中目录切换时保存的临时路经
char g_cArrFNameDef[256];//初始化时的当前目录路经
char **g_ppcDirList;//当前目录下的目录列表信息

//main
WINDOW *pwinMain = (WINDOW *)NULL;
CDKSCREEN *pscrMain	= (CDKSCREEN *)NULL;
CDKBUTTONBOX *pbtnMain = (CDKBUTTONBOX *)NULL;
//file select
int g_nWinState;//保存文件窗口的状态，有打开窗口、保存窗口、另存为窗口
WINDOW *pswinFile = (WINDOW *)NULL;
CDKSCREEN *pscrFile = (CDKSCREEN *)NULL;
CDKLABEL *plblFileOpen = (CDKLABEL *)NULL;
CDKLABEL *plblFileSave = (CDKLABEL *)NULL;
CDKLABEL *plblFileSaveAs = (CDKLABEL *)NULL;
CDKSELECTION *pselFile = (CDKSELECTION *)NULL;
CDKENTRY *pentFile = (CDKENTRY *)NULL;
CDKBUTTONBOX *pbtnFile = (CDKBUTTONBOX *)NULL;
//error message
char *g_pcArrEorMesg[2];
WINDOW *pswinEorMesg = (WINDOW *)NULL;
CDKSCREEN *pscrEorMesg = (CDKSCREEN *)NULL;
CDKLABEL *plblEorMesgCon = (CDKLABEL *)NULL;
CDKLABEL *plblEorMesg = (CDKLABEL *)NULL;
CDKBUTTONBOX *pbtnEorMesg = (CDKBUTTONBOX *)NULL;
//success message
char *g_pcArrSuccMesg[2];
WINDOW *pswinSuccMesg = (WINDOW *)NULL;
CDKSCREEN *pscrSuccMesg = (CDKSCREEN *)NULL;
CDKLABEL *plblSuccMesg = (CDKLABEL *)NULL;
CDKLABEL *plblSuccMesgCon = (CDKLABEL *)NULL;
CDKBUTTONBOX *pbtnSuccMesg = (CDKBUTTONBOX *)NULL;
//basic
char *arrCodingStd[2];
SS7SYSTEMCONFIG stSs7SystemConfig;
CDKLABEL *plblBasic = (CDKLABEL *)NULL;
CDKTEMPLATE *ptmpOpc = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpServer1Ip = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpServer2Ip = (CDKTEMPLATE *)NULL;
CDKITEMLIST *pitemCodingStd = (CDKITEMLIST *)NULL;
//client
char *arrClientList[MAX_CLIENTITEMS];
SS7CLIENTINFO stSs7ClientInfo[MAX_CLIENTITEMS];
WINDOW *pswinClient = (WINDOW *)NULL;
CDKSCREEN *pscrClientSub = (CDKSCREEN *)NULL;
CDKLABEL *plblClient = (CDKLABEL *)NULL;
CDKLABEL *plblClientSub = (CDKLABEL *)NULL;
CDKTEMPLATE *ptmpClientIPSub = (CDKTEMPLATE *)NULL;
CDKSELECTION *pselClient = (CDKSELECTION *)NULL;
CDKBUTTONBOX *pbtnClient = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnClientSub = (CDKBUTTONBOX *)NULL;
//link
char *arrLinkList[MAX_LINKITEMS];
SS7PCMLINKINFO stSs7PcmLinkInfo[MAX_LINKITEMS];
CDKSCREEN *pscrLinkSub = (CDKSCREEN *)NULL;
WINDOW *pswinLink = (WINDOW *)NULL;
CDKSELECTION *pselLink = (CDKSELECTION *)NULL;
CDKBUTTONBOX *pbtnLink = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnLinkSub = (CDKBUTTONBOX *)NULL;
CDKLABEL *plblLinkSub = (CDKLABEL *)NULL;
CDKLABEL *plblLink = (CDKLABEL *)NULL;
CDKTEMPLATE *ptmpLinkSubClt = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpLinkSubPcm = (CDKTEMPLATE *)NULL;
//link group
int nLinkGrpSubDbl, nLinkGrpSubDef;
char *arrLinkGrpList[MAX_LINKGRPITEMS];
LINKSETINFO stLinkSetInfo[MAX_LINKGRPITEMS];
CDKSCREEN *pscrLinkGrpSub = (CDKSCREEN *)NULL;
WINDOW *pswinLinkGrp = (WINDOW *)NULL;
CDKLABEL *plblLinkGrp = (CDKLABEL *)NULL;
CDKLABEL *plblLinkGrpSub = (CDKLABEL *)NULL;
CDKLABEL *plblLinkGrpSubDbl = (CDKLABEL *)NULL;
CDKLABEL *plblLinkGrpSubDef = (CDKLABEL *)NULL;
CDKSELECTION *pselLinkGrp = (CDKSELECTION *)NULL;
CDKBUTTONBOX *pbtnLinkGrp = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnLinkGrpSub = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnLinkGrpSubDbl = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnLinkGrpSubDef = (CDKBUTTONBOX *)NULL;
CDKTEMPLATE *ptmpLinkGrpSubLink1 = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpLinkGrpSubLink2 = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpLinkGrpSubOpc = (CDKTEMPLATE *)NULL;
//DPC
int nDpcSubDir, nDpcSubPre;
char *arrDpcList[MAX_DPCITEMS];
DPCINFO stDpcInfo[MAX_DPCITEMS];
WINDOW *pswinDpc = (WINDOW *)NULL;
CDKSCREEN *pscrDpcSub = (CDKSCREEN *)NULL;
CDKLABEL *plblDPC = (CDKLABEL *)NULL;
CDKLABEL *plblDpcSub = (CDKLABEL *)NULL;
CDKLABEL *plblDpcSubDir = (CDKLABEL *)NULL;
CDKLABEL *plblDpcSubPre = (CDKLABEL *)NULL;
CDKTEMPLATE *ptmpDpcSubStp = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpDpcSubSp = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpDpcSubLinkGrp = (CDKTEMPLATE *)NULL;
CDKSELECTION *pselDpc = (CDKSELECTION *)NULL;
CDKBUTTONBOX *pbtnDpc = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnDpcSubDir = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnDpcSubPre = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnDpcSub = (CDKBUTTONBOX *)NULL;
//CIC
boolean bAcitveCicSubCicPcm;//控制子窗口CIC_PCM组件与CIC_Range的同步，解决窗口刷新问题
int g_nCurrentTab;
char *arrTupCicList[MAX_CICITEMS];
char *arrIsupCicList[MAX_CICITEMS];
TUPROUTER stTupRouter[MAX_CICITEMS];
ISUPROUTER stIsupRouter[MAX_CICITEMS];
WINDOW *pswinCic = (WINDOW *)NULL;
CDKSCREEN *pscrCicSub = (CDKSCREEN *)NULL;
CDKENTRY *pentCic = (CDKENTRY *)NULL;
CDKLABEL *plblCIC = (CDKLABEL *)NULL;
CDKLABEL *plblCicSub = (CDKLABEL *)NULL;
CDKLABEL *plblCicSubCic = (CDKLABEL *)NULL;
CDKLABEL *plblCicSubCor = (CDKLABEL *)NULL;
CDKSELECTION *pselCic = (CDKSELECTION *)NULL;
CDKBUTTONBOX *pbtnCic = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnCicTab = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnCicSub = (CDKBUTTONBOX *)NULL;
CDKTEMPLATE *ptmpCicSubDpc = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpCicSubCicPcm = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpCicSubIp = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpCicSubPcm = (CDKTEMPLATE *)NULL;
CDKTEMPLATE *ptmpCicSubCicPcmNum = (CDKTEMPLATE *)NULL;
//advanced
CDKLABEL *plblAdv = (CDKLABEL *)NULL;
CDKLABEL *plblGateWay = (CDKLABEL *)NULL;
CDKLABEL *plblSendSnt = (CDKLABEL *)NULL;

/**start***added by tlg for Q5313-40**2012.2.14****/ 	
CDKLABEL *plblMSU = (CDKLABEL *)NULL;
CDKLABEL *plblSNT = (CDKLABEL *)NULL;
CDKLABEL *plblSNM = (CDKLABEL *)NULL;
CDKLABEL *plblLinkStatus = (CDKLABEL *)NULL;
CDKLABEL *plblAutoTranslate = (CDKLABEL *)NULL;
/**end***added by tlg for Q5313-40**2012.2.14****/ 	
CDKBUTTONBOX *pbtnGateWay = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnSendSnt = (CDKBUTTONBOX *)NULL;
/**start***added by tlg for Q5313-40**2012.2.14****/ 	
CDKBUTTONBOX *pbtnMSU = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnSNT = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnSNM = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnAutoTranslate = (CDKBUTTONBOX *)NULL;
CDKBUTTONBOX *pbtnLinkStatus = (CDKBUTTONBOX *)NULL;
/**end***added by tlg for Q5313-40**2012.2.14****/ 	
static chtype use_colors(WINDOW *pWin, int nPair, chtype nAttrs);
static void set_colors(WINDOW *pWin, int nPair, int nForeground, int nBackground);
void FocusToTmp (EObjectType cdktype, void *object, void *clientData, chtype key);
void FocusToItem (EObjectType cdktype, void *object, void *clientData, chtype key);
void FocusToSel (EObjectType cdktype, void *object, void *clientData, chtype key);
void FocusToBtn (EObjectType cdktype, void *object, void *clientData, chtype key);
void FocusToEnt (EObjectType cdktype, void *object, void *clientData, chtype key);
void FocusBtnToTmp (EObjectType cdktype, void *object, void *clientData, chtype key);

//preprocess
void PreProButton(EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnDPC(EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnObject(void *object, EObjectType cdkType1, void *object1, EObjectType cdkType2, void *object2, chtype input);
void PreProBtnClient(EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnClientSub (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnLink(EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnLinkSub (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnLinkGrp(EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnLinkGrpSub (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnLinkGrpSubDef (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnLinkGrpSubDbl (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnDpcSub (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnDpcSubPre (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnNetStart (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnSendTest (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnMSU (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnSNT (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnSNM (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnLinkStatus (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnAutoTranslate (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnMain (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnCic (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProTmpDpcSubStp (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProTmpDpcSubLinkGrp (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnDpcSubDir (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnCicTab (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnCicSub (EObjectType cdkType, void *object, void *clientData, chtype input);
void PreProBtnFile (EObjectType cdkType, void *object, void *clientData, chtype input);
//postprocess
void PostProTmpCicSubCicPcm(EObjectType cdkType, void *object, void *clientData, chtype input);
void PostProEntCic(EObjectType cdkType, void *object, void *clientData, chtype input);
//bind
void ForbidResponse (EObjectType cdktype, void *object, void *clientData, chtype key);
//other
void SetDataValueDef();
void SetDataToObject();
void SetTmpOpc();
void SetTmpServer1Ip();
void SetTmpServer2Ip();
void SetItemCodingStd();
void SetSelClient();
void SetSelLink();
void SetSelLinkGrp();
void SetSelDpc();
void SetSelCic();
void SetLblGateWay();
void SetLblSendSnt();
void SetLblLog();
void SetEntCic();
void SetlblCicSubCic(int nCicPcm);
void SetDataToConfig(char *lpFileName);
void SetObjectToData();
void SetConfigToData(char *pFileName);
void FormatNumToSimp(char * org, char *tag, int nPoint);
void FormatSimpToStd(const char *org ,char *tag, int nPoint);
void WriteKey (char *lpFileName, char *lpKeyName, char *lpKeyValue);
void WriteSection (char *lpFileName, char *lpSectionName);
void SetSelectionItems(CDKSELECTION *pSel, char *pcArrList[], int nSize);
void ScanDirToSel (char *pcFName, CDKSELECTION *psel);
void DestroyObject(EObjectType cdkType, void *object);
const char *CheckLllegalElement(int CurrentCicTab,int Current,int Dpc,int CicPcm,int IP,int Pcm,int CicPcmNum);
//bind
void ProcessMain (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessClient (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessClientSub (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessEorMesg (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessSuccMesg (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessLink (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessLinkSub (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessLinkGrp (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessLinkGrpSub (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessTick (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessDpc (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessDpcSub (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessCic (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessCicTab (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessCicSub (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessFile (EObjectType cdktype, void *object, void *clientData, chtype key);
void ProcessFileSel (EObjectType cdktype, void *object, void *clientData, chtype key);
//
long GetPrivateProfileString(char* lpAppName,char* lpKeyName,char* lpDefault,char* lpReturnedString,long nSize,char* lpFileName);
unsigned int GetPrivateProfileInt(char* lpAppName,char* lpKeyName,int nDefault,char* lpFileName);
boolean GetIpPcm (const char *org, int *nIp, int *nPcm);
boolean GetTmpValueToInt (const char *org, int *tag);
boolean GetDpcInfo (char *org, int *nLinkGrp, char *pStpSimp);
boolean GetUpDpcInfo (char *org, int *nLinkGrp, char *pSpSimp, int len);
void Tick (CDKLABEL *label, int n);
boolean IsIPError(char *pNumIP, int nPoint);
boolean GetTupRouter (const char *org, int *nIp, int *nPcm);
void FormatClientList (char *arrContent[], int nIndex, SS7CLIENTINFO *pSs7ClientInfo);
void FormatCicList (char *arrContent[], int nIndex, TUPROUTER *pTupRouter, DPCINFO *pDpcInfo);
void FormatLinkList (char *arrContent[], int nIndex, SS7PCMLINKINFO *pSs7PcmLinkInfo);
boolean GetLinkSetInfo(const char *org, LINKSETINFO *pstLinkSetInfo);
void FormatLinkGrpList (char *arrContent[], int nIndex, LINKSETINFO *pstLinkSetInfo);
void FormatDpcList (char *arrContent[], int nIndex, DPCINFO *pstDpcInfo);

int main (int argc, char **argv)
{
	InitSys();
	exit (0);
}

int InitSys()
{
	initscr ();
	refresh();
	curs_set (TRUE);
	pwinMain = newwin(MAINWIN_HEIGHT, MAINWIN_WIDTH, MAINWIN_YPOS, MAINWIN_XPOS);
	pscrMain = initCDKScreen (pwinMain);
	initCDKColor();
	set_colors (pwinMain, 1, COLOR_BLACK, COLOR_BLACK);
	wbkgd (pwinMain, use_colors (pwinMain, 1, A_BOLD));
	wrefresh(pwinMain);

	//public variables
	char *arrChoices[] = {" ", "* "};
	char *arrBtnOkCancel[] = {"Ok", "Cancel"};
	char *arrBtnOpenCancel[] = {"Open", "Cancel"};
	char *arrBtnSaveCancel[] = {"Save", "Cancel"};
	char *arrBtnTick[1];
	char *pPlt, *pOl;
	char *arrBorder[MAX_BORDER_HEIGHT];
	char *arrTemp[MAX_TEMP_LENGTH], *arrTick[1];
	int nI;
	nI = 0;
	while (nI < MAX_BORDER_HEIGHT)
	{
		arrBorder[nI] = "";
		nI = nI + 1;
	}


	//basic config-label
	arrBorder[0] = "<#UL> Link Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_BASIC_BORDER_WIDTH);
	arrBorder[MAX_BASIC_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblBasic = newCDKLabel (pscrMain, LBL_BASIC_BORDER_XPOS, LBL_BASIC_BORDER_YPOS, arrBorder,  MAX_BASIC_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_BASIC_BORDER_HEIGHT - 1] = "";

	//basic config-opc
	char *ppltOPC = "###. ###. ###";
	char *polOPC = "</B/0>___. ___. ___<!0>";
	ptmpOpc = newCDKTemplate (pscrMain, TMP_OPC_XPOS, TMP_OPC_YPOS, TMP_OPC_TTL_INFO, TMP_OPC_LBL_INFO, ppltOPC, polOPC, FALSE, FALSE);

	//basic config-server1 ip
	char *ppltServer1IP = "###. ###. ###. ###";
	char *polServer1IP = "</B/0>___. ___. ___. ___<!0>";
	ptmpServer1Ip = newCDKTemplate (pscrMain, TMP_SERVER1IP_XPOS, TMP_SERVER1IP_YPOS, TMP_SERVER1IP_TTL_INFO, TMP_SERVER1IP_LBL_INFO, ppltServer1IP, polServer1IP, FALSE, FALSE);
	drawCDKTemplate (ptmpServer1Ip, FALSE);

	//basic config-server2 ip
	char *ppltServer2IP = "###. ###. ###. ###";
	char *polServer2IP = "</B/0>___. ___. ___. ___<!0>";
	ptmpServer2Ip = newCDKTemplate (pscrMain, TMP_SERVER2IP_XPOS, TMP_SERVER2IP_YPOS, TMP_SERVER2IP_TTL_INFO, TMP_SERVER2IP_LBL_INFO, ppltServer2IP, polServer2IP, FALSE, FALSE);
	drawCDKTemplate (ptmpServer2Ip, FALSE);

	//basic config-coding standard
	arrCodingStd[0] = "24";
	arrCodingStd[1] = "14";
	pitemCodingStd = newCDKItemlist (pscrMain, ITEM_CODINGSTD_XPOS, ITEM_CODINGSTD_YPOS, ITEM_CODINGSTD_TTL_INFO, ITEM_CODINGSTD_LBL_INFO, arrCodingStd, 2, 0, FALSE, FALSE);
	setCDKItemlistBackgroundColor(pitemCodingStd, "</0>");

	//client config-label
	arrBorder[0] = "<#UL> Client Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_CLIENT_BORDER_WIDTH);
	arrBorder[MAX_CLIENT_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblClient = newCDKLabel (pscrMain, LBL_CLIENT_BORDER_XPOS, LBL_CLIENT_BORDER_YPOS, arrBorder,  MAX_CLIENT_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_CLIENT_BORDER_HEIGHT - 1] = "";

	//client config-selection
	pselClient = newCDKSelection (pscrMain, SEl_CLIENT_XPOS, SEL_CLIENT_YPOS, RIGHT, SEL_CLIENT_HEIGHT, SEL_CLIENT_WIDTH, SEL_CLIENT_TTL_INFO, arrClientList, -1, arrChoices, 2, A_REVERSE, TRUE, FALSE);

	//client config-button
	char *arrBtns[] = {"Add", "Modify", "delete"};
	pbtnClient = newCDKButtonbox (pscrMain, BTN_CLIENT_XPOS, BTN_CLIENT_YPOS, BTN_CLIENT_HEIGHT, BTN_CLIENT_WIDTH, BTN_CLIENT_TTL_INFO, 1, 3, arrBtns, 3, A_NORMAL, FALSE, FALSE);
	drawCDKButtonbox (pbtnClient, FALSE);

	//link config
	arrBorder[0] = "<#UL> Link Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_LINK_BORDER_WIDTH);
	arrBorder[MAX_LINK_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblLink = newCDKLabel (pscrMain, LBL_LINK_BORDER_XPOS, LBL_LINK_BORDER_YPOS, arrBorder,  MAX_LINK_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_LINK_BORDER_HEIGHT - 1] = "";

	//link config-selection
	pselLink = newCDKSelection (pscrMain, SEl_LINK_XPOS, SEL_LINK_YPOS, RIGHT, SEL_LINK_HEIGHT, SEL_LINK_WIDTH, SEL_LINK_TTL_INFO, arrLinkList, -1, arrChoices, 2, A_REVERSE, TRUE, FALSE);

	//link config-button
	pbtnLink = newCDKButtonbox (pscrMain, BTN_LINK_XPOS, BTN_LINK_YPOS, BTN_LINK_HEIGHT, BTN_LINK_WIDTH, BTN_LINK_TTL_INFO, 1, 3, arrBtns, 3, A_NORMAL, FALSE, FALSE);
	drawCDKButtonbox (pbtnLink, FALSE);

	//link group config
	arrBorder[0] = "<#UL> Link Group Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_LINKGRP_BORDER_WIDTH);
	arrBorder[MAX_LINKGRP_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblLinkGrp = newCDKLabel (pscrMain, LBL_LINKGRP_BORDER_XPOS, LBL_LINKGRP_BORDER_YPOS, arrBorder,  MAX_LINKGRP_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_LINKGRP_BORDER_HEIGHT - 1] = "";

	//link group config-selection
	char *arrLinkGrpList[2];
	pselLinkGrp = newCDKSelection (pscrMain, SEl_LINKGRP_XPOS, SEL_LINKGRP_YPOS, RIGHT, SEL_LINKGRP_HEIGHT, SEL_LINKGRP_WIDTH, SEL_LINKGRP_TTL_INFO, arrLinkGrpList, -1, arrChoices, 2, A_REVERSE, TRUE, FALSE);
	drawCDKSelection (pselLinkGrp, FALSE);

	//link config-button
	pbtnLinkGrp = newCDKButtonbox (pscrMain, BTN_LINKGRP_XPOS, BTN_LINKGRP_YPOS, BTN_LINKGRP_HEIGHT, BTN_LINKGRP_WIDTH, BTN_LINKGRP_TTL_INFO, 1, 3, arrBtns, 3, A_NORMAL, FALSE, FALSE);
	drawCDKButtonbox (pbtnLinkGrp, FALSE);

	arrBorder[0] = "<#UL> DPC Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_DPC_BORDER_WIDTH);
	arrBorder[MAX_DPC_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblDPC = newCDKLabel (pscrMain, LBL_DPC_BORDER_XPOS, LBL_DPC_BORDER_YPOS, arrBorder,  MAX_DPC_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_DPC_BORDER_HEIGHT - 1] = "";

	//DPC config-selection
	char *arrDPCList[2];
	pselDpc = newCDKSelection (pscrMain, SEl_DPC_XPOS, SEL_DPC_YPOS, RIGHT, SEL_DPC_HEIGHT, SEL_DPC_WIDTH, SEL_DPC_TTL_INFO, arrDPCList, -1, arrChoices, 2, A_REVERSE, TRUE, FALSE);
	//drawCDKSelection (pselDpc, FALSE);

	//DPC config-button
	pbtnDpc = newCDKButtonbox (pscrMain, BTN_DPC_XPOS, BTN_DPC_YPOS, BTN_DPC_HEIGHT, BTN_DPC_WIDTH, BTN_DPC_TTL_INFO, 1, 3, arrBtns, 3, A_NORMAL, FALSE, FALSE);
	drawCDKButtonbox (pbtnDpc, FALSE);

	//tup cic/isup cic config-label
	arrBorder[0] = "<#UL> Client Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_CIC_BORDER_WIDTH);
	arrBorder[MAX_CIC_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblCIC = newCDKLabel (pscrMain, LBL_CIC_BORDER_XPOS, LBL_CIC_BORDER_YPOS, arrBorder,  MAX_CIC_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_CIC_BORDER_HEIGHT - 1] = "";

	//tup cic/isup cic config-tab-button 
	char *arrBtnsCICTab[] = {"</0>TUP CIC Config", "ISUP CIC Config"};
	pbtnCicTab = newCDKButtonbox (pscrMain, BTN_CICTAB_XPOS, BTN_CICTAB_YPOS, BTN_CICTAB_HEIGHT, BTN_CICTAB_WIDTH, BTN_CICTAB_TTL_INFO, 1, 2, arrBtnsCICTab, 2, A_REVERSE, FALSE, FALSE);
	drawCDKButtonbox (pbtnCicTab, FALSE);

	//TUP CIC config/ISUP CIC config-label
	char *pCICMesg[0];
	pCICMesg[0] = "#IP(-1 means there not have default client IP)";
	plblCIC = newCDKLabel (pscrMain, LBL_CIC_XPOS, LBL_CIC_YPOS, pCICMesg, 1, FALSE, FALSE);
	drawCDKLabel (plblCIC, FALSE);

	//TUP CIC config-selection
	arrTupCicList[0] = "0     0        2                   64-95            IP[0]:PCM[0]          2.2.2        NULL";
	arrTupCicList[1] = "1     1        2                   64-95            IP[0]:PCM[2]          1.1.1        NULL";
	pselCic = newCDKSelection (pscrMain, SEl_CIC_XPOS, SEL_CIC_YPOS, RIGHT, SEL_CIC_HEIGHT, SEL_TUPCIC_WIDTH, SEL_CIC_TTL_INFO, arrTupCicList, -1, arrChoices, 2, A_REVERSE, TRUE, FALSE);
	drawCDKSelection (pselCic, TRUE);


	//TUP CIC config-button
	pbtnCic = newCDKButtonbox (pscrMain, BTN_CIC_XPOS, BTN_CIC_YPOS, BTN_CIC_HEIGHT, BTN_CIC_WIDTH, BTN_CIC_TTL_INFO, 1, 3, arrBtns, 3, A_NORMAL, FALSE, FALSE);
	drawCDKButtonbox (pbtnCic, FALSE);

	//TUP CIC config-entry
	pentCic = newCDKEntry (pscrMain, ENT_CIC_XPOS,  ENT_CIC_YPOS, ENT_CIC_TTL_INFO, ENT_CIC_LBL_INFO, A_NORMAL, '.', vMIXED, ENT_CIC_FLD_WIDTH, 0, 256, FALSE, FALSE);
	drawCDKEntry (pentCic, FALSE);

	//advanced config-label
	char *arrAdvTitle[5];
	arrAdvTitle[0] = "<#UL><#HL(1)> Advanced Config ";
	arrAdvTitle[1] = "";
	arrAdvTitle[2] = "";
	arrAdvTitle[3] = "";
	arrAdvTitle[4] = "</C><#LL><#HL(60)><#LR><!C>";
	plblAdv = newCDKLabel (pscrMain, LBL_ADV_XPOS, LBL_ADV_YPOS, arrAdvTitle, 5, TRUE, FALSE);
	drawCDKLabel (plblAdv, FALSE);

	//advanced config-net start
	arrTick[0] = "<#DI>";
	plblGateWay = newCDKLabel (pscrMain, LBL_NETSTART_XPOS, LBL_NETSTART_YPOS, arrTick, 1, FALSE, FALSE);
	arrTick[0] = "net start";
	pbtnGateWay = newCDKButtonbox (pscrMain, BTN_NETSTART_XPOS, BTN_NETSTART_YPOS, BTN_NETSTART_HEIGHT, BTN_NETSTART_WIDTH, BTN_NETSTART_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 

	//advanced config-send test message
	arrTick[0] = "<#DI>";
	plblSendSnt = newCDKLabel (pscrMain, LBL_SENDTEST_XPOS, LBL_SENDTEST_YPOS, arrTick, 1, TRUE, FALSE);
	arrTick[0] = "send test message";
	pbtnSendSnt = newCDKButtonbox (pscrMain, BTN_SENDTEST_XPOS, BTN_SENDTEST_YPOS, BTN_SENDTEST_HEIGHT, BTN_SENDTEST_WIDTH, BTN_SENDTEST_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 
	/***********start***added by tlg for Q5313-40**2012.2.14**************/ 
	arrTick[0] = "<#DI>";
	plblMSU = newCDKLabel (pscrMain, LBL_MSU_XPOS, LBL_MSU_YPOS, arrTick, 1, TRUE, FALSE);
	arrTick[0] = "Write  MSU Message to Log";
	pbtnMSU = newCDKButtonbox (pscrMain, BTN_MSU_XPOS, BTN_MSU_YPOS, BTN_MSU_HEIGHT, BTN_MSU_WIDTH, BTN_MSU_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 
	
	arrTick[0] = "<#DI>";
	plblSNT = newCDKLabel (pscrMain, LBL_SNT_XPOS, LBL_SNT_YPOS, arrTick, 1, TRUE, FALSE);
	arrTick[0] = "Write  SNT Message to Log";
	pbtnSNT = newCDKButtonbox (pscrMain, BTN_SNT_XPOS, BTN_SNT_YPOS, BTN_SNT_HEIGHT, BTN_SNT_WIDTH, BTN_SNT_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 

	arrTick[0] = "<#DI>";
	plblSNM = newCDKLabel (pscrMain, LBL_SNM_XPOS, LBL_SNM_YPOS, arrTick, 1, TRUE, FALSE);
	arrTick[0] = "Write  SNM Message to log";
	pbtnSNM = newCDKButtonbox (pscrMain, BTN_SNM_XPOS, BTN_SNM_YPOS, BTN_SNM_HEIGHT, BTN_SNM_WIDTH, BTN_SNM_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 	

	arrTick[0] = "<#DI>";
	plblLinkStatus = newCDKLabel (pscrMain, LBL_LinkStatus_XPOS, LBL_LinkStatus_YPOS, arrTick, 1, TRUE, FALSE);	
	arrTick[0] = "Write  Record Link Status to log";
	pbtnLinkStatus = newCDKButtonbox (pscrMain, BTN_LinkStatus_XPOS, BTN_LinkStatus_YPOS, BTN_LinkStatus_HEIGHT, BTN_LinkStatus_WIDTH, BTN_LinkStatus_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 
	
	arrTick[0] = "<#DI>";
	plblAutoTranslate = newCDKLabel (pscrMain, LBL_Translate_XPOS, LBL_Translate_YPOS, arrTick, 1, TRUE, FALSE);
	arrTick[0] = "Auto Translate Message";
	pbtnAutoTranslate = newCDKButtonbox (pscrMain, BTN_Translate_XPOS, BTN_Translate_YPOS, BTN_Translate_HEIGHT, BTN_Translate_WIDTH, BTN_Translate_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 

	/***********end***added by tlg for Q5313-40**2012.2.14**************/ 	
	//main-button
	char *arrMainBtns[] = {"Default", "Open", "Save", "Save As", "Exit"};
	pbtnMain = newCDKButtonbox (pscrMain, BTN_MAIN_XPOS, BTN_MAIN_YPOS, BTN_MAIN_HEIGHT, BTN_MAIN_WIDTH, BTN_MAIN_TTL_INFO, 1, 5, arrMainBtns, 5, A_NORMAL, FALSE, FALSE);
	//drawCDKButtonbox (pbtnMain, FALSE);

	//sub window
	//client config-sub window
	pswinClient = newwin(SUBWIN_CLIENT_HEIGHT, SUBWIN_CLIENT_WIDTH, (MAINWIN_HEIGHT - SUBWIN_CLIENT_HEIGHT) / 2 + MAINWIN_YPOS, (MAINWIN_WIDTH - SUBWIN_CLIENT_WIDTH) / 2 + MAINWIN_XPOS);
	pscrClientSub = initCDKScreen (pswinClient);
	//box (pswinClient, ACS_VLINE, ACS_HLINE);
	set_colors (pswinClient, 2, COLOR_BLACK, COLOR_WHITE);
	wbkgd (pswinClient, use_colors (pswinClient, 2, A_BOLD));

	//client config sub-label
	char *arrClientSubTitle[PUBLIC2_HEIGHT];
	arrClientSubTitle[0] = "<#UL><#HL(1)> Client IP Address Config ";
	arrClientSubTitle[1] = "";
	arrClientSubTitle[2] = "";
	arrClientSubTitle[3] = "";
	arrClientSubTitle[4] = "";
	arrClientSubTitle[5] = "";
	arrClientSubTitle[6] = "</C><#LL><#HL(35)><#LR><!C>";
	plblClientSub = newCDKLabel (pscrClientSub, LBL_CLIENTSUB_XPOS, LBL_CLIENTSUB_YPOS, arrClientSubTitle, LBL_CLIENTSUB_HEIGHT, TRUE, FALSE);

	//client config sub-tmp
	char *ppltClientIPSub = "###. ###. ###. ###";
	char *polClientIPSub = "</B/0>___. ___. ___. ___<!0>";
	ptmpClientIPSub = newCDKTemplate (pscrClientSub, CLIENTIPSUB_TMP_XPOS, CLIENTIPSUB_TMP_YPOS, CLIENTIPSUB_TMP_TTL_INFO, CLIENTIPSUB_TMP_LBL_INFO, ppltClientIPSub, polClientIPSub, FALSE, FALSE);

	//client config sub-button
	pbtnClientSub = newCDKButtonbox (pscrClientSub, BTN_CLIENTSUB_XPOS, BTN_CLIENTSUB_YPOS, BTN_CLIENTSUB_HEIGHT, BTN_CLIENTSUB_WIDTH, BTN_CLIENTSUB_TTL_INFO, 1, 2, arrBtnOkCancel, 2, A_NORMAL, FALSE, FALSE);
	
	//link config-sub window
	pswinLink = newwin(SUBWIN_LINK_HEIGHT, SUBWIN_LINK_WIDTH, (MAINWIN_HEIGHT - SUBWIN_LINK_HEIGHT) / 2 + MAINWIN_YPOS, (MAINWIN_WIDTH - SUBWIN_LINK_WIDTH) / 2 + MAINWIN_XPOS);
	pscrLinkSub = initCDKScreen (pswinLink);
	set_colors (pswinLink, 3, COLOR_BLACK, COLOR_WHITE);
	wbkgd (pswinLink, use_colors (pswinLink, 3, A_BOLD));

	//link config sub-label
	arrBorder[0] = "<#UL> PCM Link Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_LINKSUB_BORDER_WIDTH);
	arrBorder[MAX_LINKSUB_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblLinkSub = newCDKLabel (pscrLinkSub, LBL_LINKSUB_XPOS, LBL_LINKSUB_YPOS, arrBorder, MAX_LINKSUB_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_LINKSUB_BORDER_HEIGHT - 1] = "";

	//link config sub-client template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpLinkSubClt = newCDKTemplate (pscrLinkSub, TMP_LINKSUBCLT_XPOS,TMP_LINKSUBCLT_YPOS, TMP_LINKSUBCLT_TTL_INFO, TMP_LINKSUBCLT_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//link config sub-pcm template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpLinkSubPcm = newCDKTemplate (pscrLinkSub, TMP_LINKSUBPCM_XPOS,TMP_LINKSUBPCM_YPOS, TMP_LINKSUBPCM_TTL_INFO, TMP_LINKSUBPCM_LBL_INFO, pPlt, pOl, FALSE, FALSE);
	
	//link config sub-button
	pbtnLinkSub = newCDKButtonbox (pscrLinkSub, BTN_LINKSUB_XPOS, BTN_LINKSUB_YPOS, BTN_LINKSUB_HEIGHT, BTN_LINKSUB_WIDTH, BTN_LINKSUB_TTL_INFO, 1, 2, arrBtnOkCancel, 2, A_NORMAL, FALSE, FALSE);

	//link group config-sub window
	pswinLinkGrp = newwin(SUBWIN_LINKGRP_HEIGHT, SUBWIN_LINKGRP_WIDTH, (MAINWIN_HEIGHT - SUBWIN_LINKGRP_HEIGHT) / 2 + MAINWIN_YPOS, (MAINWIN_WIDTH - SUBWIN_LINKGRP_WIDTH) / 2 + MAINWIN_XPOS);
	pscrLinkGrpSub = initCDKScreen (pswinLinkGrp);
	set_colors (pswinLinkGrp, 4, COLOR_BLACK, COLOR_WHITE);
	wbkgd (pswinLinkGrp, use_colors (pswinLinkGrp, 4, A_BOLD));

	//link group config sub-label
	arrBorder[0] = "<#UL> Link Group Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_LINKGRPSUB_BORDER_WIDTH);
	arrBorder[MAX_LINKGRPSUB_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblLinkGrpSub = newCDKLabel (pscrLinkGrpSub, LBL_LINKGRPSUB_BORDER_XPOS, LBL_LINKGRPSUB_BORDER_YPOS, arrBorder,  MAX_LINKGRPSUB_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_LINKGRPSUB_BORDER_HEIGHT - 1] = "";

	//link group config sub-link1 template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpLinkGrpSubLink1 = newCDKTemplate (pscrLinkGrpSub, TMP_LINKGRPSUBLINK1_XPOS,TMP_LINKGRPSUBLINK1_YPOS, TMP_LINKGRPSUBLINK1_TTL_INFO, TMP_LINKGRPSUBLINK1_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//link group config sub-link2 template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpLinkGrpSubLink2 = newCDKTemplate (pscrLinkGrpSub, TMP_LINKGRPSUBLINK2_XPOS,TMP_LINKGRPSUBLINK2_YPOS, TMP_LINKGRPSUBLINK2_TTL_INFO, TMP_LINKGRPSUBLINK2_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//link group config sub-opc template
	pPlt = "###. ###. ###";
	pOl = "</B>___. ___. ___<!B>";
	ptmpLinkGrpSubOpc = newCDKTemplate (pscrLinkGrpSub, TMP_LINKGRPSUBOPC_XPOS,TMP_LINKGRPSUBOPC_YPOS, TMP_LINKGRPSUBOPC_TTL_INFO, TMP_LINKGRPSUBOPC_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//link group config sub-double link-label
	arrTick[0] = "<#DI>";
	plblLinkGrpSubDbl = newCDKLabel (pscrLinkGrpSub, LBL_LINKGRPSUBDBL_XPOS, LBL_LINKGRPSUBDBL_YPOS, arrTick, 1, FALSE, FALSE);
	arrTick[0] = "double link";
	pbtnLinkGrpSubDbl = newCDKButtonbox (pscrLinkGrpSub, BTN_LINKGRPSUBDBL_XPOS, BTN_LINKGRPSUBDBL_YPOS, BTN_LINKGRPSUBDBL_HEIGHT, BTN_LINKGRPSUBDBL_WIDTH, BTN_LINKGRPSUBDBL_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 

	//link group config sub-default opc-label
	arrTick[0] = "<#DI>";
	plblLinkGrpSubDef = newCDKLabel (pscrLinkGrpSub, LBL_LINKGRPSUBDEF_XPOS, LBL_LINKGRPSUBDEF_YPOS, arrTick, 1, FALSE, FALSE);
	arrTick[0] = "default OPC";
	pbtnLinkGrpSubDef = newCDKButtonbox (pscrLinkGrpSub, BTN_LINKGRPSUBDEF_XPOS, BTN_LINKGRPSUBDEF_YPOS, BTN_LINKGRPSUBDEF_HEIGHT, BTN_LINKGRPSUBDEF_WIDTH, BTN_LINKGRPSUBDEF_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 

	//link group config sub-button
	pbtnLinkGrpSub = newCDKButtonbox (pscrLinkGrpSub, BTN_LINKGRPSUB_XPOS, BTN_LINKGRPSUB_YPOS, BTN_LINKGRPSUB_HEIGHT, BTN_LINKGRPSUB_WIDTH, BTN_LINKGRPSUB_TTL_INFO, 1, 2, arrBtnOkCancel, 2, A_NORMAL, FALSE, FALSE);


	//DPC config-sub window
	pswinDpc = newwin(SUBWIN_DPC_HEIGHT, SUBWIN_DPC_WIDTH, (MAINWIN_HEIGHT - SUBWIN_DPC_HEIGHT) / 2 + MAINWIN_YPOS, (MAINWIN_WIDTH - SUBWIN_DPC_WIDTH) / 2 + MAINWIN_XPOS);
	pscrDpcSub = initCDKScreen (pswinDpc);
	set_colors (pswinDpc, 5, COLOR_BLACK, COLOR_WHITE);
	wbkgd (pswinDpc, use_colors (pswinDpc, 5, A_BOLD));

	//DPC config sub-label
	arrBorder[0] = "<#UL> DPC Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_DPC_BORDER_WIDTH);
	arrBorder[MAX_DPCSUB_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblDpcSub = newCDKLabel (pscrDpcSub, LBL_DPCSUB_BORDER_XPOS, LBL_DPCSUB_BORDER_YPOS, arrBorder,  MAX_DPCSUB_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_DPCSUB_BORDER_HEIGHT - 1] = "";

	//DPC config sub-direct link-label
	arrTick[0] = "<#DI>";
	plblDpcSubDir = newCDKLabel (pscrDpcSub, LBL_DPCSUBDIR_XPOS, LBL_DPCSUBDIR_YPOS, arrTick, 1, FALSE, FALSE);
	arrTick[0] = "Associated Mode";
	pbtnDpcSubDir = newCDKButtonbox (pscrDpcSub, BTN_DPCSUBDIR_XPOS, BTN_DPCSUBDIR_YPOS, BTN_DPCSUBDIR_HEIGHT, BTN_DPCSUBDIR_WIDTH, BTN_DPCSUBDIR_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 

	//DPC config sub-pre-direct link-label
	arrTick[0] = "<#DI>";
	plblDpcSubPre = newCDKLabel (pscrDpcSub, LBL_DPCSUBPRE_XPOS, LBL_DPCSUBPRE_YPOS, arrTick, 1, FALSE, FALSE);
	arrTick[0] = "Quasi-Associated ";
	pbtnDpcSubPre = newCDKButtonbox (pscrDpcSub, BTN_DPCSUBPRE_XPOS, BTN_DPCSUBPRE_YPOS, BTN_DPCSUBPRE_HEIGHT, BTN_DPCSUBPRE_WIDTH, BTN_DPCSUBPRE_TTL_INFO, 1, 1, arrTick, 1, A_NORMAL, FALSE, FALSE); 

	//DPC config sub-STP template
	pPlt = "###. ###. ###";
	pOl = "</B>___. ___. ___<!B>";
	ptmpDpcSubStp = newCDKTemplate (pscrDpcSub, TMP_DPCSUBSTP_XPOS,TMP_DPCSUBSTP_YPOS, TMP_DPCSUBSTP_TTL_INFO, TMP_DPCSUBSTP_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//DPC config sub-SP template
	pPlt = "###. ###. ###";
	pOl = "</B>___. ___. ___<!B>";
	ptmpDpcSubSp = newCDKTemplate (pscrDpcSub, TMP_DPCSUBSP_XPOS,TMP_DPCSUBSP_YPOS, TMP_DPCSUBSP_TTL_INFO, TMP_DPCSUBSP_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//DPC config sub-link group template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpDpcSubLinkGrp = newCDKTemplate (pscrDpcSub, TMP_DPCSUBLINKGRP_XPOS,TMP_DPCSUBLINKGRP_YPOS, TMP_DPCSUBLINKGRP_TTL_INFO, TMP_DPCSUBLINKGRP_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//DPC config sub-button
	pbtnDpcSub = newCDKButtonbox (pscrDpcSub, BTN_DPCSUB_XPOS, BTN_DPCSUB_YPOS, BTN_DPCSUB_HEIGHT, BTN_DPCSUB_WIDTH, BTN_DPCSUB_TTL_INFO, 1, 2, arrBtnOkCancel, 2, A_NORMAL, FALSE, FALSE);


	//CIC config-sub window
	pswinCic = newwin(SUBWIN_CIC_HEIGHT, SUBWIN_CIC_WIDTH, (MAINWIN_HEIGHT - SUBWIN_CIC_HEIGHT) / 2 + MAINWIN_YPOS, (MAINWIN_WIDTH - SUBWIN_CIC_WIDTH) / 2 + MAINWIN_XPOS);
	pscrCicSub = initCDKScreen (pswinCic);
	set_colors (pswinCic, 6, COLOR_BLACK, COLOR_WHITE);
	wbkgd (pswinCic, use_colors (pswinCic, 6, A_BOLD));

	//CIC config sub-label
	arrBorder[0] = "<#UL> CIC Config ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_CICSUB_BORDER_WIDTH);
	arrBorder[MAX_CICSUB_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblCicSub = newCDKLabel (pscrCicSub, LBL_CICSUB_BORDER_XPOS, LBL_CICSUB_BORDER_YPOS, arrBorder,  MAX_CICSUB_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_CICSUB_BORDER_HEIGHT - 1] = "";

	//CIC config sub-DPC template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpCicSubDpc = newCDKTemplate (pscrCicSub, TMP_CICSUBDPC_XPOS,TMP_CICSUBDPC_YPOS, TMP_CICSUBDPC_TTL_INFO, TMP_CICSUBDPC_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//CIC config sub-DPC template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpCicSubCicPcm = newCDKTemplate (pscrCicSub, TMP_CICSUBCICPCM_XPOS,TMP_CICSUBCICPCM_YPOS, TMP_CICSUBCICPCM_TTL_INFO, TMP_CICSUBCICPCM_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//CIC config sub-	CIC range- label
	arrTemp[0] = "(CIC range with </B>0<!B> - </B>31<!B>)";
	plblCicSubCic = newCDKLabel (pscrCicSub, LBL_CICSUBCIC_XPOS, LBL_CICSUBCIC_YPOS, arrTemp, 1, FALSE, FALSE);

	//CIC config sub-	corresponding- label
	arrTemp[0] = "Corresponding :";
	plblCicSubCor = newCDKLabel (pscrCicSub, LBL_CICSUBCOR_XPOS, LBL_CICSUBCOR_YPOS, arrTemp, 1, FALSE, FALSE);

	//CIC config sub-client ip- template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpCicSubIp = newCDKTemplate (pscrCicSub, TMP_CICSUBCLIENTIP_XPOS,TMP_CICSUBCLIENTIP_YPOS, TMP_CICSUBCLIENTIP_TTL_INFO, TMP_CICSUBCLIENTIP_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//CIC config sub-PCM- template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpCicSubPcm = newCDKTemplate (pscrCicSub, TMP_CICSUBPCM_XPOS,TMP_CICSUBPCM_YPOS, TMP_CICSUBPCM_TTL_INFO, TMP_CICSUBPCM_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//CIC config sub-CIC_PCM number- template
	pPlt = "###";
	pOl = "</B>___<!B>";
	ptmpCicSubCicPcmNum = newCDKTemplate (pscrCicSub, TMP_CICSUBCICPCMNUM_XPOS,TMP_CICSUBCICPCMNUM_YPOS, TMP_CICSUBCICPCMNUM_TTL_INFO, TMP_CICSUBCICPCMNUM_LBL_INFO, pPlt, pOl, FALSE, FALSE);

	//CIC config sub-button
	pbtnCicSub = newCDKButtonbox (pscrCicSub, BTN_CICSUB_XPOS, BTN_CICSUB_YPOS, BTN_CICSUB_HEIGHT, BTN_CICSUB_WIDTH, BTN_CICSUB_TTL_INFO, 1, 2, arrBtnOkCancel, 2, A_NORMAL, FALSE, FALSE);

	//file selection-window
	pswinFile = newwin(SUBWIN_FILE_HEIGHT, SUBWIN_FILE_WIDTH, (MAINWIN_HEIGHT - SUBWIN_FILE_HEIGHT) / 2 + MAINWIN_YPOS, (MAINWIN_WIDTH - SUBWIN_FILE_WIDTH) / 2 + MAINWIN_XPOS);
	pscrFile = initCDKScreen (pswinFile);
	set_colors (pswinFile, 7, COLOR_BLACK, COLOR_WHITE);
	wbkgd (pswinFile, use_colors (pswinFile, 7, A_BOLD));

	//file selection-label
	arrBorder[0] = "<#UL> Open File ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_FILE_BORDER_WIDTH);
	arrBorder[MAX_FILE_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblFileOpen = newCDKLabel (pscrFile, LBL_FILE_BORDER_XPOS, LBL_FILE_BORDER_YPOS, arrBorder,  MAX_FILE_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_FILE_BORDER_HEIGHT - 1] = "";
	eraseCDKLabel (plblFileOpen);

	arrBorder[0] = "<#UL> Save File ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_FILE_BORDER_WIDTH);
	arrBorder[MAX_FILE_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblFileSave = newCDKLabel (pscrFile, LBL_FILE_BORDER_XPOS, LBL_FILE_BORDER_YPOS, arrBorder,  MAX_FILE_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_FILE_BORDER_HEIGHT - 1] = "";
	eraseCDKLabel (plblFileSave);

	arrBorder[0] = "<#UL> Save As File ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_FILE_BORDER_WIDTH);
	arrBorder[MAX_FILE_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblFileSaveAs = newCDKLabel (pscrFile, LBL_FILE_BORDER_XPOS, LBL_FILE_BORDER_YPOS, arrBorder,  MAX_FILE_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_FILE_BORDER_HEIGHT - 1] = "";
	eraseCDKLabel (plblFileSaveAs);

	//file selection-selection
	char *pcArrFileList[1];
	pselFile = newCDKSelection (pscrFile, SEl_FILE_XPOS, SEL_FILE_YPOS, RIGHT, SEL_FILE_HEIGHT, SEL_FILE_WIDTH, SEL_FILE_TTL_INFO, pcArrFileList, -1, arrChoices, 2, A_REVERSE, TRUE, FALSE);

	//file selection-entry
	pentFile = newCDKEntry (pscrFile, ENT_FILE_XPOS,  ENT_FILE_YPOS, ENT_FILE_TTL_INFO, ENT_FILE_LBL_INFO, A_NORMAL, '_', vMIXED, ENT_FILE_FLD_WIDTH, 0, 256, FALSE, FALSE);

	//file selection-button
	pbtnFile = newCDKButtonbox (pscrFile, BTN_FILE_XPOS, BTN_FILE_YPOS, BTN_FILE_HEIGHT, BTN_FILE_WIDTH, BTN_FILE_TTL_INFO, 1, 2, arrBtnOpenCancel, 2, A_REVERSE, FALSE, FALSE);

	//error message-sub window
	pswinEorMesg = newwin(SUBWIN_EORMESG_HEIGHT, SUBWIN_EORMESG_WIDTH, (MAINWIN_HEIGHT - SUBWIN_EORMESG_HEIGHT) / 2 + MAINWIN_YPOS, (MAINWIN_WIDTH - SUBWIN_EORMESG_WIDTH) / 2 + MAINWIN_XPOS);
	pscrEorMesg = initCDKScreen (pswinEorMesg);
	set_colors (pswinEorMesg, 8, COLOR_BLACK, COLOR_WHITE);
	wbkgd (pswinEorMesg, use_colors (pswinEorMesg, 8, A_BOLD));

	//error message sub-label
	arrClientSubTitle[0] = "<#UL> Error Message ";
	plblEorMesg = newCDKLabel (pscrEorMesg, LBL_EORMESG_XPOS, LBL_EORMESG_YPOS, arrClientSubTitle, LBL_EORMESG_HEIGHT, TRUE, FALSE);
	
	//error message content sub-label
	g_pcArrEorMesg[0] = "                                  ";
	g_pcArrEorMesg[1] = "                                  ";
	plblEorMesgCon = newCDKLabel (pscrEorMesg, LBL_EORMESGCON_XPOS, LBL_EORMESGCON_YPOS, g_pcArrEorMesg, 2, FALSE, FALSE);

	//error message sub-button
	pbtnEorMesg = newCDKButtonbox (pscrEorMesg, BTN_EORMESG_XPOS, BTN_EORMESG_YPOS, BTN_EORMESG_HEIGHT, BTN_EORMESG_WIDTH, BTN_EORMESG_TTL_INFO, 1, 1, arrBtnOkCancel, 1, A_REVERSE, FALSE, FALSE);

	//success message	
	pswinSuccMesg = newwin(SUBWIN_SUCCMESG_HEIGHT, SUBWIN_SUCCMESG_WIDTH, (MAINWIN_HEIGHT - SUBWIN_SUCCMESG_HEIGHT) / 2 + MAINWIN_YPOS, (MAINWIN_WIDTH - SUBWIN_SUCCMESG_WIDTH) / 2 + MAINWIN_XPOS);
	pscrSuccMesg = initCDKScreen (pswinSuccMesg);
	set_colors (pswinSuccMesg, 9, COLOR_BLACK, COLOR_WHITE);
	wbkgd (pswinSuccMesg, use_colors (pswinSuccMesg, 9, A_BOLD));

	arrBorder[0] = "<#UL> Success Message ";
	snprintf (arrTemp, MAX_TEMP_LENGTH, "</C><#LL><#HL(%d)><#LR><!C>", MAX_SUCCMESG_BORDER_WIDTH);
	arrBorder[MAX_SUCCMESG_BORDER_HEIGHT - 1] = copyChar (arrTemp);
	plblSuccMesg = newCDKLabel (pscrSuccMesg, LBL_SUCCMESG_BORDER_XPOS, LBL_SUCCMESG_BORDER_YPOS, arrBorder,  MAX_SUCCMESG_BORDER_HEIGHT, TRUE, FALSE);
	arrBorder[0] = "";
	arrBorder[MAX_SUCCMESG_BORDER_HEIGHT - 1] = "";

	g_pcArrSuccMesg[0] = "                                    ";
	g_pcArrSuccMesg[1] = "                                    ";
	plblSuccMesgCon = newCDKLabel (pscrSuccMesg, LBL_SUCCMESGCON_XPOS, LBL_SUCCMESGCON_YPOS, g_pcArrSuccMesg, 2, FALSE, FALSE);

	pbtnSuccMesg = newCDKButtonbox (pscrSuccMesg, BTN_SUCCMESG_XPOS, BTN_SUCCMESG_YPOS, BTN_SUCCMESG_HEIGHT, BTN_SUCCMESG_WIDTH, BTN_SUCCMESG_TTL_INFO, 1, 1, arrBtnOkCancel, 1, A_REVERSE, FALSE, FALSE);

	//
	refreshCDKScreen(pscrMain);

	getcwd (g_cArrFNameDef, 256);
	strcat (g_cArrFNameDef, "/");
	strcat (g_cArrFNameDef, CONFIG_FILENAMEDEF);
	if (0 == access (g_cArrFNameDef, 0))
	{
		SetConfigToData (g_cArrFNameDef);
		SetDataToObject ();
		strcpy (g_cArrFName, g_cArrFNameDef);
	}
	else
	{
		SetDataValueDef();
		SetDataToObject();
		g_cArrFName[0] = '\0';
	}
	//InitObjectValue();
	refreshCDKScreen (pscrMain);
	arrPan[WIN_MAIN] = new_panel (pwinMain);
	arrPan[WIN_CLIENT] = new_panel (pswinClient);
	arrPan[WIN_LINK] = new_panel (pswinLink);
	arrPan[WIN_EORMESG] = new_panel (pswinEorMesg);
	arrPan[WIN_SUCCMESG] = new_panel (pswinSuccMesg);
	arrPan[WIN_LINKGRP]= new_panel (pswinLinkGrp);
	arrPan[WIN_DPC] = new_panel (pswinDpc);
	arrPan[WIN_OPEN] = new_panel (pswinFile);
	arrPan[WIN_SAVE] = new_panel (pswinFile);
	arrPan[WIN_SAVEAS] = new_panel (pswinFile);

	//ShowWin (WIN_SUCCMESG);
	//activateCDKTemplate (ptmpDpcSubStp, NULL);

	//printw ("tt %d", atoi("-1a"));refresh();

	BindObject();
	PreProcessObject();
	PostProcessObject();

	activateCDKTemplate (ptmpOpc, NULL);
	//waitCDKLabel (plblGateWay, KEY_TAB | KEY_LEFT);
}

void SetConfigToData(char *pFileName)
{
	char arrKeyValue[50];
	char arrKeyStdValue[20];
	int nI, nMax, nJ, nCount;
	char arrContent[100], arrKeyName[30];
	char *pC1, *pC2; 

	FILE *pFile = fopen (pFileName, "r");
	if (!pFile)
		return;
	fclose (pFile);
	
	
	//Ss7SystemConfig
	GetPrivateProfileString (CONFIG_SECNAME_SS7SYSTEMCONFIG, CONFIG_KEYNAME_OPC, "\0", stSs7SystemConfig.cArrOpc, MAX_POINTCODE_LEN, pFileName);
	GetPrivateProfileString (CONFIG_SECNAME_SS7SYSTEMCONFIG, CONFIG_KEYNAME_SERVERIP, CONFIG_KEYVALUE_SERVER1IPDEF, stSs7SystemConfig.cArrServerIp, MAX_IP_LEN, pFileName);
	GetPrivateProfileString (CONFIG_SECNAME_SS7SYSTEMCONFIG, CONFIG_KEYNAME_SECONDSERVERIP, CONFIG_KEYVALUE_SECONDSERVERIPDEF, stSs7SystemConfig.cArrSecondServerIp, MAX_IP_LEN, pFileName);
	stSs7SystemConfig.nPort = GetPrivateProfileInt (CONFIG_SECNAME_SS7SYSTEMCONFIG, CONFIG_KEYNAME_PORT, CONFIG_KEYVALUE_PORTDEF, pFileName);
	stSs7SystemConfig.nConfigMtp3AsStp = GetPrivateProfileInt (CONFIG_SECNAME_SS7SYSTEMCONFIG, CONFIG_KEYNAME_CONFIGMTP3ASSTP, CONFIG_KEYVALUE_CONFIGMTP3ASSTPDEF, pFileName);
	GetPrivateProfileString (CONFIG_SECNAME_SS7SYSTEMCONFIG, CONFIG_KEYNAME_SPCODELEN, CONFIG_KEYVALUE_SPCODELENDEF, stSs7SystemConfig.cArrSpCodeLen, MAX_SPCODE_LEN, pFileName);

	//Ss7ClientInfo
	stSs7SystemConfig.nMaxSs7Client = GetPrivateProfileInt (CONFIG_SECNAME_SS7CLIENTINFO, CONFIG_KEYNAME_MAXSS7CLIENT, CONFIG_KEYVALUE_MAXCLIENTDEF, pFileName);
	nI = 0, nCount = 0;
	while (nI < stSs7SystemConfig.nMaxSs7Client)
	{
		sprintf (arrKeyName, CONFIG_KEYNAME_IP, nI);
		if (!(GetPrivateProfileString (CONFIG_SECNAME_SS7CLIENTINFO, arrKeyName, "\0", stSs7ClientInfo[nCount].cArrIp, MAX_IP_LEN, pFileName)))
		{
			nI = nI + 1;
			continue;
		}
		nCount = nCount + 1;
		nI = nI + 1;
	}

	//Ss7PcmLinkInfo
	stSs7SystemConfig.nMaxSs7Pcm= GetPrivateProfileInt (CONFIG_SECNAME_SS7PCMLINKINFO, CONFIG_KEYNAME_MAXSS7PCM, CONFIG_KEYVALUE_MAXLINKDEF, pFileName);
	nI = 0, nCount = 0;
	while (nI < stSs7SystemConfig.nMaxSs7Pcm)
	{
		sprintf (arrKeyName, CONFIG_KEYNAME_SS7PCMLINK, nI);
		if (!(GetPrivateProfileString (CONFIG_SECNAME_SS7PCMLINKINFO, arrKeyName, NULL, arrKeyValue, 50, pFileName)))
		{
			nI = nI + 1;
			continue;
		}
		
		if (!GetIpPcm (arrKeyValue, &(stSs7PcmLinkInfo[nCount].nIp), &(stSs7PcmLinkInfo[nCount].nPcm)))
		{
			nI = nI + 1;
			continue;
		}
		nCount = nCount + 1;
		nI = nI + 1;
	}

	//LinkSetInfo
	stSs7SystemConfig.nMaxLinkSet = GetPrivateProfileInt (CONFIG_SECNAME_LINKSETINFO, CONFIG_KEYNAME_MAXLINKSET, CONFIG_KEYVALUE_MAXLINKSETDEF, pFileName);
	nI = 0, nCount = 0;
	while (nI < stSs7SystemConfig.nMaxLinkSet)
	{
		sprintf (arrKeyName, CONFIG_KEYNAME_LINKSET, nI);
		if (!(GetPrivateProfileString (CONFIG_SECNAME_LINKSETINFO, arrKeyName, NULL, arrKeyValue, 50, pFileName)))
		{
			nI = nI + 1;
			continue;
		}
		int nLink1, nLink2;
		if (!GetLinkSetInfo (arrKeyValue, &(stLinkSetInfo[nCount])))
		{
			nI = nI + 1;
			continue;
		}
		nCount = nCount + 1;
		nI = nI + 1;
	}

	//DPCInfo
	stSs7SystemConfig.nMaxDpc = GetPrivateProfileInt (CONFIG_SECNAME_DPCINFO, CONFIG_KEYNAME_MAXDPC, CONFIG_KEYVALUE_MAXDPCDEF, pFileName);
	//stSs7SystemConfig.nMaxUpDpc = stSs7SystemConfig.nMaxDpc;
	nI = 0, nCount = 0;
	/***********start***added by tlg for Q5313-40**2012.2.14**************/ 	
	while (nI < stSs7SystemConfig.nMaxDpc)
	{
		sprintf (arrKeyName, CONFIG_KEYNAME_DPC, nI);
		if (!(GetPrivateProfileString (CONFIG_SECNAME_DPCINFO, arrKeyName, NULL, arrKeyValue, 50, pFileName)))
		{
			nI = nI + 1;
			continue;
		}
		
		if (!GetDpcInfo (arrKeyValue, &(stDpcInfo[nCount].nLinkGrp), stDpcInfo[nCount].cArrSp))
		{
			nI = nI + 1;
			continue;
		}
		nCount = nCount + 1;
        nI = nI + 1;
	}

	for ( nI = 0; nI < stSs7SystemConfig.nMaxDpc; nI++ )
	{
		strcpy(stDpcInfo[nI].cArrStp,stDpcInfo[nI].cArrSp);
	}	

	char arrKeyValueUpDpc[50];
	stSs7SystemConfig.nMaxUpDpc = GetPrivateProfileInt (CONFIG_SECNAME_DPCINFO, CONFIG_KEYNAME_MAXDPC, CONFIG_KEYVALUE_MAXDPCDEF, pFileName);
	nI = 0,nCount = 0;
	while (nI < stSs7SystemConfig.nMaxUpDpc)
	{	
		sprintf (arrKeyName, CONFIG_KEYNAME_UP_DPC, nI);
		if (!(GetPrivateProfileString (CONFIG_SECNAME_UP_DPCINFO, arrKeyName, NULL, arrKeyValueUpDpc, 50, pFileName)))
		{
			nI = nI + 1;
			continue;
		}
		if (!GetDpcInfo (arrKeyValueUpDpc, &(stDpcInfo[nCount].nLinkGrp), stDpcInfo[nCount].cArrStp))
		{
			nI = nI + 1;
			continue;
		}
		nCount = nCount + 1;
		nI = nI + 1;
	}
	/***********end***added by tlg for Q5313-40**2012.2.14**************/ 	
	//TUPRouter、ISUPRouter
	nI = 0, nCount = 0;
	int nCount1 = 0;
	while (nI < stSs7SystemConfig.nMaxDpc)
	{
		nJ = 0;
		while (nJ < MAX_CICITEMS)
		{
			sprintf (arrKeyName, CONFIG_KEYNAME_UPDPC_CICPCM, nI, nJ);

			if (GetPrivateProfileString (CONFIG_SECNAME_TUPROUTER, arrKeyName, NULL, arrKeyValue, 50, pFileName) && GetTupRouter (arrKeyValue, &stTupRouter[nCount].nIp, &stTupRouter[nCount].nPcm))
			{
				//TUP
				stTupRouter[nCount].nDpc = nI;
				stTupRouter[nCount].nCicPcm = nJ;
				nCount = nCount + 1;
			}
			if (GetPrivateProfileString (CONFIG_SECNAME_ISUPROUTER, arrKeyName, NULL, arrKeyValue, 50, pFileName) && GetTupRouter (arrKeyValue, &stIsupRouter[nCount1].nIp, &stIsupRouter[nCount1].nPcm))
			{
				//ISUP
				stIsupRouter[nCount1].nDpc = nI;
				stIsupRouter[nCount1].nCicPcm = nJ;
				nCount1 = nCount1 + 1;
			}

			nJ = nJ + 1;
		}

		nI = nI + 1;
	}
	stSs7SystemConfig.nMaxTupRouter = nCount;
	stSs7SystemConfig.nMaxIsupRouter = nCount1;

	//Monitor
	stSs7SystemConfig.nSendSnt = GetPrivateProfileInt (CONFIG_SECNAME_SS7SYSTEMCONFIG, CONFIG_KEYNAME_SENDSNT, CONFIG_KEYVALUE_SENDSNTDEF, pFileName);
	stSs7SystemConfig.nConfigAsGateway = GetPrivateProfileInt (CONFIG_SECNAME_MONITOR, CONFIG_KEYNAME_CONFIGASGATEWAY, CONFIG_KEYVALUE_CONFIGASGATEWAYDEF, pFileName);
	stSs7SystemConfig.nTxMsuListMaxItem = GetPrivateProfileInt (CONFIG_SECNAME_MONITOR, CONFIG_KEYNAME_TXMSULISTMAXITEM, CONFIG_KEYVALUE_TXMSULISTMAXITEMDEF, pFileName);
	stSs7SystemConfig.nRcvMsuListMaxItem = GetPrivateProfileInt (CONFIG_SECNAME_MONITOR, CONFIG_KEYNAME_RCVMSULISTMAXITEM, CONFIG_KEYVALUE_RCVMSULISTMAXITEMDEF, pFileName);
	stSs7SystemConfig.MSU = GetPrivateProfileInt (CONFIG_SECNAME_MONITOR, CONFIG_KEYNAME_CONFIGMSU, CONFIG_KEYVALUE_CONFIGMSUDEF, pFileName);
	stSs7SystemConfig.SNT = GetPrivateProfileInt (CONFIG_SECNAME_MONITOR, CONFIG_KEYNAME_CONFIGSNT, CONFIG_KEYVALUE_CONFIGSNTDEF, pFileName);
	stSs7SystemConfig.SNM = GetPrivateProfileInt (CONFIG_SECNAME_MONITOR, CONFIG_KEYNAME_CONFIGSNM, CONFIG_KEYVALUE_CONFIGSNMDEF, pFileName);
	stSs7SystemConfig.LinkStatus = GetPrivateProfileInt (CONFIG_SECNAME_MONITOR, CONFIG_KEYNAME_CONFIGLINKSTATUS, CONFIG_KEYVALUE_CONFIGLINKSTATUSDEF, pFileName);
	stSs7SystemConfig.AutoTranslate = GetPrivateProfileInt (CONFIG_SECNAME_MONITOR,CONFIG_KEYNAME_CONFIGAUTOTRANSLATE, CONFIG_KEYVALUE_CONFIGAUTOTRANSLATEDEF, pFileName);
	
	//other
	stSs7SystemConfig.nDefaultTupRouterClientIpId = GetPrivateProfileInt (CONFIG_SECNAME_TUPROUTER, CONFIG_KEYNAME_DEFAULTTUPROUTERCLIENTIPID, CONFIG_KEYVALUE_DEFAULTTUPROUTERCLIENTIPIDDEF, pFileName);
	stSs7SystemConfig.nDefaultIsupRouterClientIpId = GetPrivateProfileInt (CONFIG_SECNAME_ISUPROUTER, CONFIG_KEYNAME_DEFAULTISUPROUTERCLIENTIPID, CONFIG_KEYVALUE_DEFAULTISUPROUTERCLIENTIPIDDEF, pFileName);
}

void SetDataToConfig(char *lpFileName)
{
	char cArrKeyValue[50], cArrKeyName[50];
	int nLen = 50, nI;
	WriteSection (lpFileName, CONFIG_SECNAME_SS7SYSTEMCONFIG);
	WriteKey (lpFileName, CONFIG_KEYNAME_OPC, stSs7SystemConfig.cArrOpc);
	WriteKey (lpFileName, CONFIG_KEYNAME_SERVERIP, stSs7SystemConfig.cArrServerIp);
	if (stSs7SystemConfig.cArrSecondServerIp[0] != '\0')
		WriteKey (lpFileName, CONFIG_KEYNAME_SECONDSERVERIP, stSs7SystemConfig.cArrSecondServerIp);
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nPort);
	WriteKey (lpFileName, CONFIG_KEYNAME_PORT, cArrKeyValue);
	WriteKey (lpFileName, CONFIG_KEYNAME_SPCODELEN, stSs7SystemConfig.cArrSpCodeLen);
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nSendSnt);
	WriteKey (lpFileName, CONFIG_KEYNAME_SENDSNT, cArrKeyValue);
	if (0 == stSs7SystemConfig.nConfigMtp3AsStp)
		WriteKey (lpFileName, CONFIG_KEYNAME_CONFIGMTP3ASSTP, "0");

	WriteSection (lpFileName, CONFIG_SECNAME_SS7CLIENTINFO);
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nMaxSs7Client);
	WriteKey (lpFileName, CONFIG_KEYNAME_MAXSS7CLIENT, cArrKeyValue);
	nI = 0;
	while (nI < stSs7SystemConfig.nMaxSs7Client)
	{
		snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_IP, nI);
		WriteKey (lpFileName, cArrKeyName, stSs7ClientInfo[nI].cArrIp);
		nI = nI + 1;
	}

	WriteSection (lpFileName, CONFIG_SECNAME_SS7PCMLINKINFO);
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nMaxSs7Pcm);
	WriteKey (lpFileName, CONFIG_KEYNAME_MAXSS7PCM, cArrKeyValue);
	nI = 0;
	while (nI < stSs7SystemConfig.nMaxSs7Pcm)
	{
		snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_SS7PCMLINK, nI);
		snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_SS7PCMLINK, stSs7PcmLinkInfo[nI].nIp, stSs7PcmLinkInfo[nI].nPcm);
		WriteKey (lpFileName, cArrKeyName, cArrKeyValue);
		nI = nI + 1;
	}

	WriteSection (lpFileName, CONFIG_SECNAME_LINKSETINFO);
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nMaxLinkSet);
	WriteKey (lpFileName, CONFIG_KEYNAME_MAXLINKSET, cArrKeyValue);
	nI = 0;
	while (nI < stSs7SystemConfig.nMaxLinkSet)
	{
		snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_LINKSET, nI);
		if (1 == stLinkSetInfo[nI].nPcmLinkCount && stLinkSetInfo[nI].bDefaultOpc)
			snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_LINKSET1, stLinkSetInfo[nI].nArrPcmLink[0]);
		else if (1 == stLinkSetInfo[nI].nPcmLinkCount && (!stLinkSetInfo[nI].bDefaultOpc))
			snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_LINKSET2, stLinkSetInfo[nI].nArrPcmLink[0], stLinkSetInfo[nI].cArrOpc);
		else if (2 == stLinkSetInfo[nI].nPcmLinkCount && stLinkSetInfo[nI].bDefaultOpc)
			snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_LINKSET3, stLinkSetInfo[nI].nArrPcmLink[0], stLinkSetInfo[nI].nArrPcmLink[1]);
		else if (2 == stLinkSetInfo[nI].nPcmLinkCount && (!stLinkSetInfo[nI].bDefaultOpc))
			snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_LINKSET4, stLinkSetInfo[nI].nArrPcmLink[0], stLinkSetInfo[nI].nArrPcmLink[1], stLinkSetInfo[nI].cArrOpc);
		WriteKey (lpFileName, cArrKeyName, cArrKeyValue);
		nI = nI + 1;
	}

	boolean bWriteUpDpc = FALSE;
	WriteSection (lpFileName, CONFIG_SECNAME_DPCINFO);
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nMaxDpc);
	WriteKey (lpFileName, CONFIG_KEYNAME_MAXDPC, cArrKeyValue);
	nI = 0;
	while (nI < stSs7SystemConfig.nMaxDpc)
	{
		if (0 != strcmp (stDpcInfo[nI].cArrStp, stDpcInfo[nI].cArrSp))
			bWriteUpDpc = TRUE;
		snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_DPC, stDpcInfo[nI].cArrSp, stDpcInfo[nI].nLinkGrp);
		snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_DPC, nI);
		WriteKey (lpFileName, cArrKeyName, cArrKeyValue);
		nI = nI + 1;
	}

	if (bWriteUpDpc)
	{
		WriteSection (lpFileName, CONFIG_SECNAME_UP_DPCINFO);
		snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nMaxUpDpc);
		WriteKey (lpFileName, CONFIG_KEYNAME_MAXUP_DPC, cArrKeyValue);
		nI = 0;
		while (nI < stSs7SystemConfig.nMaxUpDpc)
		{
			snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_UP_DPC, nI);
			snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_UP_DPC, stDpcInfo[nI].cArrStp, stDpcInfo[nI].nLinkGrp);
			WriteKey (lpFileName, cArrKeyName, cArrKeyValue);
			nI = nI + 1;
		}
	}

	if (stSs7SystemConfig.nMaxTupRouter > 0 || -1 != stSs7SystemConfig.nDefaultTupRouterClientIpId)
	{
		WriteSection (lpFileName, CONFIG_SECNAME_TUPROUTER);

		if (-1 != stSs7SystemConfig. nDefaultTupRouterClientIpId)
		{
			snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_DEFAULTTUPROUTERCLIENTIPID);
			snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig. nDefaultTupRouterClientIpId);
			WriteKey (lpFileName, cArrKeyName, cArrKeyValue);
		}

		nI = 0;
		while (nI < stSs7SystemConfig.nMaxTupRouter)
		{
			snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_UPDPC_CICPCM, stTupRouter[nI].nDpc, stTupRouter[nI].nCicPcm);
			snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_UPDPC_CICPCM, stTupRouter[nI].nIp, stTupRouter[nI].nPcm);
			WriteKey (lpFileName, cArrKeyName, cArrKeyValue);
			nI = nI + 1;
		}
	}

	if (stSs7SystemConfig.nMaxIsupRouter > 0 || -1 != stSs7SystemConfig.nDefaultIsupRouterClientIpId)
	{
		WriteSection (lpFileName, CONFIG_SECNAME_ISUPROUTER);

		if (-1 != stSs7SystemConfig. nDefaultIsupRouterClientIpId)
		{
			snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_DEFAULTISUPROUTERCLIENTIPID);
			snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig. nDefaultIsupRouterClientIpId);
			WriteKey (lpFileName, cArrKeyName, cArrKeyValue);
		}

		nI = 0;
		while (nI < stSs7SystemConfig.nMaxIsupRouter)
		{
			snprintf (cArrKeyName, nLen, CONFIG_KEYNAME_UPDPC_CICPCM, stIsupRouter[nI].nDpc, stIsupRouter[nI].nCicPcm);
			snprintf (cArrKeyValue, nLen, CONFIG_KEYVALUE_UPDPC_CICPCM, stIsupRouter[nI].nIp, stIsupRouter[nI].nPcm);
			WriteKey (lpFileName, cArrKeyName, cArrKeyValue);
			nI = nI + 1;
		}	
	}

	WriteSection (lpFileName, CONFIG_SECNAME_MONITOR);
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nConfigAsGateway);
	WriteKey (lpFileName, CONFIG_KEYNAME_CONFIGASGATEWAY, cArrKeyValue);
	
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.MSU);	
	WriteKey (lpFileName, CONFIG_KEYNAME_CONFIGMSU, cArrKeyValue);

	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.SNT);	
	WriteKey (lpFileName, CONFIG_KEYNAME_CONFIGSNT, cArrKeyValue);
	
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.SNM);	
	WriteKey (lpFileName, CONFIG_KEYNAME_CONFIGSNM, cArrKeyValue);
	
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.LinkStatus);	
	WriteKey (lpFileName, CONFIG_KEYNAME_CONFIGLINKSTATUS, cArrKeyValue);
	
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.AutoTranslate);	
	WriteKey (lpFileName, CONFIG_KEYNAME_CONFIGAUTOTRANSLATE, cArrKeyValue);
	
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nRcvMsuListMaxItem);
	WriteKey (lpFileName, CONFIG_KEYNAME_RCVMSULISTMAXITEM, cArrKeyValue);	
	snprintf (cArrKeyValue, nLen, "%d", stSs7SystemConfig.nTxMsuListMaxItem);
	WriteKey (lpFileName, CONFIG_KEYNAME_TXMSULISTMAXITEM, cArrKeyValue);
}

void SetDataToObject()
{
	SetTmpOpc();
	SetTmpServer1Ip();
	SetTmpServer2Ip();
	SetItemCodingStd();
	SetSelClient();
	SetSelLink();
	SetSelLinkGrp();

	SetSelDpc();
	SetSelCic();
	SetLblGateWay();
	SetLblSendSnt();
	SetLblLog();
	SetEntCic();
}

void SetDataValueDef()
{
	strcpy (stSs7SystemConfig.cArrOpc, CONFIG_KEYVALUE_OPCDEF);
	strcpy (stSs7SystemConfig.cArrServerIp, CONFIG_KEYVALUE_SERVER1IPDEF);
	strcpy (stSs7SystemConfig.cArrSecondServerIp, CONFIG_KEYVALUE_SECONDSERVERIPDEF);
	strcpy (stSs7SystemConfig.cArrSpCodeLen, CONFIG_KEYVALUE_SPCODELENDEF);
	stSs7SystemConfig.nPort = 5150;
	stSs7SystemConfig.nSendSnt = 0;
	stSs7SystemConfig.MSU=0;
	stSs7SystemConfig.SNT=0;
	stSs7SystemConfig.SNM=0;
	stSs7SystemConfig.LinkStatus=0;
	stSs7SystemConfig.AutoTranslate=1;
	
	
	stSs7SystemConfig.nConfigMtp3AsStp = 1;

	stSs7SystemConfig.nMaxSs7Client = 1;
	strcpy (stSs7ClientInfo[0].cArrIp, CONFIG_KEYVALUE_IPDEF);
	stSs7SystemConfig.nMaxSs7Pcm = 1;
	stSs7PcmLinkInfo[0].nIp = 0;
	stSs7PcmLinkInfo[0].nPcm = 0;

	stSs7SystemConfig.nMaxLinkSet = 1;
	stLinkSetInfo[0].nArrPcmLink[0] = 0;
	stLinkSetInfo[0].nPcmLinkCount = 1;
	stLinkSetInfo[0].bDefaultOpc = TRUE;
	stLinkSetInfo[0].cArrOpc[0] = '\0';

	stSs7SystemConfig.nMaxDpc = 1;
	stDpcInfo[0].nLinkGrp = 0;
	strcpy (stDpcInfo[0].cArrStp, "9.9.9");
	strcpy (stDpcInfo[0].cArrSp, "9.9.9");

	stSs7SystemConfig.nMaxTupRouter = 1;
	stSs7SystemConfig.nMaxIsupRouter = 0;
	stTupRouter[0].nDpc = 0;
	stTupRouter[0].nCicPcm = 0;
	stTupRouter[0].nIp = 0;
	stTupRouter[0].nPcm = 0;
	stSs7SystemConfig.nDefaultTupRouterClientIpId = -1;
	stSs7SystemConfig.nDefaultIsupRouterClientIpId = -1;

	stSs7SystemConfig.nConfigAsGateway = 0;
	stSs7SystemConfig.nRcvMsuListMaxItem = 50;
	stSs7SystemConfig.nTxMsuListMaxItem = 50;

	g_cArrFName[0] = '\0';
}

void SetObjectToData()
{
	char cArrTemp[MAX_IP_LEN];
	if (IsIPError (ptmpOpc->info, POINT_TWO))
	{
		g_pcArrEorMesg[0] = "<C>OPC is not configured correctly";
		g_pcArrEorMesg[1] = "<C>please try again!";
		setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
		bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnMain);
		setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
		ShowWin (WIN_EORMESG);
		return;
	}
	FormatNumToSimp(ptmpOpc->info, cArrTemp, POINT_TWO);
	strcpy (stSs7SystemConfig.cArrOpc, cArrTemp);

	if (IsIPError (ptmpServer1Ip->info, POINT_THREE))
	{
		g_pcArrEorMesg[0] = "<C>Server ip is not configured correctly";
		g_pcArrEorMesg[1] = "<C>please try again!";
		setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
		bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnMain);
		setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
		ShowWin (WIN_EORMESG);
		return;
	}
	FormatNumToSimp(ptmpServer1Ip->info, cArrTemp, POINT_THREE);
	strcpy (stSs7SystemConfig.cArrServerIp, cArrTemp);

	if (ptmpServer2Ip->info[0] != '\0' && IsIPError (ptmpServer2Ip->info, POINT_THREE))
	{
		g_pcArrEorMesg[0] = "<C>Second server ip is not configured correctly";
		g_pcArrEorMesg[1] = "<C>please try again!";
		setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
		bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnMain);
		setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
		ShowWin (WIN_EORMESG);
		return;
	}
	FormatNumToSimp(ptmpServer2Ip->info, cArrTemp, POINT_THREE);
	strcpy (stSs7SystemConfig.cArrSecondServerIp, cArrTemp);

	strcpy (stSs7SystemConfig.cArrSpCodeLen, arrCodingStd[pitemCodingStd->currentItem]);
	stSs7SystemConfig.nMaxSs7Client = pselClient->listSize;
	stSs7SystemConfig.nMaxSs7Pcm = pselLink->listSize;
	stSs7SystemConfig.nMaxLinkSet = pselLinkGrp->listSize;
	stSs7SystemConfig.nMaxDpc = pselDpc->listSize;
	stSs7SystemConfig.nMaxUpDpc = pselDpc->listSize;

	if (TAB_TUPCIC == g_nCurrentTab)
	{
		stSs7SystemConfig.nDefaultTupRouterClientIpId = atoi (pentCic->info);
	}
	else if (TAB_ISUPCIC == g_nCurrentTab)
	{
		stSs7SystemConfig.nDefaultIsupRouterClientIpId = atoi (pentCic->info);
	}
}

int ExitSys()
{
	DestroyObject (vTEMPLATE, ptmpOpc);
	DestroyObject (vTEMPLATE, ptmpServer1Ip);
	DestroyObject (vTEMPLATE, ptmpServer2Ip);
	DestroyObject (vLABEL, plblBasic);
	DestroyObject (vITEMLIST, pitemCodingStd);

	DestroyObject (vLABEL, plblEorMesgCon);
	DestroyObject (vLABEL, plblEorMesg);
	DestroyObject (vBUTTONBOX, pbtnEorMesg);
	destroyCDKScreen (pscrEorMesg);
	delwin (pswinEorMesg);
		
	DestroyObject (vLABEL, plblSuccMesgCon);
	DestroyObject (vLABEL, plblSuccMesg);
	DestroyObject (vBUTTONBOX, pbtnSuccMesg);
	destroyCDKScreen (pscrSuccMesg);
	delwin (pswinSuccMesg);

	DestroyObject (vLABEL, plblClient);
	DestroyObject (vLABEL, plblClientSub);
	DestroyObject (vTEMPLATE, ptmpClientIPSub);
	DestroyObject (vSELECTION, pselClient);
	DestroyObject (vBUTTONBOX, pbtnClient);
	DestroyObject (vBUTTONBOX, pbtnClientSub);
	destroyCDKScreen (pscrClientSub);
	delwin (pswinClient);

	DestroyObject (vSELECTION, pselLink);
	DestroyObject (vBUTTONBOX, pbtnLink);
	DestroyObject (vBUTTONBOX, pbtnLinkSub);
	DestroyObject (vLABEL, plblLinkSub);
	DestroyObject (vLABEL, plblLink);
	DestroyObject (vTEMPLATE, ptmpLinkSubClt);
	DestroyObject (vTEMPLATE, ptmpLinkSubPcm);
	destroyCDKScreen (pscrLinkSub);
	delwin (pswinLink);

	DestroyObject (vLABEL, plblLinkGrp);
	DestroyObject (vLABEL, plblLinkGrpSub);
	DestroyObject (vLABEL, plblLinkGrpSubDbl);
	DestroyObject (vLABEL, plblLinkGrpSubDef);
	DestroyObject (vSELECTION, pselLinkGrp);
	DestroyObject (vBUTTONBOX, pbtnLinkGrp);
	DestroyObject (vBUTTONBOX, pbtnLinkGrpSub);
	DestroyObject (vBUTTONBOX, pbtnLinkGrpSubDbl);
	DestroyObject (vBUTTONBOX, pbtnLinkGrpSubDef);
	DestroyObject (vTEMPLATE, ptmpLinkGrpSubLink1);
	DestroyObject (vTEMPLATE, ptmpLinkGrpSubLink2 );
	DestroyObject (vTEMPLATE, ptmpLinkGrpSubOpc);
	destroyCDKScreen (pscrLinkGrpSub);
	delwin (pswinLinkGrp);

	DestroyObject (vLABEL, plblDPC);
	DestroyObject (vLABEL, plblDpcSub);
	DestroyObject (vLABEL, plblDpcSubDir);
	DestroyObject (vLABEL, plblDpcSubPre);
	DestroyObject (vTEMPLATE, ptmpDpcSubStp);
	DestroyObject (vTEMPLATE, ptmpDpcSubSp);
	DestroyObject (vTEMPLATE, ptmpDpcSubLinkGrp);
	DestroyObject (vSELECTION, pselDpc);
	DestroyObject (vBUTTONBOX, pbtnDpc);
	DestroyObject (vBUTTONBOX, pbtnDpcSubDir);
	DestroyObject (vBUTTONBOX, pbtnDpcSubPre);
	DestroyObject (vBUTTONBOX, pbtnDpcSub);
	destroyCDKScreen (pscrDpcSub);
	delwin (pswinDpc);

	DestroyObject (vENTRY, pentCic);
	DestroyObject (vLABEL, plblCIC);
	DestroyObject (vLABEL, plblCicSub);
	DestroyObject (vLABEL, plblCicSubCic);
	DestroyObject (vLABEL, plblCicSubCor);
	DestroyObject (vSELECTION, pselCic);
	DestroyObject (vBUTTONBOX, pbtnCic);
	DestroyObject (vBUTTONBOX, pbtnCicTab);
	DestroyObject (vBUTTONBOX, pbtnCicSub);
	DestroyObject (vTEMPLATE, ptmpCicSubDpc);
	DestroyObject (vTEMPLATE, ptmpCicSubCicPcm);
	DestroyObject (vTEMPLATE, ptmpCicSubIp);
	DestroyObject (vTEMPLATE, ptmpCicSubPcm);
	DestroyObject (vTEMPLATE, ptmpCicSubCicPcmNum);
	destroyCDKScreen (pscrCicSub);
	delwin (pswinCic);

	DestroyObject (vLABEL, plblFileOpen);
	DestroyObject (vLABEL, plblFileSave);
	DestroyObject (vLABEL, plblFileSaveAs);
	DestroyObject (vSELECTION, pselFile);
	DestroyObject (vENTRY, pentFile);
	DestroyObject (vBUTTONBOX, pbtnFile);
	destroyCDKScreen (pscrFile);
	delwin (pswinFile);

	DestroyObject (vLABEL, plblAdv);
	DestroyObject (vLABEL, plblGateWay);
	DestroyObject (vLABEL, plblSendSnt);
	DestroyObject (vBUTTONBOX, pbtnGateWay);
	DestroyObject (vBUTTONBOX, pbtnSendSnt);
	/*start***added by tlg for Q5313-40**2012.2.14**/ 	
	DestroyObject (vLABEL,plblMSU);
	DestroyObject (vLABEL,plblSNM);
	DestroyObject (vLABEL,plblLinkStatus);
	DestroyObject (vLABEL,plblAutoTranslate);
	DestroyObject (vLABEL,plblSNT);
	 
	DestroyObject (vBUTTONBOX, pbtnMSU);
	DestroyObject (vBUTTONBOX, pbtnSNT);
	DestroyObject (vBUTTONBOX, pbtnSNM);
	DestroyObject (vBUTTONBOX, pbtnAutoTranslate);
	DestroyObject (vBUTTONBOX, pbtnLinkStatus);
	/**end***added by tlg for Q5313-40**2012.2.14****/	
	DestroyObject (vBUTTONBOX, pbtnMain);
	destroyCDKScreen (pscrMain);
	delwin (pwinMain);
	
	free (g_ppcDirList);

	endCDK ();
	exit (0);
}

void DestroyObject(EObjectType cdkType, void *object)
{
	if (NULL == object)
		return;
	if (vTEMPLATE == cdkType)
	{
		CDKTEMPLATE *ptmpObject = (CDKTEMPLATE *)object;
		destroyCDKTemplate (ptmpObject);
	}
	else if (vSELECTION == cdkType)
	{
		CDKSELECTION *pselObject = (CDKSELECTION *)object;
		destroyCDKSelection (pselObject);
	}
	else if (vITEMLIST == cdkType)
	{
		CDKITEMLIST *pitemObject = (CDKITEMLIST *)object;
		destroyCDKItemlist (pitemObject);
	}
	else if (vLABEL == cdkType)
	{
		CDKLABEL *plblObject = (CDKLABEL *)object;
		destroyCDKLabel (plblObject);
	}
	else if (vENTRY == cdkType)
	{
		CDKENTRY *pentObject = (CDKENTRY *)object;
		destroyCDKEntry (pentObject);
	}
	else if (vBUTTONBOX == cdkType)
	{
		CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
		destroyCDKButtonbox (pbtnObject);
	}
//	else if (vSWINDOW == cdkType)
//	{
//		CDKSWINDOW *pwinObject = (CDKSWINDOW *)object;
//		destroyCDKSwindow (pwinObject);
//	}
}

void PreProcessObject()
{
	setCDKButtonboxPreProcess (pbtnClient, PreProBtnClient, NULL);
	setCDKButtonboxPreProcess (pbtnLink, PreProBtnLink, NULL);
	setCDKButtonboxPreProcess (pbtnLinkGrp, PreProBtnLinkGrp, NULL);

	setCDKButtonboxPreProcess (pbtnClientSub, PreProBtnClientSub, NULL);

	setCDKButtonboxPreProcess (pbtnLinkSub, PreProBtnLinkSub, NULL);
	setCDKButtonboxPreProcess (pbtnLinkGrpSub, PreProBtnLinkGrpSub, NULL);
	setCDKButtonboxPreProcess (pbtnLinkGrpSubDbl, PreProBtnLinkGrpSubDbl, NULL);
	setCDKButtonboxPreProcess (pbtnLinkGrpSubDef, PreProBtnLinkGrpSubDef, NULL);

	setCDKButtonboxPreProcess (pbtnDpc, PreProBtnDPC, NULL);
	setCDKButtonboxPreProcess (pbtnDpcSub, PreProBtnDpcSub, NULL);
	setCDKButtonboxPreProcess (pbtnDpcSubDir, PreProBtnDpcSubDir, NULL);
	setCDKButtonboxPreProcess (pbtnDpcSubPre, PreProBtnDpcSubPre, NULL);
	setCDKTemplatePreProcess (ptmpDpcSubStp, PreProTmpDpcSubStp, NULL);
	setCDKTemplatePreProcess (ptmpDpcSubLinkGrp, PreProTmpDpcSubLinkGrp, NULL);

	setCDKButtonboxPreProcess (pbtnCicTab, PreProBtnCicTab, NULL);
	setCDKButtonboxPreProcess (pbtnCicSub, PreProBtnCicSub, NULL);
	setCDKButtonboxPreProcess (pbtnCic, PreProBtnCic, NULL);

	setCDKButtonboxPreProcess (pbtnGateWay, PreProBtnNetStart, NULL);
	setCDKButtonboxPreProcess (pbtnSendSnt, PreProBtnSendTest, NULL);
	setCDKButtonboxPreProcess (pbtnMSU, PreProBtnMSU, NULL);
	setCDKButtonboxPreProcess (pbtnSNT, PreProBtnSNT, NULL);
	setCDKButtonboxPreProcess (pbtnSNM, PreProBtnSNM, NULL);
	setCDKButtonboxPreProcess (pbtnLinkStatus, PreProBtnLinkStatus, NULL);
	setCDKButtonboxPreProcess (pbtnAutoTranslate, PreProBtnAutoTranslate, NULL);

	setCDKButtonboxPreProcess (pbtnMain, PreProBtnMain, NULL);

	setCDKButtonboxPreProcess (pbtnFile, PreProBtnFile, NULL);
}

void BindObject()
{
	

	bindCDKObject (vTEMPLATE, ptmpServer1Ip, KEY_TAB, FocusToTmp, ptmpServer2Ip);
	bindCDKObject (vTEMPLATE, ptmpServer1Ip, KEY_RIGHT, FocusToTmp, ptmpServer2Ip);
	bindCDKObject (vTEMPLATE, ptmpServer1Ip, KEY_LEFT, FocusToTmp, ptmpOpc);
	bindCDKObject (vTEMPLATE, ptmpServer2Ip, KEY_TAB, FocusToItem, pitemCodingStd);
	bindCDKObject (vTEMPLATE, ptmpServer2Ip, KEY_RIGHT, FocusToItem, pitemCodingStd);
	bindCDKObject (vTEMPLATE, ptmpServer2Ip, KEY_LEFT, FocusToTmp, ptmpServer1Ip);
	bindCDKObject (vITEMLIST, pitemCodingStd, KEY_TAB, FocusToSel, pselClient);
	bindCDKObject (vITEMLIST, pitemCodingStd, KEY_RIGHT, FocusToSel, pselClient);
	bindCDKObject (vITEMLIST, pitemCodingStd, KEY_LEFT, FocusToTmp, ptmpServer2Ip);

	//basic config
	bindCDKObject (vTEMPLATE, ptmpOpc, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpOpc, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpOpc, KEY_TAB, FocusToTmp, ptmpServer1Ip);
	bindCDKObject (vTEMPLATE, ptmpOpc, KEY_RIGHT, FocusToTmp, ptmpServer1Ip);
	bindCDKObject (vTEMPLATE, ptmpOpc, KEY_LEFT, FocusToBtn, pbtnMain);
	bindCDKObject (vTEMPLATE, ptmpServer1Ip, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpServer1Ip, KEY_ESC, ForbidResponse, NULL);	
	bindCDKObject (vTEMPLATE, ptmpServer2Ip, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpServer2Ip, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vITEMLIST, pitemCodingStd, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vITEMLIST, pitemCodingStd, KEY_ESC, ForbidResponse, NULL);
	//client config
	bindCDKObject (vSELECTION, pselClient, KEY_TAB, FocusToBtn, pbtnClient);
	bindCDKObject (vSELECTION, pselClient, KEY_RIGHT, FocusToBtn, pbtnClient);
	bindCDKObject (vSELECTION, pselClient, KEY_LEFT, FocusToItem, pitemCodingStd);
	bindCDKObject (vSELECTION, pselClient, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vSELECTION, pselClient, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnClient, KEY_RETURN, ProcessClient, NULL);
	bindCDKObject (vBUTTONBOX, pbtnClient, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnClientSub, KEY_RETURN, ProcessClientSub, NULL);
	bindCDKObject (vBUTTONBOX, pbtnClientSub, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpClientIPSub, KEY_LEFT, FocusToBtn, pbtnClientSub);
	bindCDKObject (vTEMPLATE, ptmpClientIPSub, KEY_RIGHT, FocusToBtn, pbtnClientSub);
	bindCDKObject (vTEMPLATE, ptmpClientIPSub, KEY_TAB, FocusToBtn, pbtnClientSub);
	bindCDKObject (vTEMPLATE, ptmpClientIPSub, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpClientIPSub, KEY_RETURN, ForbidResponse, NULL);
	//link config
	bindCDKObject (vSELECTION, pselLink, KEY_TAB, FocusToBtn, pbtnLink);
	bindCDKObject (vSELECTION, pselLink, KEY_RIGHT, FocusToBtn, pbtnLink);
	bindCDKObject (vSELECTION, pselLink, KEY_LEFT, FocusToBtn, pbtnClient);
	bindCDKObject (vSELECTION, pselLink, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vSELECTION, pselLink, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLink, KEY_RETURN, ProcessLink, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLink, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkSub, KEY_RETURN, ProcessLinkSub, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkSub, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkSubClt, KEY_LEFT, FocusToBtn, pbtnLinkSub);
	bindCDKObject (vTEMPLATE, ptmpLinkSubClt, KEY_RIGHT, FocusToTmp, ptmpLinkSubPcm);
	bindCDKObject (vTEMPLATE, ptmpLinkSubClt, KEY_TAB, FocusToTmp, ptmpLinkSubPcm);
	bindCDKObject (vTEMPLATE, ptmpLinkSubClt, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkSubClt, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkSubPcm, KEY_LEFT, FocusToTmp, ptmpLinkSubClt);
	bindCDKObject (vTEMPLATE, ptmpLinkSubPcm, KEY_RIGHT, FocusToBtn, pbtnLinkSub);
	bindCDKObject (vTEMPLATE, ptmpLinkSubPcm, KEY_TAB, FocusToBtn, pbtnLinkSub);
	bindCDKObject (vTEMPLATE, ptmpLinkSubPcm, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkSubPcm, KEY_RETURN, ForbidResponse, NULL);
	//link group config
	bindCDKObject (vSELECTION, pselLinkGrp, KEY_TAB, FocusToBtn, pbtnLinkGrp);
	bindCDKObject (vSELECTION, pselLinkGrp, KEY_RIGHT, FocusToBtn, pbtnLinkGrp);
	bindCDKObject (vSELECTION, pselLinkGrp, KEY_LEFT, FocusToBtn, pbtnLink);
	bindCDKObject (vSELECTION, pselLinkGrp, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vSELECTION, pselLinkGrp, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkGrp, KEY_RETURN, ProcessLinkGrp, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkGrp, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkGrpSub, KEY_RETURN, ProcessLinkGrpSub, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkGrpSub, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkGrpSubDbl, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkGrpSubDbl, KEY_RETURN, ProcessTick, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkGrpSubDef, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkGrpSubDef, KEY_RETURN, ProcessTick, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink1, KEY_LEFT, FocusToBtn, pbtnLinkGrpSub);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink1, KEY_RIGHT, FocusToTmp, ptmpLinkGrpSubLink2);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink1, KEY_TAB, FocusToTmp, ptmpLinkGrpSubLink2);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink1, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink1, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink2, KEY_LEFT, FocusToTmp, ptmpLinkGrpSubLink1);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink2, KEY_RIGHT, FocusToBtn, pbtnLinkGrpSubDbl);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink2, KEY_TAB, FocusToBtn, pbtnLinkGrpSubDbl);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink2, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubLink2, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubOpc, KEY_LEFT, FocusToBtn, pbtnLinkGrpSubDbl);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubOpc, KEY_RIGHT, FocusToBtn, pbtnLinkGrpSubDef);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubOpc, KEY_TAB, FocusToBtn, pbtnLinkGrpSubDef);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubOpc, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpLinkGrpSubOpc, KEY_RETURN, ForbidResponse, NULL);
	//DPC
	bindCDKObject (vSELECTION, pselDpc, KEY_TAB, FocusToBtn, pbtnDpc);
	bindCDKObject (vSELECTION, pselDpc, KEY_RIGHT, FocusToBtn, pbtnDpc);
	bindCDKObject (vSELECTION, pselDpc, KEY_LEFT, FocusToBtn, pbtnLinkGrp);
	bindCDKObject (vSELECTION, pselDpc, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vSELECTION, pselDpc, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnDpc, KEY_RETURN, ProcessDpc, NULL);
	bindCDKObject (vBUTTONBOX, pbtnDpc, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnDpcSub, KEY_RETURN, ProcessDpcSub, NULL);
	bindCDKObject (vBUTTONBOX, pbtnDpcSub, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnDpcSubDir, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnDpcSubDir, KEY_RETURN, ProcessTick, NULL);
	bindCDKObject (vBUTTONBOX, pbtnDpcSubPre, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnDpcSubPre, KEY_RETURN, ProcessTick, NULL);
	bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_LEFT, FocusToBtn, pbtnDpcSubPre);
	bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_RIGHT, FocusToTmp, ptmpDpcSubSp);
	bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_TAB, FocusToTmp, ptmpDpcSubSp);
	bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpDpcSubSp, KEY_LEFT, FocusToTmp, ptmpDpcSubStp);
	bindCDKObject (vTEMPLATE, ptmpDpcSubSp, KEY_RIGHT, FocusToTmp, ptmpDpcSubLinkGrp);
	bindCDKObject (vTEMPLATE, ptmpDpcSubSp, KEY_TAB, FocusToTmp, ptmpDpcSubLinkGrp);
	bindCDKObject (vTEMPLATE, ptmpDpcSubSp, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpDpcSubSp, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_LEFT, FocusToTmp, ptmpDpcSubSp);
	bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_RIGHT, FocusToBtn, pbtnDpcSub);
	bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_TAB, FocusToBtn, pbtnDpcSub);
	bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_RETURN, ForbidResponse, NULL);
	//CIC
	bindCDKObject (vBUTTONBOX, pbtnCicTab, KEY_RETURN, ProcessCicTab, NULL);
	bindCDKObject (vBUTTONBOX, pbtnCicTab, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnCic, KEY_RETURN, ProcessCic, NULL);
	bindCDKObject (vBUTTONBOX, pbtnCic, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnCicSub, KEY_RETURN, ProcessCicSub, NULL);
	bindCDKObject (vBUTTONBOX, pbtnCicSub, KEY_ESC, ForbidResponse, NULL);

	bindCDKObject (vSELECTION, pselCic, KEY_TAB, FocusToBtn, pbtnCic);
	bindCDKObject (vSELECTION, pselCic, KEY_RIGHT, FocusToBtn, pbtnCic);
	bindCDKObject (vSELECTION, pselCic, KEY_LEFT, FocusToBtn, pbtnCicTab);
	bindCDKObject (vSELECTION, pselCic, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vSELECTION, pselCic, KEY_RETURN, ForbidResponse, NULL);

	bindCDKObject (vENTRY, pentCic, KEY_TAB, FocusToBtn, pbtnGateWay);
	bindCDKObject (vENTRY, pentCic, KEY_RIGHT, FocusToBtn, pbtnGateWay);
	bindCDKObject (vENTRY, pentCic, KEY_LEFT, FocusToBtn, pbtnCic);
	bindCDKObject (vENTRY, pentCic, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vENTRY, pentCic, KEY_RETURN, ForbidResponse, NULL);

	bindCDKObject (vTEMPLATE, ptmpCicSubDpc, KEY_LEFT, FocusToBtn, pbtnCicSub);
	bindCDKObject (vTEMPLATE, ptmpCicSubDpc, KEY_RIGHT, FocusToTmp, ptmpCicSubCicPcm);
	bindCDKObject (vTEMPLATE, ptmpCicSubDpc, KEY_TAB, FocusToTmp, ptmpCicSubCicPcm);
	bindCDKObject (vTEMPLATE, ptmpCicSubDpc, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubDpc, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcm, KEY_LEFT, FocusToTmp, ptmpCicSubDpc);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcm, KEY_RIGHT, FocusToTmp, ptmpCicSubIp);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcm, KEY_TAB, FocusToTmp, ptmpCicSubIp);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcm, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcm, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubIp, KEY_LEFT, FocusToTmp, ptmpCicSubCicPcm);
	bindCDKObject (vTEMPLATE, ptmpCicSubIp, KEY_RIGHT, FocusToTmp, ptmpCicSubPcm);
	bindCDKObject (vTEMPLATE, ptmpCicSubIp, KEY_TAB, FocusToTmp, ptmpCicSubPcm);
	bindCDKObject (vTEMPLATE, ptmpCicSubIp, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubIp, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_LEFT, FocusToTmp, ptmpCicSubIp);
	bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_RIGHT, FocusToTmp, ptmpCicSubCicPcmNum);
	bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_TAB, FocusToTmp, ptmpCicSubCicPcmNum);
	bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcmNum, KEY_LEFT, FocusToTmp, ptmpCicSubPcm);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcmNum, KEY_RIGHT, FocusToBtn, pbtnCicSub);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcmNum, KEY_TAB, FocusToBtn, pbtnCicSub);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcmNum, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vTEMPLATE, ptmpCicSubCicPcmNum, KEY_RETURN, ForbidResponse, NULL);

	//advanced
	bindCDKObject (vBUTTONBOX, pbtnGateWay, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnGateWay, KEY_RETURN, ProcessTick, NULL);
	bindCDKObject (vBUTTONBOX, pbtnSendSnt, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnSendSnt, KEY_RETURN, ProcessTick, NULL);	
	/***********start***added by tlg for Q5313-40**2012.2.14**************/ 	
	bindCDKObject (vBUTTONBOX, pbtnMSU, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnMSU, KEY_RETURN, ProcessTick, NULL);
	bindCDKObject (vBUTTONBOX, pbtnSNT, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnSNT, KEY_RETURN, ProcessTick, NULL);
	bindCDKObject (vBUTTONBOX, pbtnSNM, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnSNM, KEY_RETURN, ProcessTick, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkStatus, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnLinkStatus, KEY_RETURN, ProcessTick, NULL);	
	bindCDKObject (vBUTTONBOX, pbtnAutoTranslate, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnAutoTranslate, KEY_RETURN, ProcessTick, NULL);	
	/***********end***added by tlg for Q5313-40**2012.2.14**************/ 	
	//main
	bindCDKObject (vTEMPLATE, ptmpOpc, KEY_LEFT, FocusToBtn, pbtnMain);

	//error message
	bindCDKObject (vBUTTONBOX, pbtnMain, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnMain, KEY_RETURN, ProcessMain, NULL);

	//success message
	bindCDKObject (vBUTTONBOX, pbtnSuccMesg, KEY_RETURN, ProcessSuccMesg, NULL);

	//file select
	bindCDKObject (vSELECTION, pselFile, KEY_LEFT, FocusToBtn, pbtnFile);
	bindCDKObject (vSELECTION, pselFile, KEY_RIGHT, FocusToEnt, pentFile);
	bindCDKObject (vSELECTION, pselFile, KEY_TAB, FocusToEnt, pentFile);
	bindCDKObject (vSELECTION, pselFile, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vSELECTION, pselFile, KEY_RETURN, ProcessFileSel, NULL);
	bindCDKObject (vENTRY, pentFile, KEY_LEFT, FocusToSel, pselFile);
	bindCDKObject (vENTRY, pentFile, KEY_TAB, FocusToBtn, pbtnFile);
	bindCDKObject (vENTRY, pentFile, KEY_RIGHT, FocusToBtn, pbtnFile);
	bindCDKObject (vENTRY, pentFile, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vENTRY, pentFile, KEY_RETURN, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnFile, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnFile, KEY_RETURN, ProcessFile, NULL);
}

void PostProcessObject()
{
	setCDKTemplatePostProcess (ptmpCicSubCicPcm, PostProTmpCicSubCicPcm, &bAcitveCicSubCicPcm);
	setCDKEntryPostProcess (pentCic, PostProEntCic, NULL);
}

void PreProBtnClient(EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vSELECTION, pselLink, vSELECTION, pselClient, input);
}

void PreProBtnLink(EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vSELECTION, pselLinkGrp, vSELECTION, pselLink, input);
}

void PreProBtnLinkGrp(EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vSELECTION, pselDpc, vSELECTION, pselLinkGrp, input);
}

void PreProBtnClientSub (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vTEMPLATE, ptmpClientIPSub, vTEMPLATE, ptmpClientIPSub, input);
}

void PreProBtnLinkSub (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vTEMPLATE, ptmpLinkSubClt, vTEMPLATE, ptmpLinkSubPcm, input);
}

void PreProBtnLinkGrpSub (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vTEMPLATE, ptmpLinkGrpSubLink1, vBUTTONBOX, pbtnLinkGrpSubDef, input);
}

void PreProBtnLinkGrpSubDbl (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vTEMPLATE, ptmpLinkGrpSubOpc, vTEMPLATE, ptmpLinkGrpSubLink2, input);
}

void PreProBtnLinkGrpSubDef (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vBUTTONBOX, pbtnLinkGrpSub, vTEMPLATE, ptmpLinkGrpSubOpc, input);
}

void PreProBtnDPC(EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vBUTTONBOX, pbtnCicTab, vSELECTION, pselDpc, input);
}

void PreProBtnDpcSub (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vBUTTONBOX, pbtnDpcSubDir, vTEMPLATE, ptmpDpcSubLinkGrp, input);
}

void PreProBtnDpcSubDir (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vBUTTONBOX, pbtnDpcSubPre, vBUTTONBOX, pbtnDpcSub, input);
}

void PreProBtnDpcSubPre (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vTEMPLATE, ptmpDpcSubStp, vBUTTONBOX, pbtnDpcSubDir, input);
}

void PreProBtnCic (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vENTRY, pentCic, vSELECTION, pselCic, input);
}

void PreProBtnCicSub (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vTEMPLATE, ptmpCicSubDpc, vTEMPLATE, ptmpCicSubCicPcmNum, input);
}

void PreProBtnCicSub1 (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vTEMPLATE, ptmpCicSubDpc, vTEMPLATE, ptmpCicSubPcm, input);
}

void PreProBtnCicTab (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;

	if ((KEY_TAB == input || KEY_RIGHT == input) && pbtnObject->currentButton == pbtnObject->buttonCount - 1)
	{
		setCDKButtonboxCurrentButton (pbtnObject, g_nCurrentTab);
		eraseCDKButtonbox (pbtnObject);
		drawCDKButtonboxButtons (pbtnObject);
		activateCDKSelection (pselCic, NULL); 		
	}
	else if (KEY_LEFT == input && 0 == pbtnObject->currentButton)
	{
		setCDKButtonboxCurrentButton (pbtnObject, g_nCurrentTab);
		eraseCDKButtonbox (pbtnObject);
		drawCDKButtonboxButtons (pbtnObject);
		setCDKButtonboxCurrentButton (pbtnDpc, getCDKButtonboxButtonCount (pbtnDpc) - 1);
		setCDKButtonboxHighlight (pbtnDpc, A_REVERSE);
		activateCDKButtonbox (pbtnDpc, NULL);
	}
}

void PreProBtnNetStart (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vBUTTONBOX, pbtnSendSnt, vENTRY, pentCic, input);
}

void PreProBtnSendTest (EObjectType cdkType, void *object, void *clientData, chtype input)
{
//	PreProBtnObject (object, vBUTTONBOX, pbtnMain, vBUTTONBOX, pbtnGateWay, input);
	PreProBtnObject (object, vBUTTONBOX, pbtnMSU, vBUTTONBOX, pbtnGateWay, input);
}


void PreProBtnMSU (EObjectType cdkType, void *object, void *clientData, chtype input)
{

	PreProBtnObject (object, vBUTTONBOX, pbtnSNT, vBUTTONBOX, pbtnSendSnt, input);
}


void PreProBtnSNT (EObjectType cdkType, void *object, void *clientData, chtype input)
{

	PreProBtnObject (object, vBUTTONBOX, pbtnSNM, vBUTTONBOX,pbtnMSU, input);
}

void PreProBtnSNM (EObjectType cdkType, void *object, void *clientData, chtype input)
{

	PreProBtnObject (object, vBUTTONBOX, pbtnAutoTranslate, vBUTTONBOX, pbtnSNT, input);
}

void PreProBtnAutoTranslate (EObjectType cdkType, void *object, void *clientData, chtype input)
{

	PreProBtnObject (object, vBUTTONBOX, pbtnLinkStatus, vBUTTONBOX, pbtnSNM, input);
}

void PreProBtnLinkStatus (EObjectType cdkType, void *object, void *clientData, chtype input)
{

	PreProBtnObject (object, vBUTTONBOX, pbtnMain, vBUTTONBOX, pbtnAutoTranslate, input);
}



void PreProBtnMain (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vTEMPLATE, ptmpOpc, vBUTTONBOX, pbtnLinkStatus, input);
}

void PreProBtnFile (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	PreProBtnObject (object, vSELECTION, pselFile, vENTRY, pentFile, input);
}

void PreProBtnObject(void *object, EObjectType cdkType1, void *object1, EObjectType cdkType2, void *object2, chtype input)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if ((KEY_TAB == input || KEY_RIGHT == input) && pbtnObject->currentButton == pbtnObject->buttonCount - 1)
	{
		setCDKButtonboxHighlight (pbtnObject, A_NORMAL);
		setCDKButtonboxCurrentButton(pbtnObject, 0);
		eraseCDKButtonbox (pbtnObject);
		drawCDKButtonboxButtons (pbtnObject);
		if (cdkType1 == vTEMPLATE)
			activateCDKTemplate ((CDKTEMPLATE *)object1, NULL);
		else if (cdkType1 == vSELECTION)
			activateCDKSelection ((CDKSELECTION *)object1, NULL); 
		else if (cdkType1 == vBUTTONBOX)
		{
			setCDKButtonboxHighlight ((CDKBUTTONBOX *)object1, A_REVERSE);
			activateCDKButtonbox ((CDKBUTTONBOX *)object1, NULL);
		}
		else if (cdkType1 == vENTRY)
			activateCDKEntry ((CDKENTRY *)object1, NULL);		
	}
	else if (KEY_LEFT == input && 0 == pbtnObject->currentButton)
	{
		setCDKButtonboxHighlight (pbtnObject, A_NORMAL);
		setCDKButtonboxCurrentButton(pbtnObject, 0);
		eraseCDKButtonbox (pbtnObject);
		drawCDKButtonboxButtons (pbtnObject);
		if (cdkType2 == vSELECTION)
			activateCDKSelection ((CDKSELECTION *)object2, NULL);
		else if (cdkType2 == vTEMPLATE)
			activateCDKTemplate ((CDKTEMPLATE *)object2, NULL);
		else if (cdkType2 == vBUTTONBOX)
		{
			setCDKButtonboxCurrentButton ((CDKBUTTONBOX *)object2, getCDKButtonboxButtonCount ((CDKBUTTONBOX *)object2) - 1);
			setCDKButtonboxHighlight ((CDKBUTTONBOX *)object2, A_REVERSE);
			activateCDKButtonbox ((CDKBUTTONBOX *)object2, NULL);
		}
		else if (cdkType2 == vENTRY)
			activateCDKEntry ((CDKENTRY *)object2, NULL);
	}
	else if (KEY_RETURN == input)
	{
		bindCDKObject (vTEMPLATE, pbtnClient, KEY_RETURN, ForbidResponse, NULL);
		return;
	}
	else
	{
		unbindCDKObject (vBUTTONBOX, pbtnObject, KEY_TAB);
		//unbindCDKObject (vBUTTONBOX, pbtnObject, KEY_RIGHT);
		//unbindCDKObject (vBUTTONBOX, pbtnObject, KEY_LEFT);
	}
}

void PreProTmpDpcSubStp (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	CDKTEMPLATE *ptmpObject = (CDKTEMPLATE *)object;
	if (KEY_TAB == input || KEY_RIGHT == input)
	{
		if (TICK_SELECTED == nDpcSubDir || TICK_UNSELECTED == nDpcSubPre)
		{
			bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_RIGHT, FocusToTmp, ptmpDpcSubLinkGrp);
			bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_TAB, FocusToTmp, ptmpDpcSubLinkGrp);
		}
		else
		{
			bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_RIGHT, FocusToTmp, ptmpDpcSubSp);
			bindCDKObject (vTEMPLATE, ptmpDpcSubStp, KEY_TAB, FocusToTmp, ptmpDpcSubSp);
		}	
	}
}

void PreProTmpDpcSubLinkGrp (EObjectType cdkType, void *object, void *clientData, chtype input)
{
	if (KEY_LEFT == input)
	{
		if (TICK_SELECTED == nDpcSubDir || TICK_UNSELECTED == nDpcSubPre)
		{
			bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_LEFT, FocusToTmp, ptmpDpcSubStp);
		}
		else
		{
			bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_LEFT, FocusToTmp, ptmpDpcSubSp);
		}		
	}
	bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_RIGHT, FocusToBtn, pbtnDpcSub);
	bindCDKObject (vTEMPLATE, ptmpDpcSubLinkGrp, KEY_TAB, FocusToBtn, pbtnDpcSub);
}

void PostProTmpCicSubCicPcm(EObjectType cdkType, void *object, void *clientData, chtype input)
{
	boolean *pbActive = (boolean *)clientData;
	int nCicPcm;
	if (GetTmpValueToInt (ptmpCicSubCicPcm->info, &nCicPcm))	
		SetlblCicSubCic (nCicPcm);
	if (pbActive == NULL || pbActive == '\0')
		return;
	if (*pbActive)
		activateCDKTemplate (ptmpCicSubCicPcm, NULL); 
}

void PostProEntCic(EObjectType cdkType, void *object, void *clientData, chtype input)
{
	char *pch = pentCic->info;
	if ('-' == *pch)
		pch = pch + 1;
	while (*pch != '\0')
	{
		if (*pch < '0' || *pch >'9')
			break;
		pch = pch + 1;
	}
	if (*pch != '\0')
	{
		g_pcArrEorMesg[0] = "<C>You should enter an integer";
		g_pcArrEorMesg[1] = "<C>please try again!";
		setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
		bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pentCic);
		setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
		ShowWin (WIN_EORMESG);
	}
	else
	{
		int nIp = atoi (pentCic->info);
		if (nIp < -1 || nIp > 100)
		{
			g_pcArrEorMesg[0] = "<C>Please enter an integer";
			g_pcArrEorMesg[1] = "<C> between -1 and 100!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pentCic);
			setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
			ShowWin (WIN_EORMESG);
		}
		else if (nIp >= pselClient->listSize)
		{
			char cArrTemp[50];
			snprintf (cArrTemp, 50, "<C> %d#IP client does not define,", nIp);
			g_pcArrEorMesg[0] = cArrTemp;
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pentCic);
			setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
			ShowWin (WIN_EORMESG);
		}
	}
}

void FocusSelToItem (EObjectType cdktype, void *object, void *clientData, chtype key)
{
}

void FocusToTmp (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKTEMPLATE *ptmpObject = (CDKTEMPLATE *)clientData;
	activateCDKTemplate (ptmpObject, NULL);
}

void FocusToItem (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKITEMLIST *pitemObject = (CDKITEMLIST *)clientData;
	activateCDKItemlist (pitemObject, NULL);
}

void FocusToSel (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKSELECTION *pselObject = (CDKSELECTION *)clientData;
	setCDKSelectionHighlight (pselObject, A_REVERSE);
	activateCDKSelection (pselObject, NULL);
}

void FocusToBtn (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)clientData;
	setCDKButtonboxHighlight (pbtnObject, A_REVERSE);
	if (KEY_TAB == key || KEY_RIGHT == key)
		setCDKButtonboxCurrentButton (pbtnObject, 0);
	else if (KEY_LEFT == key)
		setCDKButtonboxCurrentButton (pbtnObject, pbtnObject->buttonCount - 1);
	activateCDKButtonbox (pbtnObject, NULL);
}

void FocusToEnt (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKENTRY *pentObject = (CDKENTRY *)clientData;
	activateCDKEntry (pentObject, NULL);
}

void FocusBtnToTmp (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKTEMPLATE *ptmpObject = (CDKTEMPLATE *)clientData;
	activateCDKTemplate (ptmpObject, NULL);
}

void ForbidResponse (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	if (vTEMPLATE == cdktype)
	{
		CDKTEMPLATE *ptmpObject = (CDKTEMPLATE *)object;
		activateCDKTemplate (ptmpObject, NULL);
	}
	else if (vITEMLIST == cdktype)
	{
		CDKITEMLIST *pitemObject = (CDKITEMLIST *)object;
		activateCDKItemlist (pitemObject, NULL);
	}
	else if (vBUTTONBOX == cdktype)
	{
		CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
		activateCDKButtonbox (pbtnObject, NULL);
	}
	else if (vSELECTION == cdktype)
	{
		CDKSELECTION *pselObject = (CDKSELECTION *)object;
		activateCDKSelection (pselObject, NULL);
	}
	else if (vENTRY == cdktype)
	{
		CDKENTRY *pentObject = (CDKENTRY *)object;
		activateCDKEntry (pentObject, NULL);
	}
	return;
}

void ProcessClient (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_ADD != pbtnObject->currentButton && IsSelectionEmpty (pselClient))
	{
		activateCDKButtonbox (pbtnClient, NULL);
		return;
	}
	if (BUTTON_ADD == pbtnObject->currentButton)
	{
		//清除上次保留下来的template控件内容
		while(ptmpClientIPSub->info[0] != '\0')
			injectCDKTemplate (ptmpClientIPSub, KEY_BACKSPACE);
		nCurBtnEvent = BUTTON_ADD;
	}
	else if (BUTTON_MODIFY == pbtnObject->currentButton)
	{
		char arrStdIP[MAX_IP_LEN];
		//清除上次保留下来的template控件内容
		while(ptmpClientIPSub->info[0] != '\0')
			injectCDKTemplate (ptmpClientIPSub, KEY_BACKSPACE);
		FormatSimpToStd (stSs7ClientInfo[pselClient->currentItem].cArrIp, arrStdIP, POINT_THREE);
		setCDKTemplateValue (ptmpClientIPSub, arrStdIP);
		nCurBtnEvent = BUTTON_MODIFY;
	
	}
	else if (BUTTON_DELETE == pbtnObject->currentButton)
	{
		if (pselClient->currentItem != pselClient->listSize - 1)
		{
			g_pcArrEorMesg[0] = "<C>A client can only to be";
			g_pcArrEorMesg[1] = "<C>deleted start from last!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnClient);
			setCDKButtonboxHighlight (pbtnClient, A_NORMAL);
			ShowWin (WIN_EORMESG);
			return;
		}
		
		int nI = pselLink->listSize - 1;
		while (nI >= 0)
		{
			if (stSs7PcmLinkInfo[nI].nIp == pselClient->currentItem)
			{
				char cArrTemp[50];
				sprintf (cArrTemp, "<C>Refer to signaling link[%d],", nI);
				g_pcArrEorMesg[0] = copyChar (cArrTemp);
				g_pcArrEorMesg[1] = "<C>can't to be deleted!";
				setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
				bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnClient);
				setCDKButtonboxHighlight (pbtnClient, A_NORMAL);
				ShowWin (WIN_EORMESG);
				return;
			}
			nI = nI - 1;
		}
		setCDKSelectionItems (pselClient, arrClientList, pselClient->listSize - 1);
		if (pselClient->listSize == 0)
		{
			//保证selection组件至少存在一项，解决组件激活时内部响应慢
			char *arrTemp[1] = {""};
			setCDKSelectionItems (pselClient, arrTemp, 1);
			setCDKSelectionHighlight (pselClient, A_NORMAL);
		}
		setCDKButtonboxHighlight (pbtnClient, A_NORMAL);
		eraseCDKButtonbox (pbtnClient);
		drawCDKButtonboxButtons (pbtnClient);
		activateCDKSelection (pselClient, NULL);
		return;
	}
	ShowWin (WIN_CLIENT);
}

void ProcessClientSub (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_OK == pbtnObject->currentButton)
	{
		//press ok button
		if (IsIPError (ptmpClientIPSub->info, POINT_THREE))
		{
			g_pcArrEorMesg[0] = "<C>IP address is not correct,";
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnClient);
			ShowWin(WIN_EORMESG);
		}

		int nCur, nSize;
		nSize = pselClient->listSize;
		if (IsSelectionEmpty (pselClient))
			nSize = nSize - 1;
		if (nCurBtnEvent == BUTTON_ADD)
			nCur = nSize;
		else if (nCurBtnEvent == BUTTON_MODIFY)
			nCur = pselClient->currentItem;

		char arrContent[100];
		FormatNumToSimp (ptmpClientIPSub->info, stSs7ClientInfo[nCur].cArrIp, POINT_THREE);
		FormatClientList (arrContent, nCur, &stSs7ClientInfo);
		arrClientList[nCur] = copyChar(arrContent);
		if (nCurBtnEvent == BUTTON_ADD)
		{
			setCDKSelectionItems (pselClient, arrClientList, nSize + 1);
			setCDKSelectionHighlight (pselClient, A_REVERSE);
		}
		else if (nCurBtnEvent == BUTTON_MODIFY)
			setCDKSelectionItems (pselClient, arrClientList, nSize);
	}
	ShowWin (WIN_MAIN);
	setCDKButtonboxHighlight (pbtnClient, A_REVERSE);
	activateCDKButtonbox (pbtnClient, NULL);
}

void ProcessLink (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (0 != pbtnObject->currentButton && IsSelectionEmpty (pselLink))
	{
		activateCDKButtonbox (pbtnLink, NULL);
		return;
	}

	if (0 == pbtnObject->currentButton)
	{
		//清除上次保留下来的template控件内容
		while(ptmpLinkSubClt->info[0] != '\0')
			injectCDKTemplate (ptmpLinkSubClt, KEY_BACKSPACE);
		while(ptmpLinkSubPcm->info[0] != '\0')
			injectCDKTemplate (ptmpLinkSubPcm, KEY_BACKSPACE);
		nCurBtnEvent = BUTTON_ADD;
	}
	else if (1 == pbtnObject->currentButton)
	{
		char arrStdIP[MAX_IP_LEN];
		//清除上次保留下来的template控件内容
		while(ptmpLinkSubClt->info[0] != '\0')
			injectCDKTemplate (ptmpLinkSubClt, KEY_BACKSPACE);
		while(ptmpLinkSubPcm->info[0] != '\0')
			injectCDKTemplate (ptmpLinkSubPcm, KEY_BACKSPACE);
		char arrTemp[5];
		snprintf (arrTemp, 5, "%d", stSs7PcmLinkInfo[pselLink->currentItem].nIp);
		setCDKTemplateValue (ptmpLinkSubClt, arrTemp);
		snprintf (arrTemp, 5, "%d", stSs7PcmLinkInfo[pselLink->currentItem].nPcm);
		setCDKTemplateValue (ptmpLinkSubPcm, arrTemp);
		nCurBtnEvent = BUTTON_MODIFY;
	}
	else if (2 == pbtnObject->currentButton)
	{
		if (pselLink->currentItem != pselLink->listSize - 1)
		{
			g_pcArrEorMesg[0] = "<C>A link can only to be";
			g_pcArrEorMesg[1] = "<C>deleted start from last!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnLink);
			setCDKButtonboxHighlight (pbtnLink, A_NORMAL);
			ShowWin (WIN_EORMESG);
			return;
		}
		else
		{
			setCDKSelectionItems (pselLink, arrLinkList, pselLink->listSize - 1);
			if (pselLink->listSize == 0)
			{
				//保证selection组件至少存在一项，解决组件激活时内部响应慢
				char *arrTemp[1] = {""};
				setCDKSelectionItems (pselLink, arrTemp, 1);
				setCDKSelectionHighlight (pselLink, A_NORMAL);
			}
			setCDKButtonboxHighlight (pbtnLink, A_NORMAL);
			eraseCDKButtonbox (pbtnLink);
			drawCDKButtonboxButtons (pbtnLink);
			activateCDKSelection (pselLink, NULL);
			return;
		}
	}
	ShowWin (WIN_LINK);
}

void ProcessLinkSub (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_OK == pbtnObject->currentButton)
	{
		int nCur, nSize;
		nSize = pselLink->listSize;
		if (IsSelectionEmpty (pselLink))
			nSize = nSize - 1;
		if (nCurBtnEvent == BUTTON_ADD)
			nCur = nSize;
		else if (nCurBtnEvent == BUTTON_MODIFY)
			nCur = pselLink->currentItem;

		if ('\0' == ptmpLinkSubClt->info[0] || '\0' == ptmpLinkSubPcm->info[0])
		{
			g_pcArrEorMesg[0] = "<C>You must input a integer,";
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnLink);
			ShowWin(WIN_EORMESG);
		}

		if (IsSelectionEmpty (pselClient) || atoi(ptmpLinkSubClt->info) >= pselClient->listSize)
		{
			char cArrTemp[50];
			sprintf (cArrTemp, "<C>Client IP[%d] is not set,", atoi(ptmpLinkSubClt->info));
			g_pcArrEorMesg[0] = copyChar (cArrTemp);
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnLink);
			ShowWin(WIN_EORMESG);
		}

		int nI = nSize - 1;
		while (nI >= 0)
		{
			if (stSs7PcmLinkInfo[nI].nPcm == atoi(ptmpLinkSubPcm->info)&&(stSs7PcmLinkInfo[nI].nIp == atoi(ptmpLinkSubClt->info)))
			{
				char cArrTemp[50];
				sprintf (cArrTemp, "<C>Repeat with the signaling link[%d],", nI);
				g_pcArrEorMesg[0] = copyChar (cArrTemp);
				g_pcArrEorMesg[1] = "<C>please try again!";
				setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
				bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnLink);
				ShowWin(WIN_EORMESG);
			}
			nI = nI - 1;
		}

		char arrContent[100];
		GetTmpValueToInt (ptmpLinkSubClt->info, &(stSs7PcmLinkInfo[nCur].nIp));
		GetTmpValueToInt (ptmpLinkSubPcm->info, &(stSs7PcmLinkInfo[nCur].nPcm));
		FormatLinkList (arrContent, nCur, &stSs7PcmLinkInfo);
		arrLinkList[nCur] = copyChar(arrContent);

		if (nCurBtnEvent == BUTTON_ADD)
		{
			setCDKSelectionItems (pselLink, arrLinkList, nSize + 1);	
			setCDKSelectionHighlight (pselLink, A_REVERSE);
		}
		else if (nCurBtnEvent == BUTTON_MODIFY)
		{
			setCDKSelectionItems (pselLink, arrLinkList, nSize);
		}
	}
	ShowWin (WIN_MAIN);
	setCDKButtonboxHighlight (pbtnLink, A_REVERSE);
	activateCDKButtonbox (pbtnLink, NULL);
}

void ProcessLinkGrp (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_ADD != pbtnObject->currentButton && IsSelectionEmpty (pselLinkGrp))
	{
		activateCDKButtonbox (pbtnLinkGrp, NULL);
		return;
	}
	
	if (BUTTON_ADD == pbtnObject->currentButton)
	{
		//清除上次保留下来的子窗口内容
		while(ptmpLinkGrpSubLink1->info[0] != '\0')
			injectCDKTemplate (ptmpLinkGrpSubLink1, KEY_BACKSPACE);
		while(ptmpLinkGrpSubLink2->info[0] != '\0')
			injectCDKTemplate (ptmpLinkGrpSubLink2, KEY_BACKSPACE);
		while(ptmpLinkGrpSubOpc->info[0] != '\0')
			injectCDKTemplate (ptmpLinkGrpSubOpc, KEY_BACKSPACE);
		char *arrTick[1];
		arrTick[0] = "<#DI> double link";
		setCDKLabelMessage (plblLinkGrpSubDbl, arrTick, 1);
		nLinkGrpSubDbl = TICK_UNSELECTED;
		arrTick[0] = "</24><#DI><!24> default OPC";
		setCDKLabelMessage (plblLinkGrpSubDef, arrTick, 1);		
		nLinkGrpSubDef = TICK_SELECTED;

		nCurBtnEvent = BUTTON_ADD;
	}
	else if (BUTTON_MODIFY == pbtnObject->currentButton)
	{
		char *c1, arrOpc[16], *arrTick[1], arrTemp[11];
		int nLink1, nLink2;
		while(ptmpLinkGrpSubLink1->info[0] != '\0')
			injectCDKTemplate (ptmpLinkGrpSubLink1, KEY_BACKSPACE);
		while(ptmpLinkGrpSubLink2->info[0] != '\0')
			injectCDKTemplate (ptmpLinkGrpSubLink2, KEY_BACKSPACE);
		while(ptmpLinkGrpSubOpc->info[0] != '\0')
			injectCDKTemplate (ptmpLinkGrpSubOpc, KEY_BACKSPACE);
		snprintf (arrTemp, 5, "%d", stLinkSetInfo[pselLinkGrp->currentItem].nArrPcmLink[0]);
		setCDKTemplateValue (ptmpLinkGrpSubLink1, arrTemp);
		if (2 == stLinkSetInfo[pselLinkGrp->currentItem].nPcmLinkCount)
		{
			nLinkGrpSubDbl = TICK_SELECTED;
			arrTick[0] = "</24><#DI><!24> double link";
			setCDKLabelMessage (plblLinkGrpSubDbl, arrTick, 1);
			snprintf (arrTemp, 5, "%d", stLinkSetInfo[pselLinkGrp->currentItem].nArrPcmLink[1]);
			setCDKTemplateValue (ptmpLinkGrpSubLink2, arrTemp);
		}
		else
		{
			nLinkGrpSubDbl = TICK_UNSELECTED;
			arrTick[0] = "<#DI> double link";
			setCDKLabelMessage (plblLinkGrpSubDbl, arrTick, 1);
			setCDKTemplateValue (ptmpLinkGrpSubLink2, "");
		}

		if (stLinkSetInfo[pselLinkGrp->currentItem].bDefaultOpc)
		{
			nLinkGrpSubDef = TICK_SELECTED;
			arrTick[0] = "</24><#DI><!24> default OPC";
			setCDKLabelMessage (plblLinkGrpSubDef, arrTick, 1);
		}
		else
		{
			nLinkGrpSubDef = TICK_UNSELECTED;
			arrTick[0] = "<#DI> default OPC";
			setCDKLabelMessage (plblLinkGrpSubDef, arrTick, 1);
			FormatSimpToStd (stLinkSetInfo[pselLinkGrp->currentItem].cArrOpc, arrTemp, POINT_TWO);
			setCDKTemplateValue (ptmpLinkGrpSubOpc, arrTemp);
		}

		nCurBtnEvent = BUTTON_MODIFY;
	}
	else if (BUTTON_DELETE == pbtnObject->currentButton)
	{
		if (pselLinkGrp->currentItem != pselLinkGrp->listSize - 1)
		{
			g_pcArrEorMesg[0] = "<C>A link group can only to be";
			g_pcArrEorMesg[1] = "<C>deleted start from last!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnLinkGrp);
			setCDKButtonboxHighlight (pbtnLinkGrp, A_NORMAL);
			ShowWin (WIN_EORMESG);
			return;
		}
		else
		{
			setCDKSelectionItems (pselLinkGrp, arrLinkGrpList, pselLinkGrp->listSize - 1);
			if (pselLinkGrp->listSize == 0)
			{
				//保证selection组件至少存在一项，解决组件激活时内部响应慢
				char *arrTemp[1] = {""};
				setCDKSelectionItems (pselLinkGrp, arrTemp, 1);
				setCDKSelectionHighlight (pselLinkGrp, A_NORMAL);
			}
			setCDKButtonboxHighlight (pbtnLinkGrp, A_NORMAL);
			eraseCDKButtonbox (pbtnLinkGrp);
			drawCDKButtonboxButtons (pbtnLinkGrp);
			activateCDKSelection (pselLinkGrp, NULL);
			return;
		}
	}
	ShowWin (WIN_LINKGRP);
}

void ProcessLinkGrpSub (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_OK == pbtnObject->currentButton)
	{
		//press ok button
		if ('\0' == ptmpLinkGrpSubLink1->info[0] || (TICK_SELECTED == nLinkGrpSubDbl && '\0' == ptmpLinkGrpSubLink2->info[0]) || TICK_UNSELECTED == nLinkGrpSubDef && '\0' == ptmpLinkGrpSubOpc->info[0])
		{
			g_pcArrEorMesg[0] = "<C>You must input a integer,";
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnLinkGrp);
			ShowWin(WIN_EORMESG);
		}
		char arrTemp[200], arrContent[100], arrIpSimp[MAX_IP_LEN];
		int nLink1,nLink2, nCur, nSize,nI;
		int Link[2];
		nSize = pselLinkGrp->listSize;
		if (IsSelectionEmpty (pselLinkGrp))
		{
			nSize = nSize - 1;
		}
		if (nCurBtnEvent == BUTTON_ADD)
		{
			nCur = nSize;
		}
		else if (nCurBtnEvent == BUTTON_MODIFY)
		{
			nCur = pselLinkGrp->currentItem;
		}
		
		FormatNumToSimp (ptmpLinkGrpSubOpc->info, stLinkSetInfo[nCur].cArrOpc, POINT_TWO);
		GetTmpValueToInt (ptmpLinkGrpSubLink1->info, &Link[0]);
		GetTmpValueToInt (ptmpLinkGrpSubLink2->info, &Link[1]);
				
		/***********start***added by tlg for Q5313-40**2012.2.14**************/ 	
	//pselLink->listSize	
		if ( ( Link[0]  >= pselLink->listSize )  || (Link[1] >= pselLink->listSize)) //stSs7SystemConfig.nMaxSs7Pcm))
		{
			if( Link[0]  >= pselLink->listSize)//stSs7SystemConfig.nMaxSs7Pcm)
				sprintf(arrTemp, "<C>signaling link [%d] is not configure",Link[0]);
			else
				sprintf(arrTemp, "<C>signaling link [%d] is not configure",Link[1]);
			g_pcArrEorMesg[0] =arrTemp;
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnLinkGrp);
			ShowWin(WIN_EORMESG);
		}
        int Used_Flag =-1;
		if ( nLinkGrpSubDbl == TICK_SELECTED  )
		{
			if(Link[0] == Link[1])
				Used_Flag = 1;
		}
		for ( nI=0; nI< pselLinkGrp->listSize; nI++ )
        {
            if( nI == nCur )
                continue;
			if( stLinkSetInfo[nI].bDefaultOpc)
			{
            	if ( stLinkSetInfo[nI].nArrPcmLink[0] == Link[0] || stLinkSetInfo[nI].nArrPcmLink[1] == Link[0])
                	Used_Flag = 1;
			}
			else if(stLinkSetInfo[nI].bDefaultOpc == 0 )
			{
				if( stLinkSetInfo[nI].nArrPcmLink[0] == Link[0])
					Used_Flag = 1;
				if(nLinkGrpSubDbl == TICK_SELECTED)
				{
					if(stLinkSetInfo[nI].nArrPcmLink[0] == Link[1])
					Used_Flag = 1;
				}	
				
			}
			
        }
			
		if ( Used_Flag  == 1 )
		{
 			sprintf(arrTemp, "<C>Error:signaling link [%d] was already configured ",Link[0]);
            g_pcArrEorMesg[0] =arrTemp;
            g_pcArrEorMesg[1] = "<C>please try again!";
            setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
            bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnLinkGrp);
            ShowWin(WIN_EORMESG);
		}
			stLinkSetInfo[nCur].nArrPcmLink[0] = Link[0];
			stLinkSetInfo[nCur].nArrPcmLink[1] = Link[1];		
		/***********end***added by tlg for Q5313-40**2012.2.14**************/ 	

		if (TICK_SELECTED == nLinkGrpSubDbl)
			stLinkSetInfo[nCur].nPcmLinkCount = 2;
		else
			stLinkSetInfo[nCur].nPcmLinkCount = 1;
		//stLinkSetInfo[nCur].bDefaultOpc =  nLinkGrpSubDef;
		stLinkSetInfo[nCur].bDefaultOpc = nLinkGrpSubDef;//modified by tlg for MN-375 2012.04.21
		FormatLinkGrpList (arrContent, nCur, &stLinkSetInfo);
		arrLinkGrpList[nCur] = copyChar(arrContent);
		if (nCurBtnEvent == BUTTON_ADD)
		{
			setCDKSelectionItems (pselLinkGrp, arrLinkGrpList, nSize + 1);
			setCDKSelectionHighlight (pselLinkGrp, A_REVERSE);//selectionchon从0到1时，恢复高亮
		}
		else if (nCurBtnEvent == BUTTON_MODIFY)
		{
			setCDKSelectionItems (pselLinkGrp, arrLinkGrpList, nSize);
		}
	}
	ShowWin (WIN_MAIN);
	setCDKButtonboxHighlight (pbtnLinkGrp, A_REVERSE);
	activateCDKButtonbox (pbtnLinkGrp, NULL);
}

void ProcessDpc (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_ADD != pbtnObject->currentButton && IsSelectionEmpty (pselDpc))
	{
		activateCDKButtonbox (pbtnDpc, NULL);
		return;
	}
	
	if (BUTTON_ADD == pbtnObject->currentButton)
	{
		//清除上次保留下来的子窗口内容
		while(ptmpDpcSubStp->info[0] != '\0')
			injectCDKTemplate (ptmpDpcSubStp, KEY_BACKSPACE);
		while(ptmpDpcSubSp->info[0] != '\0')
			injectCDKTemplate (ptmpDpcSubSp, KEY_BACKSPACE);
		while(ptmpDpcSubLinkGrp->info[0] != '\0')
			injectCDKTemplate (ptmpDpcSubLinkGrp, KEY_BACKSPACE);
		char *arrTick[1];
		arrTick[0] = "</24><#DI><!24>";
		setCDKLabelMessage (plblDpcSubDir, arrTick, 1);
		nDpcSubDir = TICK_SELECTED;
		arrTick[0] = "<#DI>";
		setCDKLabelMessage (plblDpcSubPre, arrTick, 1);		
		nDpcSubPre = TICK_UNSELECTED;

		nCurBtnEvent = BUTTON_ADD;
	}
	else if (BUTTON_MODIFY == pbtnObject->currentButton)
	{
		//清除上次保留下来的子窗口内容
		while(ptmpDpcSubStp->info[0] != '\0')
			injectCDKTemplate (ptmpDpcSubStp, KEY_BACKSPACE);
		while(ptmpDpcSubSp->info[0] != '\0')
			injectCDKTemplate (ptmpDpcSubSp, KEY_BACKSPACE);
		while(ptmpDpcSubLinkGrp->info[0] != '\0')
			injectCDKTemplate (ptmpDpcSubLinkGrp, KEY_BACKSPACE);
		char arrTemp[11], *arrTick[1];
		int nCur;
		nCur = pselDpc->currentItem;
		FormatSimpToStd (stDpcInfo[nCur].cArrStp, arrTemp, POINT_TWO);
		setCDKTemplateValue (ptmpDpcSubStp, arrTemp);
		FormatSimpToStd (stDpcInfo[nCur].cArrSp, arrTemp, POINT_TWO);
		setCDKTemplateValue (ptmpDpcSubSp, arrTemp);
		snprintf (arrTemp, 5, "%d", stDpcInfo[nCur].nLinkGrp);
		setCDKTemplateValue (ptmpDpcSubLinkGrp, arrTemp);
		if (0 == strcasecmp (stDpcInfo[nCur].cArrStp, stDpcInfo[nCur].cArrSp))
		{
			//直连
			nDpcSubDir = TICK_SELECTED;
			nDpcSubPre = TICK_UNSELECTED;
			eraseCDKTemplate (ptmpDpcSubSp);			
		}
		else
		{
			nDpcSubDir = TICK_UNSELECTED;
			nDpcSubPre = TICK_SELECTED;
			drawCDKTemplate (ptmpDpcSubSp, FALSE);
		}
		Tick (plblDpcSubDir, nDpcSubDir);	
		Tick (plblDpcSubPre, nDpcSubPre);

		nCurBtnEvent = BUTTON_MODIFY;
	}
	else if (BUTTON_DELETE == pbtnObject->currentButton)
	{
		if (pselDpc->currentItem != pselDpc->listSize - 1)
		{
			g_pcArrEorMesg[0] = "<C>A DPC can only to be";
			g_pcArrEorMesg[1] = "<C>deleted start from last!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnDpc);
			setCDKButtonboxHighlight (pbtnDpc, A_NORMAL);
			ShowWin (WIN_EORMESG);
			return;
		}
		else
		{
			setCDKSelectionItems (pselDpc, arrDpcList, pselDpc->listSize - 1);
			if (pselDpc->listSize == 0)
			{
				//保证selection组件至少存在一项，解决组件激活时内部响应慢
				char *arrTemp[1] = {""};
				setCDKSelectionItems (pselDpc, arrTemp, 1);
				setCDKSelectionHighlight (pselDpc, A_NORMAL);
			}
			setCDKButtonboxHighlight (pbtnDpc, A_NORMAL);
			eraseCDKButtonbox (pbtnDpc);
			drawCDKButtonboxButtons (pbtnDpc);
			activateCDKSelection (pselDpc, NULL);
			return;
		}
	}
	ShowWin (WIN_DPC);
}

void ProcessDpcSub (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_OK == pbtnObject->currentButton)
	{
		//press ok button
		if ('\0' == ptmpDpcSubStp->info[0] || '\0' == ptmpDpcSubLinkGrp->info[0] || (TICK_SELECTED == nDpcSubPre && '\0' == ptmpDpcSubSp->info[0]))
		{
			g_pcArrEorMesg[0] = "<C>You must input a integer,";
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnDpc);
			ShowWin(WIN_EORMESG);
		}
		if (IsIPError (ptmpDpcSubStp->info, POINT_TWO))
		{
			g_pcArrEorMesg[0] = "<C>STP is not correct,";
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnDpc);
			ShowWin(WIN_EORMESG);			
		}
		
		char arrTemp1[200], arrTemp2[50], arrContent[100], arrStpSimp[MAX_IP_LEN], arrSpSimp[MAX_IP_LEN];
		int nLinkGrp, nCur, nSize,nI,LinkGrp;
		nSize = pselDpc->listSize;
		if (IsSelectionEmpty (pselDpc))
		{
			nSize = nSize - 1;
		}
		if (nCurBtnEvent == BUTTON_ADD)
		{
			nCur = nSize;
		}
		else if (nCurBtnEvent == BUTTON_MODIFY)
		{
			nCur = pselDpc->currentItem;
		}

		FormatNumToSimp (ptmpDpcSubStp->info, stDpcInfo[nCur].cArrStp, POINT_TWO);
		GetTmpValueToInt (ptmpDpcSubLinkGrp->info, &LinkGrp);
		/***********start***added by tlg for Q5313-40**2012.2.14**************/ 	

		if ( LinkGrp  >= pselLinkGrp->listSize)//stSs7SystemConfig.nMaxLinkSet)
		{
			sprintf(arrTemp1, "<C>link group [%d] is not configure",LinkGrp);
			g_pcArrEorMesg[0] =arrTemp1;
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnDpc);
			ShowWin(WIN_EORMESG);
		}
		
		for ( nI=0; nI< pselDpc->listSize; nI++ )
		{
			if( nI == nCur )
				continue;
			 if (stDpcInfo[nI].nLinkGrp == LinkGrp) 
			 {	
				sprintf(arrTemp1, "<C>link group [%d] is already referred",LinkGrp);
				g_pcArrEorMesg[0] =arrTemp1;
				g_pcArrEorMesg[1] = "<C>please try again!";
				setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
				bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnDpc);
				ShowWin(WIN_EORMESG);
			}
		}
		stDpcInfo[nCur].nLinkGrp = LinkGrp;
		/***********end***added by tlg for Q5313-40**2012.2.14**************/ 	
		if (TICK_SELECTED == nDpcSubDir || TICK_UNSELECTED == nDpcSubPre)
		{
			//直连
			FormatNumToSimp (ptmpDpcSubStp->info, stDpcInfo[nCur].cArrSp, POINT_TWO);
		}
		else
		{
			//准直连
			if (IsIPError (ptmpDpcSubSp->info, POINT_TWO))
			{
				g_pcArrEorMesg[0] = "<C>SP is not correct,";
				g_pcArrEorMesg[1] = "<C>please try again!";
				setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
				bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnDpc);
				ShowWin(WIN_EORMESG);			
			}
			
			FormatNumToSimp (ptmpDpcSubSp->info, stDpcInfo[nCur].cArrSp, POINT_TWO);
			/***********start***added by tlg for Q5313-40**2012.2.14**************/ 	
			if (!(strcasecmp (stDpcInfo[nCur].cArrStp, stDpcInfo[nCur].cArrSp)))
			{
				g_pcArrEorMesg[0] ="<C>Error: You STP code is equals to SP Code,You can't set the Quasi-Associated Mode in this way!";
        	    g_pcArrEorMesg[1] = "<C>please try again!";
       		    setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
           	 	bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnDpc);
            	ShowWin(WIN_EORMESG);
			}
			/***********end***added by tlg for Q5313-40**2012.2.14**************/ 	
		
		}

		FormatDpcList (arrContent, nCur, &stDpcInfo);
		arrDpcList[nCur] = copyChar(arrContent);
		if (nCurBtnEvent == BUTTON_ADD)
		{
			setCDKSelectionItems (pselDpc, arrDpcList, nSize + 1);
			setCDKSelectionHighlight (pselDpc, A_REVERSE);//selectionchon从0到1时，恢复高亮
		}
		else if (nCurBtnEvent == BUTTON_MODIFY)
		{
			setCDKSelectionItems (pselDpc, arrDpcList, nSize);
		}
	}
	ShowWin (WIN_MAIN);
	setCDKButtonboxHighlight (pbtnDpc, A_REVERSE);
	activateCDKButtonbox (pbtnDpc, NULL);
}

void ProcessCicTab (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;

	if (g_nCurrentTab == pbtnObject->currentButton)
		return;
	g_nCurrentTab = pbtnObject->currentButton;
	SetSelCic();
	activateCDKButtonbox (pbtnCicTab, NULL);
}

void ProcessCic (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_ADD != pbtnObject->currentButton && IsSelectionEmpty (pselCic))
	{
		activateCDKButtonbox (pbtnCic, NULL);
		return;
	}
	
	if (BUTTON_ADD == pbtnObject->currentButton)
	{
		//清除上次保留下来的子窗口内容
		bAcitveCicSubCicPcm = FALSE;
		while(ptmpCicSubDpc->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubDpc, KEY_BACKSPACE);
		while(ptmpCicSubCicPcm->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubCicPcm, KEY_BACKSPACE);
		while(ptmpCicSubIp->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubIp, KEY_BACKSPACE);
		while(ptmpCicSubPcm->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubPcm, KEY_BACKSPACE);
		while(ptmpCicSubCicPcmNum->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubCicPcmNum, KEY_BACKSPACE);
		setCDKTemplateValue (ptmpCicSubDpc, "0");
		setCDKTemplateValue (ptmpCicSubCicPcm, "0");
		setCDKTemplateValue (ptmpCicSubIp, "0");
		setCDKTemplateValue (ptmpCicSubPcm, "0");
		setCDKTemplateValue (ptmpCicSubCicPcmNum, "1");
		SetlblCicSubCic (0);

		//添加状态下CII_PCM的条数可修改，默认为1
		bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_RIGHT, FocusToTmp, ptmpCicSubCicPcmNum);
		bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_TAB, FocusToTmp, ptmpCicSubCicPcmNum);
		setCDKButtonboxPreProcess (pbtnCicSub, PreProBtnCicSub, NULL);

		bAcitveCicSubCicPcm = TRUE;
		nCurBtnEvent = BUTTON_ADD;
	}
	else if (BUTTON_MODIFY == pbtnObject->currentButton)
	{
		//清除上次保留下来的子窗口内容
		char arrValue[3];
		bAcitveCicSubCicPcm = FALSE;
		while(ptmpCicSubDpc->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubDpc, KEY_BACKSPACE);
		while(ptmpCicSubCicPcm->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubCicPcm, KEY_BACKSPACE);
		while(ptmpCicSubIp->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubIp, KEY_BACKSPACE);
		while(ptmpCicSubPcm->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubPcm, KEY_BACKSPACE);
		while(ptmpCicSubCicPcmNum->info[0] != '\0')
			injectCDKTemplate (ptmpCicSubCicPcmNum, KEY_BACKSPACE);
		if (TAB_TUPCIC == pbtnCicTab->currentButton)
		{
			snprintf (arrValue , 3, "%d", stTupRouter[pselCic->currentItem].nDpc);
			setCDKTemplateValue (ptmpCicSubDpc, arrValue);
			snprintf (arrValue , 3, "%d", stTupRouter[pselCic->currentItem].nCicPcm);
			setCDKTemplateValue (ptmpCicSubCicPcm, arrValue);
			snprintf (arrValue , 3, "%d", stTupRouter[pselCic->currentItem].nIp);
			setCDKTemplateValue (ptmpCicSubIp, arrValue);
			snprintf (arrValue , 3, "%d", stTupRouter[pselCic->currentItem].nPcm);
			setCDKTemplateValue (ptmpCicSubPcm, arrValue);
			setCDKTemplateValue (ptmpCicSubCicPcmNum, "1");
			SetlblCicSubCic (stTupRouter[pselCic->currentItem].nCicPcm);
		}
		else if (TAB_ISUPCIC == pbtnCicTab->currentButton)
		{
			snprintf (arrValue , 3, "%d", stIsupRouter[pselCic->currentItem].nDpc);
			setCDKTemplateValue (ptmpCicSubDpc, arrValue);
			snprintf (arrValue , 3, "%d", stIsupRouter[pselCic->currentItem].nCicPcm);
			setCDKTemplateValue (ptmpCicSubCicPcm, arrValue);
			snprintf (arrValue , 3, "%d", stIsupRouter[pselCic->currentItem].nIp);
			setCDKTemplateValue (ptmpCicSubIp, arrValue);
			snprintf (arrValue , 3, "%d", stIsupRouter[pselCic->currentItem].nPcm);
			setCDKTemplateValue (ptmpCicSubPcm, arrValue);
			setCDKTemplateValue (ptmpCicSubCicPcmNum, "1");
			SetlblCicSubCic (stIsupRouter[pselCic->currentItem].nCicPcm);
		}
		//修改状态下CII_PCM的条数不可改，默认为1
		bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_RIGHT, FocusToBtn, pbtnCicSub);
		bindCDKObject (vTEMPLATE, ptmpCicSubPcm, KEY_TAB, FocusToBtn, pbtnCicSub);
		setCDKButtonboxPreProcess (pbtnCicSub, PreProBtnCicSub1, NULL);
		
		bAcitveCicSubCicPcm = TRUE;
		nCurBtnEvent = BUTTON_MODIFY;
	}
	else if (BUTTON_DELETE == pbtnObject->currentButton)
	{
		int nCur = pselCic->currentItem, nSize = pselCic->listSize;

		if (TAB_TUPCIC == pbtnCicTab->currentButton)
		{
			while (nCur + 1 < nSize)
			{
				stTupRouter[nCur].nDpc = stTupRouter[nCur + 1].nDpc;
				stTupRouter[nCur].nCicPcm = stTupRouter[nCur + 1].nCicPcm;
				stTupRouter[nCur].nIp = stTupRouter[nCur + 1].nIp;
				stTupRouter[nCur].nPcm = stTupRouter[nCur + 1].nPcm;
				arrTupCicList[nCur] = copyChar (arrTupCicList[nCur + 1]);
				nCur = nCur + 1;
			}
			stSs7SystemConfig.nMaxTupRouter = pselCic->listSize - 1;
			setCDKSelectionItems (pselCic, arrTupCicList, pselCic->listSize - 1);
		}
		else if (TAB_ISUPCIC == pbtnCicTab->currentButton)
		{
			while (nCur + 1 < nSize)
			{
				stIsupRouter[nCur].nDpc = stIsupRouter[nCur + 1].nDpc;
				stIsupRouter[nCur].nCicPcm = stIsupRouter[nCur + 1].nCicPcm;
				stIsupRouter[nCur].nIp = stIsupRouter[nCur + 1].nIp;
				stIsupRouter[nCur].nPcm = stIsupRouter[nCur + 1].nPcm;
				arrIsupCicList[nCur] = copyChar (arrIsupCicList[nCur + 1]);
				nCur = nCur + 1;
			}
			stSs7SystemConfig.nMaxIsupRouter = pselCic->listSize - 1;
			setCDKSelectionItems (pselCic, arrIsupCicList, pselCic->listSize - 1);
		}
		
		if (pselCic->listSize == 0)
		{
			//保证selection组件至少存在一项，解决组件激活时内部响应慢
			char *arrTemp[1] = {""};
			setCDKSelectionItems (pselCic, arrTemp, 1);
			setCDKSelectionHighlight (pselCic, A_NORMAL);
		}
		setCDKButtonboxHighlight (pbtnCic, A_NORMAL);
		eraseCDKButtonbox (pbtnCic);
		drawCDKButtonboxButtons (pbtnCic);
		activateCDKSelection (pselCic, NULL);
		return;
	}
	ShowWin (WIN_CIC);
}

void ProcessCicSub (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_OK == pbtnObject->currentButton)
	{
		//press ok button
		if ('\0' == ptmpCicSubDpc->info[0] || '\0' == ptmpCicSubCicPcm->info[0] || '\0' == ptmpCicSubIp->info[0] || '\0' == ptmpCicSubPcm->info[0] || '\0' == ptmpCicSubCicPcmNum->info[0])
		{
			g_pcArrEorMesg[0] = "<C>You must input a integer,";
			g_pcArrEorMesg[1] = "<C>please try again!";
			setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
			bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnCic);
			ShowWin(WIN_EORMESG);
		}
		
		char arrContent[150],arrTemp[150];
		int nCicPcmNum , nCur, nSize, nI;
		nSize = pselCic->listSize;
		if (IsSelectionEmpty (pselCic))
		{
			nSize = nSize - 1;
		}
		if (nCurBtnEvent == BUTTON_ADD)
		{
			nCur = nSize;
		}
		else if (nCurBtnEvent == BUTTON_MODIFY)
		{
			nCur = pselCic->currentItem;
		}

		if (TAB_TUPCIC == pbtnCicTab->currentButton)
		{
			GetTmpValueToInt (ptmpCicSubDpc->info, &(stTupRouter[nCur].nDpc));
			GetTmpValueToInt (ptmpCicSubCicPcm->info, &(stTupRouter[nCur].nCicPcm));
			GetTmpValueToInt (ptmpCicSubIp->info, &(stTupRouter[nCur].nIp));
			GetTmpValueToInt (ptmpCicSubPcm->info, &(stTupRouter[nCur].nPcm));
			GetTmpValueToInt (ptmpCicSubCicPcmNum->info, &nCicPcmNum);
			//找出插入项的下标

			/***********start***added by tlg for Q5313-40**2012.2.14**************/
			memset(arrTemp,0,sizeof(arrTemp));
			if ( nCurBtnEvent == BUTTON_MODIFY )
			{
				if ( stTupRouter[nCur].nCicPcm	> 127 ||stTupRouter[nCur].nCicPcm < 0 )
				{
         		    sprintf(arrTemp, "<C>Error :CIC_PCM[%d] is out of range[0..127]",stTupRouter[nCur].nCicPcm);
				}
			}
			else if ( nCurBtnEvent == BUTTON_ADD )
			{
				
				if ( (stTupRouter[nCur].nCicPcm + nCicPcmNum) > 127 ||stTupRouter[nCur].nCicPcm < 0 )
				{
         		    sprintf(arrTemp, "<C>Error :CIC_PCM[%d] is out of range[0..127]",stTupRouter[nCur].nCicPcm);
				}
			}
			if( strlen(arrTemp) > 0 )
			{
				g_pcArrEorMesg[0]=arrTemp;
				g_pcArrEorMesg[1] = "<C>please try again!";
            	setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
	        	bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnCic);
	        	ShowWin(WIN_EORMESG);
			}
			
		
			g_pcArrEorMesg[0] = CheckLllegalElement(pbtnCicTab->currentButton,nCur,stTupRouter[nCur].nDpc,stTupRouter[nCur].nCicPcm,stTupRouter[nCur].nIp,stTupRouter[nCur].nPcm,nCicPcmNum);		
			if (g_pcArrEorMesg[0] != NULL)
			{
				g_pcArrEorMesg[1] = "<C>please try again!";
            	setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
            	bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnCic);
            	ShowWin(WIN_EORMESG);
			}
			/***********end***added by tlg for Q5313-40**2012.2.14**************/
			nI = 0;
			while (nI < nCicPcmNum)
			{
				stTupRouter[nCur + nI].nDpc = stTupRouter[nCur].nDpc;
				stTupRouter[nCur + nI].nCicPcm  = stTupRouter[nCur].nCicPcm + nI;		
				stTupRouter[nCur + nI].nIp = stTupRouter[nCur].nIp;
				stTupRouter[nCur + nI].nPcm = stTupRouter[nCur].nPcm + nI;
				FormatCicList (arrContent, nCur + nI, &stTupRouter, &stDpcInfo);
				arrTupCicList[nCur + nI] = copyChar(arrContent);
				nI = nI + 1;
			}
			if (nCurBtnEvent == BUTTON_ADD)
			{
				stSs7SystemConfig.nMaxTupRouter = nSize + nCicPcmNum;
				setCDKSelectionItems (pselCic, arrTupCicList, nSize + nCicPcmNum);
				setCDKSelectionHighlight (pselCic, A_REVERSE);//selectionchon从0到1时，恢复高亮
			}
			else if (nCurBtnEvent == BUTTON_MODIFY)
			{
				stSs7SystemConfig.nMaxTupRouter = nSize;
				setCDKSelectionItems (pselCic, arrTupCicList, nSize);
			}
		}
		else if (TAB_ISUPCIC == pbtnCicTab->currentButton)
		{
			GetTmpValueToInt (ptmpCicSubDpc->info, &(stIsupRouter[nCur].nDpc));
			GetTmpValueToInt (ptmpCicSubCicPcm->info, &(stIsupRouter[nCur].nCicPcm));
			GetTmpValueToInt (ptmpCicSubIp->info, &(stIsupRouter[nCur].nIp));
			GetTmpValueToInt (ptmpCicSubPcm->info, &(stIsupRouter[nCur].nPcm));
			GetTmpValueToInt (ptmpCicSubCicPcmNum->info, &nCicPcmNum);
			//找出插入项的下标		
			/***********start***added by tlg for Q5313-40**2012.2.14**************/
			 memset(arrTemp,0,sizeof(arrTemp));
            if ( nCurBtnEvent == BUTTON_MODIFY )
            {
                if ( stIsupRouter[nCur].nCicPcm  > 127 || stIsupRouter[nCur].nCicPcm < 0 )
                {
                    sprintf(arrTemp, "<C>Error :CIC_PCM[%d] is out of range[0..127]",stIsupRouter[nCur].nCicPcm);
                }
            }       
            else if ( nCurBtnEvent == BUTTON_ADD )
            {
                
                if ( (stIsupRouter[nCur].nCicPcm + nCicPcmNum) > 127 ||stIsupRouter[nCur].nCicPcm < 0 )
                {
                    sprintf(arrTemp, "<C>Error :CIC_PCM[%d] is out of range[0..127]",stIsupRouter[nCur].nCicPcm);
                }
            } 
            if( strlen(arrTemp) > 0 )
            {
                g_pcArrEorMesg[0]=arrTemp;
                g_pcArrEorMesg[1] = "<C>please try again!";
                setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
                bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnCic);
                ShowWin(WIN_EORMESG);
            }   
						
			g_pcArrEorMesg[0] = CheckLllegalElement(pbtnCicTab->currentButton,nCur,stIsupRouter[nCur].nDpc,stIsupRouter[nCur].nCicPcm,stIsupRouter[nCur].nIp,stIsupRouter[nCur].nPcm,nCicPcmNum);		
			if(g_pcArrEorMesg[0] != NULL)
			{
				g_pcArrEorMesg[1] = "<C>please try again!";
            	setCDKLabelMessage (plblEorMesgCon, g_pcArrEorMesg, 2);
            	bindCDKObject (vBUTTONBOX, pbtnEorMesg, KEY_RETURN, ProcessEorMesg, pbtnCic);
            	ShowWin(WIN_EORMESG);
			}
			/***********end***added by tlg for Q5313-40**2012.2.14**************/
			nI = 0;
			while (nI < nCicPcmNum)
			{
				stIsupRouter[nCur + nI].nDpc = stIsupRouter[nCur].nDpc;
				stIsupRouter[nCur + nI].nCicPcm  = stIsupRouter[nCur].nCicPcm + nI;		
				stIsupRouter[nCur + nI].nIp = stIsupRouter[nCur].nIp;
				stIsupRouter[nCur + nI].nPcm = stIsupRouter[nCur].nPcm + nI;
				FormatCicList (arrContent, nCur + nI, &stIsupRouter, &stDpcInfo);
				arrIsupCicList[nCur + nI] = copyChar(arrContent);
				nI = nI + 1;
			}
			if (nCurBtnEvent == BUTTON_ADD)
			{
				stSs7SystemConfig.nMaxIsupRouter = nSize + nCicPcmNum;
				setCDKSelectionItems (pselCic, arrIsupCicList, nSize + nCicPcmNum);
				setCDKSelectionHighlight (pselCic, A_REVERSE);//selectionchon从0到1时，恢复高亮
			}
			else if (nCurBtnEvent == BUTTON_MODIFY)
			{
				stSs7SystemConfig.nMaxIsupRouter = nSize;
				setCDKSelectionItems (pselCic, arrIsupCicList, nSize);
			}
		}

	}
	ShowWin (WIN_MAIN);
	setCDKButtonboxHighlight (pbtnCic, A_REVERSE);
	activateCDKButtonbox (pbtnCic, NULL);
}

void ProcessFile (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (0 == pbtnObject->currentButton)
	{
		
		if ('\0' != pentFile->info[0])
		{
			char cArrFName[256];
			char *pch;
			getcwd (cArrFName, 256);
			strcat (cArrFName, "/");
			strcat (cArrFName, pentFile->info);
			if (!(pch = strchr (pentFile->info, '.')))		
			{
				strcat (cArrFName, ".ini");
				pch = rindex (cArrFName, '.');
			}
			
			if (0 == strcmp (pch, ".ini"))
			{
				if (WIN_OPEN == g_nWinState)
				{
					if (0 == access (cArrFName, 0))
					{
						SetConfigToData (cArrFName);
						SetDataToObject();
						ShowWin (WIN_MAIN);
						setCDKButtonboxHighlight (pbtnMain, A_REVERSE);
						activateCDKButtonbox (pbtnMain, NULL);
					}
				}
				else if (WIN_SAVE || WIN_SAVEAS)
				{
					FILE *pFile = fopen(cArrFName, "w+");
					if (!pFile)
						ShowWin (g_nWinState);
					else
					{
						SetObjectToData ();
						SetDataToConfig (pFile);
						fclose (pFile);
						strcpy (g_cArrFName, cArrFName);
						
						char cArrTemp[50];
						g_pcArrSuccMesg[0] = "<C> Successfully saved to :";
						snprintf (cArrTemp, 50, "<C> %s", g_cArrFName);
						g_pcArrSuccMesg[1] = copyChar (cArrTemp);
						setCDKLabelMessage (plblSuccMesgCon, g_pcArrSuccMesg, 2);
						ShowWin (WIN_SUCCMESG);
					}
				}
			}
			ShowWin (g_nWinState);
		}
		//文件名输入框优先级比列表框高
		struct stat stBuf;
		if (stat (g_ppcDirList[pselFile->currentItem], &stBuf) == -1)
		{
			setCDKButtonboxHighlight (pbtnFile, A_REVERSE);
			activateCDKButtonbox (pbtnFile, NULL);
		}
		if ((stBuf.st_mode & S_IFMT) == S_IFDIR)
		{
			chdir (g_ppcDirList[pselFile->currentItem]);
			getcwd (g_cArrFNameTemp, 256);
			ScanDirToSel (g_cArrFNameTemp, pselFile);
			ShowWin (g_nWinState);
		}
		else if ((stBuf.st_mode & S_IFMT) == S_IFREG)
		{
			if (WIN_OPEN == g_nWinState)
			{
				getcwd (g_cArrFNameTemp, 256);
				strcat (g_cArrFNameTemp, "/");
				strcat (g_cArrFNameTemp, g_ppcDirList[pselFile->currentItem]);
				strcpy (g_cArrFName, g_cArrFNameTemp);
				SetConfigToData (g_cArrFName);
				SetDataToObject();
				ShowWin (WIN_MAIN);
				setCDKButtonboxHighlight (pbtnMain, A_REVERSE);
				activateCDKButtonbox (pbtnMain, NULL);
			}
			else if (WIN_SAVE == g_nWinState || WIN_SAVEAS == g_nWinState)
			{
				FILE *pFile = fopen(g_ppcDirList[pselFile->currentItem], "w+");
				if (!pFile)
					ShowWin (g_nWinState);
				else
				{
					SetObjectToData ();
					SetDataToConfig (pFile);
					fclose (pFile);
					getcwd (g_cArrFName, 256);
					strcat (g_cArrFName, "/");
					strcat (g_cArrFName, g_ppcDirList[pselFile->currentItem]);
					
					char cArrTemp[50];
					g_pcArrSuccMesg[0] = "<C> Successfully saved to :";
					snprintf (cArrTemp, 50, "<C> %s", g_cArrFName);
					g_pcArrSuccMesg[1] = copyChar (cArrTemp);
					setCDKLabelMessage (plblSuccMesgCon, g_pcArrSuccMesg, 2);
					ShowWin (WIN_SUCCMESG);
				}
			}
		}
	}
	else if (1 == pbtnObject->currentButton)
	{
		ShowWin (WIN_MAIN);
		setCDKButtonboxHighlight (pbtnMain, A_REVERSE);
		activateCDKButtonbox (pbtnMain, NULL);
	}
}

void ProcessFileSel (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	struct stat stBuf;
	if (stat (g_ppcDirList[pselFile->currentItem], &stBuf) == -1)
	{
		setCDKButtonboxHighlight (pbtnFile, A_REVERSE);
		activateCDKButtonbox (pbtnFile, NULL);
	}
	if ((stBuf.st_mode & S_IFMT) == S_IFDIR)
	{
		chdir (g_ppcDirList[pselFile->currentItem]);
		getcwd (g_cArrFNameTemp, 256);
		ScanDirToSel (g_cArrFNameTemp, pselFile);
		ShowWin (g_nWinState);
	}
	else if ((stBuf.st_mode & S_IFMT) == S_IFREG)
	{
		if (WIN_OPEN == g_nWinState)
		{
			
			getcwd (g_cArrFNameTemp, 256);
			strcat (g_cArrFNameTemp, "/");
			strcat (g_cArrFNameTemp, g_ppcDirList[pselFile->currentItem]);
			strcpy (g_cArrFName, g_cArrFNameTemp);
			SetConfigToData (g_cArrFName);
			SetDataToObject();
			ShowWin (WIN_MAIN);
			setCDKButtonboxHighlight (pbtnMain, A_REVERSE);
			activateCDKButtonbox (pbtnMain, NULL);
		}
		else if (WIN_SAVE == g_nWinState || WIN_SAVEAS == g_nWinState)
		{
			FILE *pFile = fopen(g_ppcDirList[pselFile->currentItem], "w+");
			if (!pFile)
				ShowWin (g_nWinState);
			else
			{
				SetObjectToData ();
				SetDataToConfig (pFile);
				fclose (pFile);
				getcwd (g_cArrFName, 256);
				strcat (g_cArrFName, "/");
				strcat (g_cArrFName, g_ppcDirList[pselFile->currentItem]);

				char cArrTemp[50];
				g_pcArrSuccMesg[0] = "<C> Successfully saved to :";
				snprintf (cArrTemp, 50, "<C> %s", g_cArrFName);
				g_pcArrSuccMesg[1] = copyChar (cArrTemp);
				setCDKLabelMessage (plblSuccMesgCon, g_pcArrSuccMesg, 2);
				ShowWin (WIN_SUCCMESG);
			}
		}
	}
	activateCDKSelection (pselFile, NULL);
}

void ProcessMain (EObjectType cdktype, void *object, void *clientData, chtype key)
{

	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_DEFAULT == pbtnObject->currentButton)
	{
		SetDataValueDef();
		SetDataToObject();
		activateCDKButtonbox (pbtnMain, NULL);
	}
	else if (BUTTON_OPEN == pbtnObject->currentButton)
	{
		g_nWinState = WIN_OPEN;
		chdir (g_cArrFNameDef);
		ScanDirToSel (".", pselFile);
		ShowWin (WIN_OPEN);
	}
	else if (BUTTON_SAVE == pbtnObject->currentButton)
	{
		setCDKEntryValue (pentFile, NULL);
		FILE *pFile = fopen(g_cArrFName, "w+");
		if (!pFile)
		{
			g_nWinState = WIN_SAVE;
			chdir (g_cArrFNameDef);
			ScanDirToSel (".", pselFile);
			ShowWin (WIN_SAVE);
		}
		else
		{
			SetObjectToData();
			SetDataToConfig (pFile);
			fclose(pFile);

			char cArrTemp[50];
			g_pcArrSuccMesg[0] = "<C> Successfully saved to :";
			snprintf (cArrTemp, 50, "<C> %s", g_cArrFName);
			g_pcArrSuccMesg[1] = copyChar (cArrTemp);
			setCDKLabelMessage (plblSuccMesgCon, g_pcArrSuccMesg, 2);
			ShowWin (WIN_SUCCMESG);
		}
	}
	else if (BUTTON_SAVEAS == pbtnObject->currentButton)
	{
		g_nWinState = WIN_SAVEAS;
		chdir (g_cArrFNameDef);
		ScanDirToSel (".", pselFile);
		ShowWin (WIN_SAVEAS);
	}
	else if (BUTTON_EXIT == pbtnObject->currentButton)
	{
		ExitSys();
	}
}

void ProcessTick (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	char *arrTick[1];
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	CDKBUTTONBOX *pbtnClient = (CDKBUTTONBOX *)clientData;
	CDKBUTTONBOX *plblObject;
	if (pbtnObject == pbtnLinkGrpSubDbl)
	{
		if (TICK_UNSELECTED == nLinkGrpSubDbl)
		{
			arrTick[0] = "</24><#DI><!24>";
			nLinkGrpSubDbl = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			nLinkGrpSubDbl = TICK_UNSELECTED;
		}
		plblObject = plblLinkGrpSubDbl;
	}
	else if (pbtnObject == pbtnLinkGrpSubDef)
	{
		if (TICK_UNSELECTED == nLinkGrpSubDef)
		{
			arrTick[0] = "</24><#DI><!24>C";
			nLinkGrpSubDef = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			nLinkGrpSubDef = TICK_UNSELECTED;
		}
		plblObject = plblLinkGrpSubDef;
	}
	else if (pbtnObject == pbtnDpcSubDir)
	{
		if (TICK_UNSELECTED == nDpcSubDir || TICK_SELECTED == nDpcSubPre)
		{
			arrTick[0] = "<#DI>";
			setCDKLabelMessage (plblDpcSubPre, arrTick, 1);
			eraseCDKTemplate (ptmpDpcSubSp);
			arrTick[0] = "</24><#DI><!24>";
			nDpcSubDir = TICK_SELECTED;
			nDpcSubPre = TICK_UNSELECTED;
			plblObject = plblDpcSubDir;
		}
		else
			activateCDKButtonbox (pbtnDpcSubDir, NULL);

	}
	else if (pbtnObject == pbtnDpcSubPre)
	{
		if (TICK_UNSELECTED == nDpcSubPre || TICK_SELECTED == nDpcSubDir)
		{
			arrTick[0] = "<#DI>";
			setCDKLabelMessage (plblDpcSubDir, arrTick, 1);
			drawCDKTemplate (ptmpDpcSubSp, FALSE);
			arrTick[0] = "</24><#DI><!24>";
			nDpcSubPre = TICK_SELECTED;
			nDpcSubDir = TICK_UNSELECTED;
			plblObject = plblDpcSubPre;
		}
		else
			activateCDKButtonbox (pbtnDpcSubPre, NULL);

	}
	else if (pbtnObject == pbtnSendSnt)
	{
		if (TICK_UNSELECTED == stSs7SystemConfig.nSendSnt)
		{
			arrTick[0] = "</24><#DI><!24>";
			stSs7SystemConfig.nSendSnt = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			stSs7SystemConfig.nSendSnt = TICK_UNSELECTED;
		}
		plblObject = plblSendSnt;
	}
	else if (pbtnObject == pbtnGateWay)
	{
		if (TICK_UNSELECTED == stSs7SystemConfig.nConfigAsGateway)
		{
			arrTick[0] = "</24><#DI><!24>";
			stSs7SystemConfig.nConfigAsGateway = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			stSs7SystemConfig.nConfigAsGateway = TICK_UNSELECTED;
		}
		plblObject = plblGateWay;
	}
	/***start***added by tlg for Q5313-40**2012.2.14****/
	
	else if (pbtnObject == pbtnMSU)
	{
		if (TICK_UNSELECTED == stSs7SystemConfig.MSU)
		{
			arrTick[0] = "</24><#DI><!24>";
			stSs7SystemConfig.MSU = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			stSs7SystemConfig.MSU = TICK_UNSELECTED;
		}
		plblObject = plblMSU;
	}
	
	else if (pbtnObject == pbtnSNT)
	{
		if (TICK_UNSELECTED == stSs7SystemConfig.SNT)
		{
			arrTick[0] = "</24><#DI><!24>";
			stSs7SystemConfig.SNT = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			stSs7SystemConfig.SNT = TICK_UNSELECTED;
		}
		plblObject = plblSNT;
	}
	
	else if (pbtnObject == pbtnSNM)
	{
		if (TICK_UNSELECTED == stSs7SystemConfig.SNM)
		{
			arrTick[0] = "</24><#DI><!24>";
			stSs7SystemConfig.SNM = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			stSs7SystemConfig.SNM = TICK_UNSELECTED;
		}
		plblObject = plblSNM;
	}

	else if (pbtnObject == pbtnAutoTranslate)
	{
		if (TICK_UNSELECTED == stSs7SystemConfig.AutoTranslate)
		{
			arrTick[0] = "</24><#DI><!24>";
			stSs7SystemConfig.AutoTranslate = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			stSs7SystemConfig.AutoTranslate = TICK_UNSELECTED;
		}
		plblObject = plblAutoTranslate;
	}
	
	else if (pbtnObject == pbtnLinkStatus)
	{
		if (TICK_UNSELECTED == stSs7SystemConfig.LinkStatus)
		{
			arrTick[0] = "</24><#DI><!24>";
			stSs7SystemConfig.LinkStatus = TICK_SELECTED;
		}
		else
		{
			arrTick[0] = "<#DI>";
			stSs7SystemConfig.LinkStatus = TICK_UNSELECTED;
		}
		plblObject = plblLinkStatus;
	}
	/***end***added by tlg for Q5313-40**2012.2.14*****/

	setCDKLabelMessage (plblObject, arrTick, 1);
	activateCDKButtonbox (pbtnObject, NULL);
	return;
}

void ProcessEorMesg (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_OK == pbtnObject->currentButton)
	{
		ShowWin (WIN_MAIN);
		if (clientData == pentCic)
		{
			cleanCDKEntry (pentCic);
			activateCDKEntry (pentCic, NULL);
		}
		else
		{
			CDKBUTTONBOX *pbtnClientData = (CDKBUTTONBOX *)clientData;
			setCDKButtonboxHighlight (pbtnClientData, A_REVERSE);
			activateCDKButtonbox (pbtnClientData, NULL);
		}
	}
}

void ProcessSuccMesg (EObjectType cdktype, void *object, void *clientData, chtype key)
{
	CDKBUTTONBOX *pbtnObject = (CDKBUTTONBOX *)object;
	if (BUTTON_OK == pbtnObject->currentButton)
	{
		ShowWin (WIN_MAIN);
		setCDKButtonboxHighlight (pbtnMain, A_REVERSE);
		activateCDKButtonbox (pbtnMain, NULL);
	}
}

void SetTmpOpc()
{
	char cArrStdOpc[MAX_POINTCODE_LEN]= "";
	while(ptmpOpc->info[0] != '\0')
		injectCDKTemplate (ptmpOpc, KEY_BACKSPACE);
	FormatSimpToStd(stSs7SystemConfig.cArrOpc, cArrStdOpc, POINT_TWO);
	setCDKTemplateValue (ptmpOpc, cArrStdOpc);
	drawCDKTemplate (ptmpOpc, FALSE);
}

void SetTmpServer1Ip()
{
	char cArrStdIp[MAX_IP_LEN];
	char Temp_ArrServerIp[MAX_IP_LEN];
	while(ptmpServer1Ip->info[0] != '\0')
		injectCDKTemplate (ptmpServer1Ip, KEY_BACKSPACE);
	strcpy(Temp_ArrServerIp,stSs7SystemConfig.cArrServerIp);
	FormatSimpToStd(Temp_ArrServerIp, cArrStdIp, POINT_THREE);
	setCDKTemplateValue (ptmpServer1Ip, cArrStdIp);
}

void SetTmpServer2Ip()
{
	while(ptmpServer2Ip->info[0] != '\0')
		injectCDKTemplate (ptmpServer2Ip, KEY_BACKSPACE);
	if ('\0' == stSs7SystemConfig.cArrSecondServerIp[0])
		return;
	else
	{
		char cArrStdIp[MAX_IP_LEN];
		FormatSimpToStd(stSs7SystemConfig.cArrSecondServerIp, cArrStdIp, POINT_THREE);
		setCDKTemplateValue (ptmpServer2Ip, cArrStdIp);
	}
}

void SetItemCodingStd()
{
	int nI = pitemCodingStd->itemCount;
	while (nI >= 0)
	{
		if (!strcmp (stSs7SystemConfig.cArrSpCodeLen, arrCodingStd[nI]))
		{
			setCDKItemlistCurrentItem (pitemCodingStd, nI);
			drawCDKItemlistField (pitemCodingStd);
		}
		nI = nI - 1;
	}
}

void SetSelClient()
{
	int nI = 0;
	char cArrContent[100];
	while (nI < stSs7SystemConfig.nMaxSs7Client)
	{
		FormatClientList (cArrContent, nI, &stSs7ClientInfo);
		arrClientList[nI] = copyChar(cArrContent);
		nI = nI + 1;
	}

	setCDKSelectionItems (pselClient, arrClientList, stSs7SystemConfig.nMaxSs7Client);
	drawCDKSelection (pselClient, TRUE);
}

void SetSelLink()
{
	int nI = 0;
	char cArrContent[100];
	while (nI < stSs7SystemConfig.nMaxSs7Pcm)
	{
		FormatLinkList (cArrContent, nI, &stSs7PcmLinkInfo);
		arrLinkList[nI] = copyChar(cArrContent);
		nI = nI + 1;
	}
	setCDKSelectionItems (pselLink, arrLinkList, stSs7SystemConfig.nMaxSs7Pcm);
	drawCDKSelection (pselLink, TRUE);
}

void SetSelLinkGrp()
{
	int nI = 0;
	char cArrContent[100];
	while (nI < stSs7SystemConfig.nMaxLinkSet)
	{
		FormatLinkGrpList (cArrContent, nI, &stLinkSetInfo);
		arrLinkGrpList[nI] = copyChar(cArrContent);
		nI = nI + 1;
	}
	setCDKSelectionItems (pselLinkGrp, arrLinkGrpList, stSs7SystemConfig.nMaxLinkSet);
	drawCDKSelection (pselLinkGrp, TRUE);
}

void SetSelDpc()
{
	int nI = 0;
	char cArrContent[100];
	while (nI < stSs7SystemConfig.nMaxDpc)
	{
		FormatDpcList (cArrContent, nI, &stDpcInfo);
		arrDpcList[nI] = copyChar(cArrContent);
		nI = nI + 1;
	}
	setCDKSelectionItems (pselDpc, arrDpcList, stSs7SystemConfig.nMaxDpc);
	drawCDKSelection (pselDpc, TRUE);
}

void SetSelCic()
{
	int nI = 0;
	char cArrContent[150];
	
	if (TAB_TUPCIC == g_nCurrentTab)
	{
		while (nI < stSs7SystemConfig.nMaxTupRouter)
		{
			FormatCicList (cArrContent, nI, &stTupRouter, &stDpcInfo);
			arrTupCicList[nI] = copyChar (cArrContent);
			nI = nI + 1;
		}
		setCDKSelectionItems (pselCic, arrTupCicList, stSs7SystemConfig.nMaxTupRouter);
	}
	else if (TAB_ISUPCIC == g_nCurrentTab)
	{
		while (nI < stSs7SystemConfig.nMaxIsupRouter)
		{
			FormatCicList (cArrContent, nI, &stIsupRouter, &stDpcInfo);
			arrIsupCicList[nI] = copyChar (cArrContent);
			nI = nI + 1;
		}
		setCDKSelectionItems (pselCic, arrIsupCicList, stSs7SystemConfig.nMaxIsupRouter);
	}
	
	if (pselCic->listSize == 0)
	{
		//保证selection组件至少存在一项，解决组件激活时内部响应慢
		char *arrTemp[1] = {""};
		setCDKSelectionItems (pselCic, arrTemp, 1);
		setCDKSelectionHighlight (pselCic, A_NORMAL);
	}
	else
		setCDKSelectionHighlight (pselCic, A_REVERSE);
	drawCDKSelection (pselCic, TRUE);
}

void SetLblGateWay()
{
	char *arrTick[1];
	if (TICK_SELECTED == stSs7SystemConfig.nConfigAsGateway)
		arrTick[0] = "</24><#DI><!24>";
	else
		arrTick[0] = "<#DI>";
	setCDKLabelMessage (plblGateWay, arrTick, 1);
	eraseCDKLabel (plblGateWay);
	drawCDKLabel (plblGateWay, FALSE);
}

void SetLblSendSnt()
{
	char *arrTick[1];
	if (TICK_SELECTED == stSs7SystemConfig.nSendSnt)
		arrTick[0] = "</24><#DI><!24>";
	else
		arrTick[0] = "<#DI>";
	setCDKLabelMessage (plblSendSnt, arrTick, 1);
	eraseCDKLabel (plblSendSnt);
	drawCDKLabel (plblSendSnt, FALSE);
}

/***start***added by tlg for Q5313-40**2012.2.14****/
void SetLblLog()
{	
	char *arrTick[1];
	if (TICK_SELECTED == stSs7SystemConfig.MSU)
		arrTick[0] = "</24><#DI><!24>";
	else
		arrTick[0] = "<#DI>";
	setCDKLabelMessage (plblMSU, arrTick, 1);
	eraseCDKLabel (plblMSU);
	drawCDKLabel (plblMSU, FALSE);

    if (TICK_SELECTED == stSs7SystemConfig.SNT)
        arrTick[0] = "</24><#DI><!24>";
    else
        arrTick[0] = "<#DI>";
    setCDKLabelMessage (plblSNT, arrTick, 1);
    eraseCDKLabel (plblSNT);
    drawCDKLabel (plblSNT, FALSE);

    if (TICK_SELECTED == stSs7SystemConfig.SNM)
        arrTick[0] = "</24><#DI><!24>";
    else
        arrTick[0] = "<#DI>";
    setCDKLabelMessage (plblSNM, arrTick, 1);
    eraseCDKLabel (plblSNM);
    drawCDKLabel (plblSNM, FALSE);

    if (TICK_SELECTED == stSs7SystemConfig.AutoTranslate)
        arrTick[0] = "</24><#DI><!24>";
    else
        arrTick[0] = "<#DI>";
    setCDKLabelMessage (plblAutoTranslate, arrTick, 1);
    eraseCDKLabel (plblAutoTranslate);
    drawCDKLabel (plblAutoTranslate, FALSE);

    if (TICK_SELECTED == stSs7SystemConfig.LinkStatus)
        arrTick[0] = "</24><#DI><!24>";
    else
        arrTick[0] = "<#DI>";
    setCDKLabelMessage (plblLinkStatus, arrTick, 1);
    eraseCDKLabel (plblLinkStatus);
    drawCDKLabel (plblLinkStatus, FALSE);

}
/***end***added by tlg for Q5313-40**2012.2.14****/

void SetEntCic()
{
	if (stSs7SystemConfig.nDefaultTupRouterClientIpId  < 0)
		setCDKEntryValue (pentCic, "-1");
	else
	{
		char cArrTemp[5];
		snprintf (cArrTemp, 5, "%d", stSs7SystemConfig.nDefaultTupRouterClientIpId);
		setCDKEntryValue (pentCic, cArrTemp);
	}
	drawCDKEntry (pentCic, FALSE);
}


void ShowWin (int nIndex)
{
	char *arrBtnOpenCancel[] = {"Open", "Cancel"};
	char *arrBtnSaveCancel[] = {"Save", "Cancel"};
	show_panel (arrPan[nIndex]);
	update_panels();
	doupdate();
	refreshCDKScreen (pscrMain);
	switch (nIndex)
	{
	case WIN_CLIENT:
	setCDKButtonboxHighlight (pbtnClient, A_NORMAL);
	eraseCDKButtonbox (pbtnClient);
	drawCDKButtonboxButtons (pbtnClient);
	setCDKButtonboxHighlight (pbtnClientSub, A_NORMAL);
	refreshCDKScreen (pscrClientSub);
	activateCDKTemplate (ptmpClientIPSub, NULL);
	break;
	case WIN_EORMESG:
	refreshCDKScreen (pscrEorMesg);
	activateCDKButtonbox (pbtnEorMesg, NULL);
	break;
	case WIN_SUCCMESG:
	refreshCDKScreen (pscrSuccMesg);
	activateCDKButtonbox (pbtnSuccMesg, NULL);
	break;
	case WIN_LINK:
	setCDKButtonboxHighlight (pbtnLink, A_NORMAL);
	eraseCDKButtonbox (pbtnLink);
	drawCDKButtonboxButtons (pbtnLink);
	setCDKButtonboxHighlight (pbtnLinkSub, A_NORMAL);
	refreshCDKScreen (pscrLinkSub);
	activateCDKTemplate (ptmpLinkSubClt, NULL);
	break;
	case WIN_LINKGRP:
	setCDKButtonboxHighlight (pbtnLinkGrp, A_NORMAL);
	eraseCDKButtonbox (pbtnLink);
	drawCDKButtonboxButtons (pbtnLink);
	setCDKButtonboxHighlight (pbtnLinkGrpSub, A_NORMAL);
	refreshCDKScreen (pscrLinkGrpSub);
	activateCDKTemplate (ptmpLinkGrpSubLink1, NULL);
	break;
	case WIN_DPC:
	setCDKButtonboxHighlight (pbtnDpc, A_NORMAL);
	eraseCDKButtonbox (pbtnDpc);
	drawCDKButtonboxButtons (pbtnDpc);
	setCDKButtonboxHighlight (pbtnDpcSub, A_NORMAL);
	setCDKButtonboxHighlight (pbtnDpcSubDir, A_REVERSE);
	refreshCDKScreen (pscrDpcSub);
	if (TICK_SELECTED == nDpcSubDir || TICK_UNSELECTED == nDpcSubPre)
		eraseCDKTemplate (ptmpDpcSubSp);
	else
		drawCDKTemplate (ptmpDpcSubSp, FALSE);
	activateCDKButtonbox (pbtnDpcSubDir, NULL);
	break;
	case WIN_CIC:
	show_panel (arrPan[nIndex]);
	update_panels();
	doupdate();
	setCDKButtonboxHighlight (pbtnCic, A_NORMAL);
	eraseCDKButtonbox (pbtnCic);
	drawCDKButtonboxButtons (pbtnCic);
	setCDKButtonboxHighlight (pbtnCicSub, A_NORMAL);
	refreshCDKScreen (pscrCicSub);
	activateCDKTemplate (ptmpCicSubDpc, NULL);
	break;
	case WIN_OPEN:
	destroyCDKButtonbox (pbtnFile);
	pbtnFile = newCDKButtonbox (pscrFile, BTN_FILE_XPOS, BTN_FILE_YPOS, BTN_FILE_HEIGHT, BTN_FILE_WIDTH, BTN_FILE_TTL_INFO, 1, 2, arrBtnOpenCancel, 2, A_REVERSE, FALSE, FALSE);
	bindCDKObject (vBUTTONBOX, pbtnFile, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnFile, KEY_RETURN, ProcessFile, NULL);
	setCDKButtonboxPreProcess (pbtnFile, PreProBtnFile, NULL);

	show_panel (arrPan[nIndex]);
	update_panels();
	doupdate();
	setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
	eraseCDKButtonbox (pbtnMain);
	drawCDKButtonboxButtons (pbtnMain);
	setCDKButtonboxHighlight (pbtnFile, A_NORMAL);
	refreshCDKScreen (pscrFile);
	eraseCDKLabel (plblFileSave);
	eraseCDKLabel (plblFileSaveAs);
	drawCDKLabel (plblFileOpen, TRUE);
	drawCDKEntry (pentFile, FALSE);
	drawCDKButtonbox (pbtnFile, FALSE);
	activateCDKSelection (pselFile, NULL);	
	break;
	case WIN_SAVE:
	destroyCDKButtonbox (pbtnFile);
	pbtnFile = newCDKButtonbox (pscrFile, BTN_FILE_XPOS, BTN_FILE_YPOS, BTN_FILE_HEIGHT, BTN_FILE_WIDTH, BTN_FILE_TTL_INFO, 1, 2, arrBtnSaveCancel, 2, A_REVERSE, FALSE, FALSE);
	bindCDKObject (vBUTTONBOX, pbtnFile, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnFile, KEY_RETURN, ProcessFile, NULL);
	setCDKButtonboxPreProcess (pbtnFile, PreProBtnFile, NULL);

	show_panel (arrPan[nIndex]);
	update_panels();
	doupdate();
	setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
	eraseCDKButtonbox (pbtnMain);
	drawCDKButtonboxButtons (pbtnMain);
	setCDKButtonboxHighlight (pbtnFile, A_NORMAL);
	refreshCDKScreen (pscrFile);
	eraseCDKLabel (plblFileOpen);
	eraseCDKLabel (plblFileSaveAs);
	drawCDKLabel (plblFileSave, TRUE);
	drawCDKEntry (pentFile, FALSE);
	drawCDKButtonbox (pbtnFile, FALSE);
	activateCDKSelection (pselFile, NULL);	
	break;
	case WIN_SAVEAS:
	destroyCDKButtonbox (pbtnFile);
	pbtnFile = newCDKButtonbox (pscrFile, BTN_FILE_XPOS, BTN_FILE_YPOS, BTN_FILE_HEIGHT, BTN_FILE_WIDTH, BTN_FILE_TTL_INFO, 1, 2, arrBtnSaveCancel, 2, A_REVERSE, FALSE, FALSE);
	bindCDKObject (vBUTTONBOX, pbtnFile, KEY_ESC, ForbidResponse, NULL);
	bindCDKObject (vBUTTONBOX, pbtnFile, KEY_RETURN, ProcessFile, NULL);
	setCDKButtonboxPreProcess (pbtnFile, PreProBtnFile, NULL);

	show_panel (arrPan[nIndex]);
	update_panels();
	doupdate();
	setCDKButtonboxHighlight (pbtnMain, A_NORMAL);
	eraseCDKButtonbox (pbtnMain);
	drawCDKButtonboxButtons (pbtnMain);
	setCDKButtonboxHighlight (pbtnFile, A_NORMAL);
	refreshCDKScreen (pscrFile);
	eraseCDKLabel (plblFileOpen);
	eraseCDKLabel (plblFileSave);
	drawCDKLabel (plblFileSaveAs, TRUE);
	drawCDKEntry (pentFile, FALSE);
	drawCDKButtonbox (pbtnFile, FALSE);
	activateCDKSelection (pselFile, NULL);	
	break;
	case WIN_MAIN:
	refreshCDKScreen (pscrMain);
	break;
	default:
	break;
	}
}

void SetSelectionItems(CDKSELECTION *pSel, char *pcArrList[], int nSize)
{
	if (NULL == pSel)
		return;
	if (nSize <= 0)
	{
		char *arrTemp[1] = {""};
		setCDKSelectionItems (pSel, arrTemp, 1);
		setCDKSelectionHighlight (pSel, A_NORMAL);
	}
	else
		setCDKSelectionItems (pSel, pcArrList, nSize);
}

void Tick (CDKLABEL *label, int n)
{
	char *arrTick[1];
	if (TICK_SELECTED == n)
		arrTick[0] = "</24><#DI><!24>";
	else
		arrTick[0] = "<#DI>";
	setCDKLabelMessage (label, arrTick, 1);
}

//Ipg格式为*********, len表示标准格式的长度,不包括"."（例如9、12）
boolean IsIPError(char *pNumIP, int nPoint)
{
	int nLen = (nPoint + 1) * 3;
	if (pNumIP == NULL || !(strcasecmp (pNumIP, "")))
		return TRUE;
	if (strlen (pNumIP) <= nLen - 3)
		return TRUE;
	return FALSE;
}

boolean IsSelectionEmpty(CDKSELECTION *pSel)
{
	//判断selection内容是否为空
	/*char *arrTemp[1];
	if (1 == pSel->listSize)
	{
		getCDKSelectionItems (pselClient, arrTemp);
		if (!strcasecmp (arrTemp[0], ""))
			return TRUE;
	}*/
	/*if (A_REVERSE == getCDKSelectionHighlight (pSel))
		return FALSE;
	else
		return TRUE;*/
	if (1 == pSel->listSize)
	{
		char *pcArrList[1];
		getCDKSelectionItems (pSel, pcArrList);
		if (0 == strcmp (pcArrList[0], ""))
			return TRUE;
	}
	return FALSE;
}

//org格式为"IP[0],PCM[0]"
//返回值为TURE时，表示获得成功，反之失败
boolean GetIpPcm (const char *org, int *nIp, int *nPcm)
{
	char *c1, *c2;
	if (!(c1 = strchr (org, '[')))
		return FALSE;
	c1 = c1 + 1;
	*nIp = 0;
	*nPcm = 0;
	while (']' != *c1)
	{
		if( (*c1) < '0'|| (*c1) > '9')
			return FALSE;
		*nIp = (*nIp) * 10 + *c1 - '0';
		c1 = c1 + 1;
	}
	c2 = c1 + 1;
	if (!(c1 = strchr (c2, '[')))
		return FALSE;
	c1 = c1 + 1;
	while (']' != *c1)
	{
		if (*c1 < '0' || *c1 > '9')
			return FALSE;
		*nPcm = (*nPcm) * 10 + *c1 - '0';
		c1 = c1 + 1;
	}
	return TRUE;
}

//org格式为IP[1],LocalPCM[2]
boolean GetTupRouter (const char *org, int *nIp, int *nPcm)
{
	char *c1;
	if (-1 == (*nIp = GetIndex (org)))
		return FALSE;
	if (!(c1 = strchr (org, ',')))
		return FALSE;
	if (-1 == (*nPcm = GetIndex (c1)))
		return FALSE;
	return TRUE;
}

//org格式为1.1.1,LinkSet[1]
boolean GetDpcInfo (char *org, int *nLinkGrp, char *pStpSimp)
{
	char *c1;
	if (!(c1 = strchr (org, ',')))
		return FALSE;
	*c1 = '\0';
	snprintf (pStpSimp, MAX_POINTCODE_LEN, org);
	*c1 = ',';
	if (-1 == (*nLinkGrp = GetIndex (c1)))
		return FALSE;
	return TRUE;	
}

//org格式为1.1.1,LinkSet[1]
boolean GetUpDpcInfo (char *org, int *nLinkGrp, char *pSpSimp, int len)
{
	char *c1;
	if (!(c1 = strchr (org, ',')))
		return FALSE;
	*c1 = '\0';
	snprintf (pSpSimp, len, org);
	*c1 = ',';
	if (-1 == (*nLinkGrp = GetIndex (c1)))
		return FALSE;
	return TRUE;	
}
	int nArrPcmLink[2];
	int nPcmLinkCount;
	bool bDefaultOpc;
	char cArrOpc[MAX_POINTCODE_LEN];
//org格式为Ss7PcmLink[0]+Ss7PcmLink[1],1.1.1
//boolean GetLinkSetInfo(const char *org, int *nLink1, int *nLink2, char *pOpcSimp)
boolean GetLinkSetInfo(const char *org, LINKSETINFO *pstLinkSetInfo)
{
	char *c1, *c2;
	if ( -1 == (pstLinkSetInfo->nArrPcmLink[0] = GetIndex (org)))
		return FALSE;
	if (!(c1 = strchr (org, '+')))
		pstLinkSetInfo->nPcmLinkCount = 1;
	else if (-1 == (pstLinkSetInfo->nArrPcmLink[1] = GetIndex (c1)))
		return FALSE;
	else
		pstLinkSetInfo->nPcmLinkCount = 2;
	if (!(c1 = strchr (org, ',')))
	{
		pstLinkSetInfo->bDefaultOpc = TRUE;
		pstLinkSetInfo->cArrOpc[0] = '\0';
	}
	else
	{
		c1 = c1 + 1;
		snprintf (pstLinkSetInfo->cArrOpc, MAX_POINTCODE_LEN, c1);
		pstLinkSetInfo->bDefaultOpc = FALSE;
	}
	return TRUE;
}

//获取下标整数，格式为[10]
int GetIndex(const char *org)
{
	char *c1;
	int n = 0;
	if (!(c1 = strchr (org, '[')))
		return -1;

	c1 = c1 + 1;
	while (']' != *c1 && '\0' != *c1)
	{
		if( (*c1) < '0'|| (*c1) > '9')
			return -1;
		n = n * 10 + *c1 - '0';
		c1 = c1 + 1;
	}
	if ('\0' == *c1)
		return -1;
	else
		return n;
}

boolean GetTmpValueToInt (const char *org, int *tag)
{
	char *c1;
	c1 = org;
	*tag = 0;
	while ((*c1) != '\0')
	{
		if (*c1 < '0' || *c1 > '9')
			return FALSE;
		*tag = (*tag) * 10 + *c1 - '0';
		c1 = c1 + 1;
	}
	return TRUE;
}

//对类似于IP地址的字符串进行格式转化，将******转化成***.***
void FormatNumToSimp(char * org, char *tag, int nPoint)
{
	int nI = 0, nJ = 0, nZero = 0;
	int nLen = (nPoint + 1) * 3;
	boolean bPoint = TRUE;
	while (org[nI] != '\0' && nI < nLen)
	{
		if (nI % 3 == 0 && nI != 0)
		{
			tag[nJ] = '.';
			nJ = nJ + 1;
			bPoint = TRUE;
			nZero = 0;
		}
		if (bPoint && org[nI] == '0' && nZero < 2)
		{
			nI = nI + 1;
			nZero = nZero + 1;
			continue;
		}
		tag[nJ] = org[nI];
		nI = nI + 1;
		nJ = nJ + 1;
		bPoint = FALSE;
		nZero = 0;
	}
	if (nZero > 0)
	{
		tag[nJ] = '0';
		nJ = nJ + 1;
	}
	tag[nJ] = '\0';
}

//对类似于IP地址的字符串进行格式转化，将*.**.***转化成***.***.***
void FormatSimpToStd(const char *org ,char *tag, int nPoint)
{
	int nI = 0, nJ = 0;
	int nLen = (nPoint + 1) * 3 + nPoint;
	tag[nLen] = '\0';
	nI = strlen (org) - 1;
	nJ = nLen - 1;
	while (nI >= 0)
	{
		if (org[nI] != '.')
		{
			tag[nJ] = org[nI];		
			nJ = nJ - 1;
			nI = nI - 1;
			continue;
		}
		else
		{
			if ( 0 == (nJ + 1) % 4)
			{
				tag[nJ] = '.';
				nJ = nJ - 1;
				nI = nI - 1;
				continue;
			}
			else
			{
				tag[nJ] = '0';
				nJ = nJ - 1;
				continue;
			}
		}
	}
	
	while (nJ >= 0 && strlen(org) > 0)//nI>=0保证org为空时不进行格式转化
	{
		tag[nJ] = '0';
		nJ = nJ - 1;
	}
}

void FormatCicList (char *arrContent[], int nIndex, TUPROUTER *pTupRouter, DPCINFO *pDpcInfo)
{
	char arrTemp[50];
	int nLen = 50;
	arrContent[0] = '\0';
	snprintf (arrTemp, nLen, " %d                   ", nIndex);
	strncat (arrContent, arrTemp, 11);
	snprintf (arrTemp, nLen , "%d                  ", pTupRouter[nIndex].nDpc);
	strncat (arrContent, arrTemp, 11);
	snprintf (arrTemp, nLen , "%d                  ", pTupRouter[nIndex].nCicPcm);
	strncat (arrContent, arrTemp, 12);
	snprintf (arrTemp, nLen , "%d-%d                  ", pTupRouter[nIndex].nCicPcm * 32, (pTupRouter[nIndex].nCicPcm + 1) * 32 - 1);
	strncat (arrContent, arrTemp, 14);
	snprintf (arrTemp, nLen, "IP [%d]:PCM [%d]                                            ", pTupRouter[nIndex].nIp, pTupRouter[nIndex].nPcm);
	strncat (arrContent, arrTemp,25);
	snprintf (arrTemp, nLen, "%s                               ", pDpcInfo[pTupRouter[nIndex].nDpc].cArrSp);
	strncat (arrContent, arrTemp, 15);
	if (!strcmp (pDpcInfo[pTupRouter[nIndex].nDpc].cArrStp, pDpcInfo[pTupRouter[nIndex].nDpc].cArrSp))
		snprintf (arrTemp, nLen, "none                               ");
	else
		snprintf (arrTemp, nLen, "%s                               ", pDpcInfo[pTupRouter[nIndex].nDpc].cArrStp);
	strncat (arrContent, arrTemp, 15);
}

void FormatClientList (char *arrContent[], int nIndex, SS7CLIENTINFO *pSs7ClientInfo)
{
	char arrTemp[50];
	int nLen = 50;
	arrContent[0] = '\0';
	snprintf (arrTemp, nLen, "  %d                  ", nIndex);
	strncat (arrContent, arrTemp, 8);
	snprintf (arrTemp, nLen, "%s                    ", pSs7ClientInfo[nIndex].cArrIp);
	strncat (arrContent, arrTemp, 18);
}

void FormatLinkList (char *arrContent[], int nIndex, SS7PCMLINKINFO *pSs7PcmLinkInfo)
{
	char arrTemp[50];
	int nLen = 50;
	arrContent[0] = '\0';
	snprintf (arrTemp, nLen, "  %d                  ", nIndex);
	strncat (arrContent, arrTemp, 9);
	snprintf (arrTemp, nLen, "IP [%d]:PCM [%d]                 ", pSs7PcmLinkInfo[nIndex].nIp, pSs7PcmLinkInfo[nIndex].nPcm);
	strncat (arrContent, arrTemp, 17);	
}

void FormatLinkGrpList (char *arrContent[], int nIndex, LINKSETINFO *pstLinkSetInfo)
{
	char arrTemp[50];
	int nLen = 50;
	arrContent[0] = '\0';
	snprintf (arrTemp, nLen, "  %d                  ", nIndex);
	strncat (arrContent, arrTemp, 8);
	if (1 == pstLinkSetInfo[nIndex].nPcmLinkCount)
		snprintf (arrTemp, nLen, "%d                     ", pstLinkSetInfo[nIndex].nArrPcmLink[0]);
	else if (2 == pstLinkSetInfo[nIndex].nPcmLinkCount)
		snprintf (arrTemp, nLen, "%d,%d                     ", pstLinkSetInfo[nIndex].nArrPcmLink[0], pstLinkSetInfo[nIndex].nArrPcmLink[1]);
	strncat (arrContent, arrTemp, 12);

	if (pstLinkSetInfo[nIndex].bDefaultOpc)
		snprintf (arrTemp, nLen, "default             ");
	else
		snprintf (arrTemp, nLen, "%s                   ", pstLinkSetInfo[nIndex].cArrOpc);
	strncat (arrContent, arrTemp, 11);
}

void FormatDpcList (char *arrContent[], int nIndex, DPCINFO *pstDpcInfo)
{
	char arrTemp[50];
	int nLen = 50;
	arrContent[0] = '\0';
	snprintf (arrTemp, nLen, "  %d                  ", nIndex);
	strncat (arrContent, arrTemp, 6);

	if (!(strcasecmp (pstDpcInfo[nIndex].cArrStp, pstDpcInfo[nIndex].cArrSp)))
		snprintf (arrTemp, nLen, "straight link                     ");
	else
		snprintf (arrTemp, nLen, "%s                     ", pstDpcInfo[nIndex].cArrStp);
	strncat (arrContent, arrTemp, 15);
	snprintf (arrTemp, nLen, "%s                     ", pstDpcInfo[nIndex].cArrSp);
	strncat (arrContent, arrTemp, 15);
	snprintf (arrTemp, nLen, "%d                     ", pstDpcInfo[nIndex].nLinkGrp);
	strncat (arrContent, arrTemp, 5);
}

void SetlblCicSubCic(int nCicPcm)
{
	char *arrTemp[1], arrContent[50];
	snprintf (arrContent, MAX_TEMP_LENGTH, FORMAT_CIC_RANGE, nCicPcm * 32, (nCicPcm + 1) * 32 - 1);
	arrTemp[0] = copyChar (arrContent);
	setCDKLabelMessage ( plblCicSubCic, arrTemp, 1);
}

void ScanDirToSel (char *pcFName, CDKSELECTION *psel)
{
	struct dirent **namelist;
	int nNum;
	nNum = scandir (pcFName, &namelist, 0, alphasort);
	if (nNum > 0)
	{
		int nI = 0, nCount = 0;
		struct stat stBuf;
		free (g_ppcDirList);
		g_ppcDirList = (char *)calloc (nNum, sizeof (char *));
		while (nI < nNum)
		{	
			if (!strcmp (namelist[nI]->d_name, ".") || !strcmp (namelist[nI]->d_name, ".."))
			{
				g_ppcDirList[nCount] = copyChar (namelist[nI]->d_name);
				nCount = nCount + 1;
				nI = nI + 1;
				continue;
			}
			if (namelist[nI]->d_name[0] == '.' || (stat (namelist[nI]->d_name, &stBuf) == -1))
			{
				nI = nI + 1;
				continue;
			}
			if ((stBuf.st_mode & S_IFMT) == S_IFDIR)
			{
				g_ppcDirList[nCount] = copyChar (namelist[nI]->d_name);
				nCount = nCount + 1;
			}
			else if ((stBuf.st_mode & S_IFMT) == S_IFREG)
			{
				char *pc;
				pc = strchr (namelist[nI]->d_name, '.');
				if (pc != NULL && 0 == strcasecmp (pc, ".ini"))
				{
					g_ppcDirList[nCount] = copyChar (namelist[nI]->d_name);
					nCount = nCount + 1;
				}
			}

			nI = nI + 1;
		}
		setCDKSelectionItems (pselFile, g_ppcDirList, nCount);
		free (namelist);
	}
}

static void set_colors(WINDOW *pWin, int nPair, int nForeground, int nBackground)
{
	if (has_colors()) {
		if (nPair > COLOR_PAIRS)
		nPair = COLOR_PAIRS;
		init_pair(nPair, nForeground, nBackground);
		wattrset(pWin, COLOR_PAIR(nPair));
	}
}

static chtype use_colors(WINDOW *pWin, int nPair, chtype nAttrs)
{
	if (has_colors())
	{
		if (nPair > COLOR_PAIRS)
		nPair = COLOR_PAIRS;
		nAttrs |= COLOR_PAIR(nPair);
	}
	wattrset(pWin, nAttrs);
	return nAttrs;
}

long GetPrivateProfileString(char* lpAppName,char* lpKeyName,char* lpDefault,char* lpReturnedString,long nSize,char* lpFileName)
{

	FILE* fp;
	char line[100];
	int len = 100;
	char *c1, *c2, *c3;
	int rightApp = 0;
	
	fp = fopen(lpFileName, "r");
	if (!fp)
		return 0;
	while (c3 = fgets(line,len,fp))
	{
		if (';' == *line)
			continue;
		c1 = line;
		while (c1 < (line + strlen(line)))
		{
			if (';' == *c1 || '\n' == *c1)
			{
				*c1 = '\0';
				break;
			}
			c1 = c1 + 1;
		}


		if ('[' == *line && (c2 = strchr(line, ']')))
		{
			c1 = line + 1;
			*c2 = '\0';
			if (!strcasecmp (c1, lpAppName))
				rightApp = 1;
			else
			{
				rightApp = 0;
			}	 
			continue;
		}

		if (1 == rightApp)
		{
			c1 = line;
			if (c2 = strchr(c1, '='))
			{
				*c2 = '\0';
				if (!strcasecmp (c1, lpKeyName))
				{
					c2 = c2 + 1;
					if (c2 != '\0')
					{
						c1 = c2 + strlen(c2) - 1;
						while (' ' == *c1 || '\t' == *c1 || *c1 == '\n' || *c1 == '\r')
							c1 = c1 - 1;
						*(c1 + 1) = '\0';
						snprintf (lpReturnedString, nSize, c2);
						break;
					}
				}
			}
		}
	}
	if (NULL == c3)
		snprintf (lpReturnedString, nSize, lpDefault);
	fclose(fp);
	return strlen(lpReturnedString);
}

unsigned int GetPrivateProfileInt(char* lpAppName,char* lpKeyName,int nDefault,char* lpFileName)
{
	char cArrVal[1024];
	char cArrDefault[10];
	snprintf (cArrDefault, 10, "%d", nDefault);
	if (GetPrivateProfileString (lpAppName, lpKeyName, cArrDefault, cArrVal, 1024, lpFileName) == 0)
		return nDefault;
	else
		return atoi(cArrVal);
}

void WriteKey (char *lpFileName, char *lpKeyName, char *lpKeyValue)
{
	fprintf (lpFileName, "%s=%s\n", lpKeyName, lpKeyValue);
}

void WriteSection (char *lpFileName, char *lpSectionName)
{
	fprintf (lpFileName, "[%s]\n", lpSectionName);
}

/***********start***added by tlg for Q5313-40**2012.2.14**************/
const char *CheckLllegalElement(int CurrentCicTab,int Current,int Dpc,int CicPcm,int IP,int Pcm,int CicPcmNum)
{
	static char arrTemp[200];
	int nI=0;
   
 
	if( Dpc >= pselDpc->listSize )
    {
    	sprintf(arrTemp, "<C>Error :DPC [%d] is not configure",Dpc);
        return arrTemp;
    }

    if( IP >= pselClient->listSize )
    {
        sprintf(arrTemp, "<C>Error :client IP[%d] is not configure",IP);
        return arrTemp;
    }

	if ( CurrentCicTab == TAB_TUPCIC )
	{
		for ( nI = 0;nI < stSs7SystemConfig.nMaxTupRouter;nI++)
	    {   
	         if( nI == Current )
	             continue;
	         if( stTupRouter[nI].nIp == IP && stTupRouter[nI].nPcm == Pcm )
	         {   
	             sprintf(arrTemp, "<C>Error :IP[%d]:CIC_PCM[%d] is assigned",IP,Pcm);
	             return arrTemp;
	         }
	         
	         if( stTupRouter[nI].nDpc == Dpc && stTupRouter[nI].nCicPcm == CicPcm )
	         {   
	             sprintf(arrTemp, "<C>Error :DPC[%d]:CIC_PCM[%d] is assigned",Dpc,CicPcm);
	             return arrTemp;
	          }

		}
		for ( nI = 0;nI < stSs7SystemConfig.nMaxIsupRouter;nI++)
		{
			if( stIsupRouter[nI].nIp == IP && stIsupRouter[nI].nPcm == Pcm )
            {
                sprintf(arrTemp, "<C>Error :IP[%d]:CIC_PCM[%d] is assigned",IP,Pcm);
                return arrTemp;
            }
		}
		
	}
	
	if ( CurrentCicTab == TAB_ISUPCIC )
	{
		for ( nI = 0;nI < stSs7SystemConfig.nMaxIsupRouter;nI++)
	    {   
	         if( nI == Current )
	             continue;
	         if( stIsupRouter[nI].nIp == IP && stIsupRouter[nI].nPcm == Pcm )
	         {   
	             sprintf(arrTemp, "<C>Error :IP[%d]:CIC_PCM[%d] is assigned",IP,Pcm);
	             return arrTemp;
	         }
	         
	         if( stIsupRouter[nI].nDpc == Dpc && stIsupRouter[nI].nCicPcm == CicPcm )
	         {   
	             sprintf(arrTemp, "<C>Error :DPC[%d]:CIC_PCM[%d] is assigned",Dpc,CicPcm);
	             return arrTemp;
	          }

		}
		for ( nI = 0;nI < stSs7SystemConfig.nMaxTupRouter;nI++)
		{
			if( stTupRouter[nI].nIp == IP && stTupRouter[nI].nPcm == Pcm )
            {
                sprintf(arrTemp, "<C>Error :IP[%d]:CIC_PCM[%d] is assigned",IP,Pcm);
                return arrTemp;
            }
		}
		
	}

	return NULL;
}
/***********end***added by tlg for Q5313-40**2012.2.14**************/



