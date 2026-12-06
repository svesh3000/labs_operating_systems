#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <stdio.h>

#define FIFO1 "/tmp/fifo1"
#define MAXLINE 256

int main(int args, char* argv)
{
	int writefd,n;
	char buf[MAXLINE];
		
	printf("Client: is starting\n");
	if((writefd=open(FIFO1,O_WRONLY))<=0) { perror("openfifo"); return 1; 	}
	printf("Client: %s is opened\n",FIFO1);
		if(write(writefd,"Hello all!\n",11)!=11)
		{
				perror("write"); return 1;
		}
	printf("Client after write\n");
	close(writefd);
	if(unlink(FIFO1)<0) {perror("unlink"); return 1; }
	printf("Client: %s is deleted\n",FIFO1);
	printf("Client: end\n");
	return 0;
}

