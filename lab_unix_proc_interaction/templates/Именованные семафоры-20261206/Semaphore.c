#include <fcntl.h>
#include <sys/stat.h>
#include <semaphore.h>
#include<stdio.h>

#define MYSEM "/mysem"

int main(int argc, char** argv)
{
	sem_t *sem;

	if(argc==2) 
	{ 
		if((sem=sem_open(MYSEM,0))==SEM_FAILED)
		{
		perror("sem_open");
		return(0);
		}
	 printf("Sem was opened\n");
	 if(sem_post(sem)<0) { perror("sem_post"); return(0);}
	 printf("sem_post\n");
	 if(sem_close(sem)<0) { perror("sem_close\n"); return(0); }
	 printf("sem_close\n");
	 return 1;
	}
				
	if((sem=sem_open(MYSEM,O_CREAT,0777,0))==SEM_FAILED)
	{
		perror("sem_creat");
		return(0);
	}
	printf("sem was created and waiting for sem_post\n");
	if(sem_wait(sem)<0) { perror("sem_wait\n"); return(0); }
	printf("sem_wait\n");
	if(sem_close(sem)<0) { perror("sem_close\n"); return(0); }
	printf("sem_close\n");
	
	if(sem_unlink(MYSEM)<0) { perror("sem_unlink"); return 0;}
	printf("sem_unlink\n");
	return(1);	
}
