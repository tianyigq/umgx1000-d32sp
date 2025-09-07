#include "CmmHeader.h"
#include "DbgLog.h"
#include "PackFile.h"
#include "DiskBase.h"
extern DbgLog g_DbgLog;
extern BOOL g_bAlarmRun;
extern void showDbgLog();
int main()
{
	char absPath[MAX_PATH];
	SetAbsPath("Test.cpp",absPath,NULL);
	printf("absPath:%s\n",absPath);
	
	SYSTIME systime;
	char szStr[1024];
	GetTime(&systime);
	ChangeTimeToStr(systime,szStr);
	printf("time:%s\n",szStr);
#ifdef PPC_LINUX	
	char szSvrName[1024]="httpd";//"gnome-vfs-daemo";
	char szSvrPath[1024]="abcdefg";
	int pid = 0;
	if(!GetSvrPath(szSvrName,szSvrPath)){
		printf("GetSvrPath:return false\n");
	}
	pid = GetProcessHandle("httpd");
	printf("svrPath:%s,id=%d\n",szSvrPath,pid);

	char SrcPath[1024]="/home/index/sayhello";
	char QuickPath[1024]="/home/index/sayhello_link";
	CreateQuickLink(SrcPath,QuickPath);

	LogInit("/home/index/profile_test.txt","DbgLog");
//g_DbgLog.nLevel=3;
//g_DbgLog.bOverWrite=1;
//sleep(3);
CPackFile *pack = new CPackFile();
BOOL res;
pack->EmptyFileList();
res = pack->AddFileList("/home/index/sayhello/opendir");
printf("2res=%d\n",res);
res = pack->PackFiles("/home/index/sayhello/abc.tar");
printf("3res=%d\n",res);
pack->ExtractFile("/home/index/sayhello/abc.tar","/home/index/sayhello/abcd");
DiskInfo diskInfo;
readOneDiskInfo(&diskInfo,"/var");

#else
	char szSvrName[1024]="LanmanServer";
	char szSvrPath[1024]="abcdefg";
	if(!GetSvrPath(szSvrName,szSvrPath)){
		printf("GetSvrPath:return false\n");
	}
	printf("svrPath:%s\n",szSvrPath);

	char SrcPath[1024]="D:\\log\\link.txt";
	char QuickPath[1024]="D:\\log\\link_link.lnk";
	CreateQuickLink(SrcPath,QuickPath);

	LogInit("D:\\log\\profile_test.txt","DbgLog");
//	Sleep(3000);

	CPackFile *pack = new CPackFile();
	BOOL res;
	pack->EmptyFileList();
	res = pack->AddFileList("D:\\log\\abc");
	printf("2res=%d\n",res);
	res = pack->PackFiles("D:\\log\\abc.tar");
	printf("3res=%d\n",res);
	pack->ExtractFile("D:\\log\\abc.tar","D:\\log\\abcd");

	DiskInfo diskinfo[10];
	DiskScan(diskinfo);
	char spath[1024]="0";
	DiskGetAbsPath(spath);
	for(int i=0;i<10;i++){
		printf("%d:szDiskIndex:%s\n",i, diskinfo[i].szDiskIndex);
		printf("%d:szDiskType:%s\n",i,diskinfo[i].szDiskType);
		printf("%d:nDiskType:%d\n",i,diskinfo[i].nDiskType);
		printf("%d:dwDiskTotalSpace:%d\n",i,diskinfo[i].dwDiskTotalSpace);
		printf("%d:dwDiskFreeSpace:%d\n",i,diskinfo[i].dwDiskFreeSpace);
		printf("%d:szFileSysType:%s\n",i,diskinfo[i].szFileSysType);
		printf("%d:szDiskName:%s\n",i,diskinfo[i].szDiskName);
	}
	printf("spath:%s\n",spath);
#endif
LogWrite(0, "this is my test");
LogAlarm(2,3,1080, "hahahahahah");
//sleep(2);
//LogAlarm(0,1000,1000,"bell");
//Sleep(1000);
//sleep(2);
LogUnInit();
printf("LOG OVER\n");




	return 0;
}
