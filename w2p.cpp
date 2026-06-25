#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include "patch.h"//Fois
#include "defs.h"//some addresses and constants
#include "names.h"//some constants

#include "map.h"//file map for random
#include "map0.pud.h"
#include "map1.pud.h"
//#include "map2.h"
//#include "map3.h"
//#include "map4.h"
//#include "map5.h"
//#include "map6.h"
//#include "map7.h"
//#include "map8.h"
//#include "map9.h"
//#include "map10.h"
//#include "map11.h"

int kmaps = 2;


DWORD seeds = 0;

#define MAP_PATH (CHAR*)0x004ABFA4

#define MAP_LOAD_SETTINGS 0x004AD918
#define MAP_LOAD_SETTINGS2 0x004D3C80

#define SFILE_PEONONLY_ON		0x00000200
#define SFILE_FIXEDPLACE		0x00000400
#define SFILE_RESOURCE_MASK		0x00023000
#define SFILE_ERA_MASK		    0x0001c000

#define RANDOM_MAP "maps\\randomtour\\random.pud"
#define RANDOM_MAP_COPY ".\\maps\\randomtour\\copy.pud"
#define RANDOM_MAP_MAP ".\\maps\\randomtour\\map.pud"

char mapn[4096];
#define MAX_UNITS 1600
struct mapunit
{
    WORD x;
    WORD y;
    byte id;
    byte owner;
    WORD res;
};
mapunit mapunits[MAX_UNITS];
#define MAX_UNITS_SIZE MAX_UNITS * sizeof(mapunit)
mapunit mapunitsc[MAX_UNITS];
DWORD nmapunits = 0;
bool randomized_map = false;
char report_crc[32];

void write_out_map(const char* dest, byte* map, DWORD size)
{
    FILE* fp;
    if ((fp = fopen(dest, "wb")) != NULL)
    {
        fwrite(map, sizeof(byte), size, fp);
        fclose(fp);
    }
}

PROC g_proc_004743F2;
DWORD random_seed_packet()
{
    //((int (*)())g_proc_004743F2)();//original
    return seeds;
}

