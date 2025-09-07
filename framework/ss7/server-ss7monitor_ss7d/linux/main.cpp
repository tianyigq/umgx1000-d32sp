#include "ss7monitor.h"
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
#ifndef MPC8309_LINUX
#include "eccontrols.h"
#endif
int fd_stderr;
struct option   options_para[] =
{
    {"help", 0, 0, 'h'},
    {"udp", 1, 0, 'u'},
    {"ss7-cfg", 1, 0, 3},
    {"shd-cfg", 1, 0, 4},
    {"idx-cfg", 1, 0, 5},
    {0, 0, 0, 0},
};
void PrintUsage(void)
{
    fprintf(stdout,
            "usage :\n"
            "ss7d --udp=7000 "
            "--ss7-cfg=/tmp/ss7cfg.ini "
            "--shd-cfg=/tmp/shdcfg.ini "
            "--idx-cfg=/tmp/idxcfg.ini \n"
           );
}

void PrintVision()
{
   fprintf(stdout,"Start the graphic ss7monitor!!!\n");

	if ( freopen("stderr_log","w",stderr) == NULL)
	{	
   		fprintf(stderr,"error redirecting stderr!!!\n");
		return;
	}		
   fprintf(stdout,"Standard Error will be reset to stderr_log untill the end!!!\n");
    fd_stderr = dup (fileno(stderr));
	fclose(stderr);
   
}
extern  BOOL bRestart;
extern void MonitorClose();
extern void InitSs7PcmList();
extern void debug_print(int level, char *szlog);
void daemon_init(const char* pname, int facility);

int InitApp(void)
{
    if (!InitMonitor())
    {
        return 1; //InitMonitor error

    }

    return 0;
}

void exit_main(int signum)
{
    MonitorExit();
}

extern int UdpPort;
extern char ss7_cfg[MAX_PATH];
extern char shd_cfg[MAX_PATH];
extern char idx_cfg[MAX_PATH];
/**start**tlg for OS-1040****/
extern int Graphic_Flag;
extern int ShowCfgInfo();
/**end**tlg for OS-1040****/
struct sem_com_t {
	sem_t  sem_;
	int    ret_value_;
}*  g_sem_com = NULL;


int main(int argc, char* argv[])
{
    int c, optionidx;
    while (1)
    {
        if ((c = getopt_long(argc, argv, "hu345vg", options_para, &optionidx)) < 0)
        {
            break;
        }

        switch (c)
        {
        case 'h':
            PrintUsage();
            return  0;
        case 'u':
            UdpPort = strtol(optarg, NULL, 10);
            break;
        case 3:
            strncpy(ss7_cfg, optarg, sizeof(ss7_cfg));
            break;
        case 4:
            strncpy(shd_cfg, optarg, sizeof(shd_cfg));
            break;
        case 5:
            strncpy(idx_cfg, optarg, sizeof(idx_cfg));
            break;
		case 'g':
#ifdef MPC8309_LINUX
			Graphic_Flag = 0;
#else
			Graphic_Flag = 1;
#endif
			break;
        case '?':
            PrintUsage();
            return 0;
        }
    }

    bRestart = FALSE;
	if ( Graphic_Flag == 1 )
	{
#ifndef MPC8309_LINUX
		InitKYLib();
#endif
		if(ShowCfgInfo())
		{
			fdopen(fd_stderr,"w");
		}
		return 0;
	}
	
    g_sem_com = (struct sem_com_t *)mmap(NULL,4096,PROT_READ|PROT_WRITE,MAP_ANONYMOUS|MAP_SHARED,-1,0);
    if (g_sem_com== NULL) 
    {
	    perror("mmap");
	    return 0;
    }

    fprintf(stderr,"g_sem_com %p",g_sem_com);

    if (sem_init(&g_sem_com->sem_,1,0) < 0)
    {
	    fprintf(stderr,"sem_init return error\n");
    }

    daemon_init(NULL, LOG_DEBUG);
    if (InitApp()) 
    {
    	g_sem_com->ret_value_ = 1;
	    sem_post(&g_sem_com->sem_);
	    fprintf(stderr,"sem_post InitApp\n");
	    return 1;
    }
	InitSs7PcmList();
    g_sem_com->ret_value_ = 0;
    sem_post(&g_sem_com->sem_);

	debug_print(LOG_INFO,"ss7bg start  [ok]");
    //syslog(LOG_INFO | LOG_LOCAL6, "%s", "ss7bg start  [ok]");
    for (;;)
    {
	    if (bRestart)
	    {
		    MonitorClose();
		    usleep(1000*1000);

		    if (!InitMonitor())
		    {
			    syslog(LOG_ERR, "%s", "ss7bg restart error");
			    return 1;
		    }

		    bRestart = FALSE;
	    }

	    usleep(1000*1000);
    }
}

