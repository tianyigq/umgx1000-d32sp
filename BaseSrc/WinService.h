#ifndef __WINSERVICE_H__
#define __WINSERVICE_H__
#ifdef WIN32
#include <windows.h>
#include <tchar.h>
#include <time.h>
#include <stdio.h>

#define APP_PRODUCER            "Synway"
#define APP_VERSION_STR         "1.0"
#define APP_NAME_VERSION_STR    APP_NAME_STR " " APP_VERSION_STR
#define APP_NAME_VERSION_OS_STR APP_NAME_VERSION_STR " (" SYS_OS_PORT ")"
#define APP_URL                 "http://www.synway.cn"
//#define APP_NAME_STR            "RecSvr"
//#define SZSERVICENAME           _T(APP_NAME_STR)
//#define SZSERVICEDISPLAYNAME    _T("RecSvr")
extern char SZSERVICENAME[256];
extern char SZSERVICEDISPLAYNAME[256];	
extern int MySvrMain(int argc, char* argv[]);
extern void MyShutDown();
#endif	//ifdef WIN32

#endif	//#ifndef __WINSERVICE_H__