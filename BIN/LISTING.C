/* LISTING PATH...   prints what is in folders, with sizes and dates
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "COMMON.H"
static long files, folders;
static double bytes;

static void show(const char *path, const FILEINFO *f, int deep)
{
    if (!f)
    {
        printf("%s\n", path);
        return;
    }
    if (f->folder)
    {
        folders++;
        printf("%-25s  %*s%s\\\n", "", deep * 2, "", f->name);
        return;
    }
    files++;
    bytes += f->size;
    printf("%d-%02d-%02d %02d:%02d %8ld  %*s%s\n", (f->date >> 9) + 1980, f->date >> 5 & 15, f->date & 31, f->time >> 11, f->time >> 5 & 63, f->size, deep * 2, "", f->name);
}

int main(int argc, char **argv)
{
    int i;
    if (argc < 2)
    {
        printf("LISTING path...\n");
        return 1;
    }
    Psignal(15, stop);
    for (i = 1; i < argc; i++)
    {
        slash_off(argv[i]);
        walk(argv[i], NULL, 0, show);
    }
    printf("\n%ld files, %ld folders, %.0f bytes\n", files, folders, bytes);
    return bad;
}