void ss7_monitor_init()
{
    InitApp();
    return ;
}

void quit(int  signo)
{

    if (signo == SIGQUIT)
    {
        Parse_GwSwitch(signo);

    }
    else if (signo == SIGINT)
    {
        Parse_GwSwitch(signo);

    }
    else if (signo == SIGHUP)
    {
        Parse_Config();

    }
    else
    {
        Parse_GwSwitch(signo);
        //kill(getpid(),SIGUSR1);
        //kill(getpid(),SIGUSR2);
        exit_main(0);
    }
}

//void bt_sighandler(int sig, struct sigcontext ctx); //linux
void bt_sighandler(int sig, siginfo_t* ctx, void* context)
{
   // syslog(LOG_INFO | LOG_LOCAL6, "sig=%u\n", sig);
	char msg[32] = {0};
	sprintf(msg,"sig=%u\n",sig);
	debug_print(LOG_INFO, msg);
    exit_main(0);
}

void daemon_init(const char* pname, int facility)
{
    int i;
    pid_t pid;
    FILE*  fp;

    struct sigaction  act;

    struct sigaction  sa;

    struct rlimit res;

#if 1
    pid = fork();

    if (pid > 0)
    {
	    while(sem_wait(&g_sem_com->sem_) == -1  && errno == EINTR)
		    continue;
	    exit(g_sem_com->ret_value_);
    }

#endif
    setsid();

    act.sa_handler = quit;

    act.sa_flags = 0;

    sigemptyset(&act.sa_mask);

    sigaction(SIGTERM, &act, NULL);

    sigaction(SIGHUP, &act, NULL);

    sigaction(SIGINT, &act, NULL);

    sigaction(SIGQUIT, &act, NULL);

    //sigaction(SIGUSR1,&act,NULL);
    //sigaction(SIGUSR2,&act,NULL);
    signal(SIGPIPE, SIG_IGN);


#if 1 //SIGSEGV  handler
    sa.sa_handler = (void (*)(int))bt_sighandler;

    sigemptyset(&sa.sa_mask);

    sa.sa_flags = SA_RESTART;

    // sigaction(SIGSEGV, &sa, NULL);  //user core dump
    sigaction(SIGUSR2, &sa, NULL);

#endif

    res.rlim_cur = 1024 * 1024 * 100;    //core dump will resize to the up limit 1024*1024=100M

    res.rlim_max = 1024 * 1024 * 100;   //core dump will resize to the up limit 1024*1024=100M

    setrlimit(RLIMIT_CORE, &res);

    getrlimit(RLIMIT_CORE, &res);

    //syslog(LOG_INFO|LOG_LOCAL7,"\nres.rlim_cur=%u,res.rlim_max=%u",res.rlim_cur,res.rlim_max);
    //chdir("/");
    umask(0);

    //openlog(pname,LOG_PID,facility);

}

//void bt_sighandler(int sig, struct sigcontext ctx) { //linux
void bta_sighandler(int sig, siginfo_t* ctx, void* context)  //solaris
{

#if 0
    void *trace[16];
    char **messages = (char **)NULL;
    int i, trace_size = 0;
    FILE*  pfile;

    //if (sig == SIGSEGV)
    //{
    // syslog(LOG_INFO|LOG_LOCAL7,"GOT signal  SIGSEGV , Faulty address is @%p, elf objdump  ss7bg from %p\n", ctx.cr2, ctx.eip);
    //}
    //else
    {
        syslog(LOG_INFO | LOG_LOCAL6, "GOT signal %d\n", sig);
    }

    trace_size = backtrace(trace, 16);
    /* overwrite sigaction with caller's address */
    trace[1] = (void *)ctx.eip;
    messages = backtrace_symbols(trace, trace_size);
    /* skip first stack frame (points here) */
    syslog(LOG_INFO | LOG_LOCAL6 , "[Backtrace Stack] Execution path:\n");

    for (i = 1; i < trace_size; ++i)
    {
        syslog(LOG_INFO | LOG_LOCAL6, "[bt] %s\n", messages[i]);
    }

    return ;

    //exit(0);
#endif

    //syslog(LOG_INFO | LOG_LOCAL6, "sig=%u\n", sig);
	char msg[32] = {0};
	sprintf(msg,"sig=%u\n",sig);
	debug_print(LOG_INFO, msg);
    exit_main(0);

}
