#include <stdio.h>
#include <signal.h>

void sig_handler_usr1(int sig)
{
	printf("usr1 handler %d\n",sig);
	if(sig==SIGUSR1)
	{ printf("father: my signal\n"); }
	else
	{printf("father: not my signal\n"); }
}

int main()
{
	int father_pid, son_pid,status;
	father_pid=getpid();
	printf("sig_father %d is starting\n",father_pid);
	signal(SIGUSR1,sig_handler_usr1);
	signal(SIGUSR2,SIG_DFL);
	signal(SIGCHLD,SIG_DFL);
	if((son_pid=fork())==0)
	{
		execl("Sig_son","Sig_son",NULL);
	}
	//sleep(100);
	//printf("father end\n");
	wait(&status);
	printf("father end\n");
	return 0;	
}
