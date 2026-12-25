/* FINDFILE PATTERN FOLDER...   prints the paths of all files and folders with such a name: FINDFILE *.TXT C:\DOCS
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "COMMON.H"
int _fits(const char *mask, const char *name);
static const char *mask;
static long found;

static void look(const char *path, const FILEINFO *info, int deep)
{
    (void)info;
    if (deep && _fits(mask, file_name(path)))
    {
        printf("%s\n", path);
        found++;
    }
}

int main(int argc, char **argv)
{
    int i;
    if (argc < 3)
    {
        printf("FINDFILE pattern folder...\n");
        return 1;
    }
    Psignal(15, stop);
    mask = argv[1];
    for (i = 2; i < argc; i++)
    {
        slash_off(argv[i]);
        walk(argv[i], NULL, 0, look);
    }
    printf("\n%ld found\n", found);
    return bad;
}
