#include <stdio.h>

int main()
{
	int  pipe_r_w[2];
	char temp_ch;
	FILE* fout; 

	if(pipe(pipe_r_w)<0)
	{ printf("Father can not create pipe\n"); exit(0); }

	printf("Father created pipe\n");

	if(fork()==0) { FILE* fin; char ch;
			close(pipe_r_w[0]);
			printf("Child is working\n");
			fin=fopen("input.txt","rt");
			while(fscanf(fin,"%c",&ch)==1)
				{
						write(pipe_r_w[1],&ch,1);
						printf("Child write to Pipe %c\n",ch);
				}
			fclose(fin);
			close(pipe_r_w[1]);
			printf("Child end\n"); exit(0);
			}
	else		{
			close(pipe_r_w[1]);
			printf("Father is working again\n");
			fout=fopen("output.txt","wt");
			while(read(pipe_r_w[0],&temp_ch,1))
			{
				printf("Father read from Pipe %c\n",temp_ch);
				fprintf(fout,"%c",temp_ch);
			}
			fclose(fout);
			close(pipe_r_w[0]);
			printf("Father end\n"); exit(0);
			}
}
