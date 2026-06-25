#include <windows.h>
#include <stdio.h>

void process(char* filename)
{
	char* path = new char[MAX_PATH];
	sprintf(path, "%s.h", filename);
	FILE* fp;
	FILE* fp2;
	if ((fp = fopen(filename, "rb")) != NULL)//file opened
	{
		if ((fp2 = fopen(path, "wb")) != NULL)//file opened
		{
			fseek(fp, 0, SEEK_END); // seek to end of file
			DWORD size = ftell(fp); // get current file pointer
			fseek(fp, 0, SEEK_SET); // seek back to beginning of file
			byte* file = (byte*)malloc(size);
			fread(file, sizeof(unsigned char), size, fp);//read
			fclose(fp);

			char* fn = (char*)(strrchr(filename, '\\') + 1);
			*(byte*)(strrchr(fn, '.')) = 0;

			fprintf(fp2, "byte %s[%d] = {\n", fn, size);
			for (DWORD i = 0; i < size; i++)
			{
				if (i != (size - 1))fprintf(fp2, "%u,", file[i]);
				else fprintf(fp2, "%u", file[i]);
			}
			fprintf(fp2, "\n};");
			fclose(fp2);
		}
	}
}

int main(int argc, char* argv[])
{
	if (argc > 1)
	{
		process(argv[1]);
	}
	else//process all pud maps in folder
	{
		char mapn[4096];
		WIN32_FIND_DATA ffd;
		HANDLE hFind = INVALID_HANDLE_VALUE;
		hFind = FindFirstFileA("*.pud", &ffd);
		if (INVALID_HANDLE_VALUE != hFind)
		{
			do 
			{ 
				sprintf(mapn, ".\\%s", ffd.cFileName);
				process(mapn);
				printf("%s\n", mapn);
			} 
			while (FindNextFileA(hFind, &ffd) != 0);
			FindClose(hFind);
		}
	}
}