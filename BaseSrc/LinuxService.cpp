#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <syslog.h>
#include <sys/resource.h>
#include <getopt.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <execinfo.h>
#include "LinuxService.h"
extern int MySvrMain(int argc, char* argv[]);
extern void MyShutDown();

//信号处理函数，用于结束进程
void handle_signal(int nsig)
{
	MyShutDown();
}

static void gencore(int sig, siginfo_t * info, void *secret)
{
	void *array[100];
	size_t size;
	int fd = open("core", O_CREAT | O_WRONLY);
	size = backtrace(array, 100);
	backtrace_symbols_fd(array, size, fd);
	close(fd);

	printf("print call stack to core success!\n");


	exit(0);
}


//将一个进程变成守护进程
void daemon_init(const char *pname, int mode)
{
	int fd, fdtablesize;
	struct sigaction act,oldact;

	for(int i = 0;i < 32;++i)
	{
		if (i == 6)
		{
			continue;
		}
		signal(i,SIG_IGN);
	}
	act.sa_handler = handle_signal;
	act.sa_flags = 0;
	sigaction(SIGTERM,&act,&oldact);

	/*使进程脱离终端控制*/
	if(fork() != 0)exit(0);
	if(setsid() < 0)exit(1);
	if(fork() != 0)exit(0);


	/*关闭打开的文件描述符，本来应该包括标准输入、标准输出和标准错误输出，但是这样mysql的连接会报错*/
	for(fd = 3, fdtablesize = getdtablesize(); fd < fdtablesize; fd++)
	close(fd);
#ifndef MARVELL_LINUX
	umask(0);
#endif
}

int Svrmain(int argc, char* argv[])
{
	return MySvrMain(argc,argv);
}

int Run(int argc, char *argv[])
{
    int r = Svrmain(argc, argv);
	return r;
}



int main(int argc, char * argv[])
{

	daemon_init(NULL, 0);
	int result = Run(argc, argv);
	return result;
}


