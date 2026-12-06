#include <stdio.h>
#include <signal.h>

int main()
{
	int son_pid;
	son_pid=getpid();
	printf("sig_son %d is starting\n",son_pid);
	if((kill(getppid(),SIGUSR2))==-1)
	{ perror("kill"); return 1; }
	else 
	{ printf("Send signal to Father\n"); return 0;}
}