PROC g_proc_0047522B;
void rec_random_seed_packet(DWORD seed)
{
    ((void (*)(DWORD))g_proc_0047522B)(seed);//original
    randomized_map = false;
    strcpy(mapn, (char*)MAP_PATH);
    char* c = strchr(mapn, '\\');
    while (c != NULL)
    {
        if (lstrcmpi(mapn, RANDOM_MAP) == 0)break;
        strcpy(mapn, c + 1);
        c = strchr(mapn, '\\');
    }
    if (lstrcmpi(mapn, RANDOM_MAP) == 0)
    {
        remove(RANDOM_MAP_MAP);
        remove(RANDOM_MAP_COPY);
        if (true)
        {
            int nmap = seed % kmaps;

            if (nmap == 0)     write_out_map(RANDOM_MAP_MAP, map0, sizeof(map0));
            else if (nmap == 1)write_out_map(RANDOM_MAP_MAP, map1, sizeof(map1));
            //else if (nmap == 2)write_out_map(RANDOM_MAP_MAP, map2, sizeof(map2));
            //else if (nmap == 3)write_out_map(RANDOM_MAP_MAP, map3, sizeof(map3));
            //else if (nmap == 4)write_out_map(RANDOM_MAP_MAP, map4, sizeof(map4));
            //else if (nmap == 5)write_out_map(RANDOM_MAP_MAP, map5, sizeof(map5));
            //else if (nmap == 6)write_out_map(RANDOM_MAP_MAP, map6, sizeof(map6));
            //else if (nmap == 7)write_out_map(RANDOM_MAP_MAP, map7, sizeof(map7));
            //else if (nmap == 8)write_out_map(RANDOM_MAP_MAP, map8, sizeof(map8));
            //else if (nmap == 9)write_out_map(RANDOM_MAP_MAP, map9, sizeof(map9));
            //else if (nmap == 10)write_out_map(RANDOM_MAP_MAP, map10, sizeof(map10));
            //else if (nmap == 11)write_out_map(RANDOM_MAP_MAP, map11, sizeof(map11));

            strcpy((char*)MAP_PATH + strlen((char*)MAP_PATH) - strlen("random.pud"), "map.pud");
            randomized_map = true;

            DWORD size1;
            DWORD size2;
            DWORD size_o;
            FILE* fp;
            char c[5] = { 0 };
            bool bk = false;
            if ((fp = fopen(RANDOM_MAP_MAP, "rb")) == NULL)bk = true;
            else
            {
                fseek(fp, 20, 0);
                fread(c, sizeof(char), 4, fp);//read crs
                size1 = 24;
                while (true)
                {
                    fread(c, sizeof(char), 4, fp);//read section name
                    size1 += 4;
                    if (c[0] == 'U' && c[1] == 'N' && c[2] == 'I' && c[3] == 'T')break;//find UNIT section
                    if (c[0] == 'O' && c[1] == 'W' && c[2] == 'N' && c[3] == 'R')size_o = size1 + 4;//find OWNR section
                    DWORD sk = 0;
                    fread(&sk, 4, 1, fp);//read section size
                    size1 += 4;
                    fseek(fp, sk, 1);//skip section
                    size1 += sk;
                    if (feof(fp))
                    {
                        bk = true;//not found
                        break;
                    }
                }
                if (!bk)
                {
                    DWORD sk = 0;
                    fread(&sk, 4, 1, fp);//read section size
                    size2 = sk + 4;
                    nmapunits = (size2 < MAX_UNITS_SIZE ? size2 : MAX_UNITS_SIZE) / sizeof(mapunit);
                    if (sk < MAX_UNITS_SIZE)
                        fread(mapunits, sizeof(byte), sk, fp);//read units
                    else
                        fread(mapunits, sizeof(byte), MAX_UNITS_SIZE, fp);//read units
                }
                fclose(fp);

                WORD obsx = 0, obsy = 0;

                bool npp[8];
                memset(npp, false, sizeof(npp));
                for (DWORD i = 0; i < nmapunits; i++)
                {
                    if ((mapunits[i].id == U_HSTART) || (mapunits[i].id == U_OSTART))
                    {
                        byte o = mapunits[i].owner;
                        if (o < 8)npp[o] = true;
                        obsx = mapunits[i].x;
                        obsy = mapunits[i].y;
                    }
                }
                if (obsx < 127)obsx++;
                else obsx--;
                int np = 0;
                for (int i = 0; i < 8; i++)if (npp[i])np++;

                if (np >= 2)
                {
                    bool npr[8];
                    memset(npr, false, sizeof(npr));
                    int nr = np - 2;
                    int del = (seed >> 3) % 8;
                    int rdel = (((seed >> 1) % 6) / 2) * 2 + 1;
                    while (nr > 0)
                    {
                        if (npp[del] && !npr[del])
                        {
                            npr[del] = true;
                            nr--;
                        }
                        del += rdel;
                        if (del >= 8)del -= 8;
                    }

                    int p1 = -1, p2 = -1, p3 = -1;
                    for (int i = 0; i < 8; i++)
                    {
                        if (npp[i] && !npr[i])
                        {
                            if (p1 == -1)p1 = i;
                            else p2 = i;
                        }
                    }

                    if ((seed >> 2) % 2 == 0)
                    {
                        int tp1 = p1;
                        p1 = p2;
                        p2 = tp1;
                    }

                    int ku = 0;
                    for (DWORD i = 0; i < nmapunits; i++)
                    {
                        bool kc = false;
                        if (mapunits[i].owner < 8)kc = !npr[mapunits[i].owner];
                        else kc = true;
                        if (kc)
                        {
                            mapunitsc[ku].x = mapunits[i].x;
                            mapunitsc[ku].y = mapunits[i].y;
                            mapunitsc[ku].id = mapunits[i].id;
                            mapunitsc[ku].owner = mapunits[i].owner;
                            if (mapunitsc[ku].owner == p1)mapunitsc[ku].owner = P_RED;
                            else if (mapunitsc[ku].owner == p2)mapunitsc[ku].owner = P_BLUE;
                            mapunitsc[ku].res = mapunits[i].res;
                            ku++;
                        }

                    }
                    nmapunits = ku;

                    if (nmapunits < (MAX_UNITS - 2))
                    {
                        mapunitsc[nmapunits].x = obsx;
                        mapunitsc[nmapunits].y = obsy;
                        mapunitsc[nmapunits].id = U_HSTART;
                        mapunitsc[nmapunits].owner = P_GREEN;
                        mapunitsc[nmapunits].res = 0;
                        nmapunits++;
                        mapunitsc[nmapunits].x = obsx;
                        mapunitsc[nmapunits].y = obsy;
                        mapunitsc[nmapunits].id = U_CRITTER;
                        mapunitsc[nmapunits].owner = P_GREEN;
                        mapunitsc[nmapunits].res = 0;
                        nmapunits++;
                    }
                }
                else
                {
                    //wtf cursed map with 1 player?
                }

                if ((fp = fopen(RANDOM_MAP_MAP, "rb")) != NULL)
                {
                    FILE* fp2;
                    if ((fp2 = fopen(RANDOM_MAP_COPY, "wb")) != NULL)
                    {
                        void* rc = malloc(size1);
                        //char rc[size1];
                        fread(rc, sizeof(char), size1, fp);
                        fwrite(rc, sizeof(char), size1, fp2);

                        patch_setdword((DWORD*)rc, nmapunits * sizeof(mapunit));
                        fwrite(rc, sizeof(DWORD), 1, fp2);
                        fwrite(mapunitsc, sizeof(mapunit), nmapunits, fp2);

                        fseek(fp, size2, 1);
                        while (!feof(fp))
                        {
                            if (fread(rc, sizeof(char), 1, fp) == 1)fwrite(rc, sizeof(char), 1, fp2);
                        }

                        fseek(fp2, size_o, 0);
                        byte owners[16] = { 5,5,5,3,3,3,3,3,3,3,3,3,3,3,3,2 };
                        fwrite(owners, 1, 16, fp2);

                        free(rc);

                        fclose(fp2);
                    }
                    fclose(fp);
                }

                remove(RANDOM_MAP_MAP);
                CopyFileA(RANDOM_MAP_COPY, RANDOM_MAP_MAP, false);
                remove(RANDOM_MAP_COPY);
            }
        }
    }
}

