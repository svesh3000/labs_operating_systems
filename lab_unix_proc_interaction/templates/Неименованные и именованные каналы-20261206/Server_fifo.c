#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <stdio.h>

#define FIFO1 "/tmp/fifo1"
#define MAXLINE 256

int main(int args, char* argv)
{
	int readfd,n;
	char buf[MAXLINE];

	if((mkfifo(FIFO1,0777))<0) { perror("mkfifo"); return 1; 		}
	printf("Server: %s is created\n",FIFO1);
	if((readfd=open(FIFO1,O_RDONLY))<=0) { perror("openfifo"); return 1; 	}
	printf("Server: %s is opened\n",FIFO1);
	memset(buf,'\0',MAXLINE); 
	while((n=read(readfd,buf,MAXLINE-1))>0)
	{
		printf("buf %s\n",buf);
		if(write(1,buf,n)!=n)
		{
				perror("write"); return 1;
		}
	}
	printf("Server after while\n");
	close(readfd);
	return 0;
}

