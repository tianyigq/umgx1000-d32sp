#ifndef __LINUXSERVICE_H__
#define __LINUXSERVICE_H__
#ifdef PPC_LINUX

extern char SZSERVICENAME[256];
extern int MySvrMain(int argc, char* argv[]);
extern void MyShutDown();
#endif
#endif