PROC g_proc_0043373E;
void map_load2()
{
    DWORD flags = *(DWORD*)MAP_LOAD_SETTINGS;
    if (randomized_map)
    {
        flags = flags & ~SFILE_PEONONLY_ON;
        flags = flags | SFILE_FIXEDPLACE;
        flags = flags & ~SFILE_RESOURCE_MASK;
        flags = flags & ~SFILE_ERA_MASK;
    }
    patch_setdword((DWORD*)MAP_LOAD_SETTINGS, flags);
    patch_setdword((DWORD*)MAP_LOAD_SETTINGS2, flags);
    ((void (*)())g_proc_0043373E)();
}

PROC g_proc_0046FA44;
void map_load3()
{
    DWORD flags = *(DWORD*)MAP_LOAD_SETTINGS2;
    if (randomized_map)
    {
        flags = flags & ~SFILE_PEONONLY_ON;
        flags = flags | SFILE_FIXEDPLACE;
        flags = flags & ~SFILE_RESOURCE_MASK;
        flags = flags & ~SFILE_ERA_MASK;
    }
    patch_setdword((DWORD*)MAP_LOAD_SETTINGS2, flags);
    ((void (*)())g_proc_0046FA44)();
}

PROC g_proc_0042A4A1;
int new_game(int a, int b, long c)
{
    int original = ((int (*)(int, int, long))g_proc_0042A4A1)(a, b, c);//original
    if (*(byte*)GB_MULTIPLAYER == 1)
    {
        if (randomized_map)
        {
            remove(RANDOM_MAP_MAP);
        }
    }
    return original;
}

void hook(int adr, PROC* p, char* func)
{
    *p = patch_call((char*)adr, func);
}

char random_zip_dest[] = "Maps\\RandomTour\\";

bool DirectoryRecursive(char* token, char* originalName)
{
    WIN32_FIND_DATA FindFileData;
    HANDLE hFind;
    DWORD Attributes;
    char str[MAX_PATH];

    strcpy(str, token);
    strcat(str, "\\*.*");

    hFind = FindFirstFile(str, &FindFileData);
    do {
        if (strcmp(FindFileData.cFileName, ".") != 0 && strcmp(FindFileData.cFileName, "..") != 0)
        {
            //Str append Example
            strcpy(str, token);
            strcat(str, "\\");
            strcat(str, FindFileData.cFileName);
            //_tprintf (TEXT("File Found: %s\n"),str);
            Attributes = GetFileAttributes(str);
            if (Attributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                //is directory
                DirectoryRecursive(str, originalName);
            }
            else
            {
                remove(str);
                //not directory
            }
        }
    } while (FindNextFile(hFind, &FindFileData));
    FindClose(hFind);

    if (strcmp(token, originalName))
    {
        RemoveDirectory(token);
    }
    return true;
}

DWORD CALLBACK Thread(LPVOID lpParam)
{
    while (TRUE)
    {
        if (seeds < (DWORD)0xFFFFFFFF)seeds += 1;
        else seeds = 0;
        Sleep(1);
    }
}

extern "C" __declspec(dllexport) void w2p_init()
{
    CreateDirectory(random_zip_dest, 0);
    DirectoryRecursive(random_zip_dest, random_zip_dest);
    write_out_map(RANDOM_MAP, map, sizeof(map));

    hook(0x004743F2, &g_proc_004743F2, (char*)random_seed_packet);
    hook(0x0047522B, &g_proc_0047522B, (char*)rec_random_seed_packet);
    hook(0x0043373E, &g_proc_0043373E, (char*)map_load2);
    hook(0x0046FA44, &g_proc_0046FA44, (char*)map_load3);
    hook(0x0042A4A1, &g_proc_0042A4A1, (char*)new_game);

    DWORD dw = 0;
    CreateThread(NULL, 0, Thread, &dw, 0, NULL);
}