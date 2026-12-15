#include <windows.h>
#include <stdio.h>

int main(int argc,char* argv[])
{
	HANDLE hfile=CreateFile("c:\\Users\\Admin\\source\\repos\\MemoryMap\\debug\\input.txt",
			GENERIC_READ | GENERIC_WRITE,
			FILE_SHARE_READ | FILE_SHARE_WRITE,
			NULL,OPEN_ALWAYS,
			FILE_ATTRIBUTE_NORMAL,NULL);
	if(hfile==INVALID_HANDLE_VALUE)
	{		
		printf("Cann't create file! %d\n",GetLastError());
		return(0);
	}

	HANDLE hfilemap=CreateFileMapping(hfile,NULL,PAGE_READWRITE,0,
						0,NULL);
	if(hfilemap==NULL)
	{
		printf("Cann't create file mapping! %d\n",GetLastError());
		return 0;		
	}
	
	DWORD dwfilesize=GetFileSize(hfile,NULL);

	CloseHandle(hfile);

	PVOID pvfile=MapViewOfFile(hfilemap,FILE_MAP_READ|FILE_MAP_WRITE,0,0,0);

	CloseHandle(hfilemap);

	PSTR pchANSI=(PSTR)pvfile;
	for(int i=0;i<dwfilesize;i++)
	{
		printf("ch=%c\n",pchANSI[i]);
		pchANSI[i]='l';
	}
	
	UnmapViewOfFile(pvfile);

	return(0);
	

}
