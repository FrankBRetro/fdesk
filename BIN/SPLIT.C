/* SPLIT KB FOLDER FILE...   cuts files into pieces of so many KB: NAME.001, NAME.002 and so on. 0 KB: 720. JOIN puts them together
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "COMMON.H"
static char buf[32000];

static void cut(const char *path, const char *dir, long size)
{
    char stem[ROOM], name[ROOM], to[ROOM];
    long in = Fopen(path, 0), out = 0, n, left = 0;
    int k = 0;
    if (in < 0 || is_folder(path))
    {
        wrong("can't be read", path);
        return;
    }
    strcpy(stem, file_name(path));
    if (strrchr(stem, '.') > stem)
    {
        *strrchr(stem, '.') = 0;
    }
    while (!bad && !stopped)
    {
        n = Fread((int)in, left && left < (long)sizeof buf ? left : size < (long)sizeof buf && !left ? size : (long)sizeof buf, buf);
        if (n <= 0)
        {
            break;
        }
        if (!left)
        {
            if (out)
            {
                Fclose((int)out);
            }
            sprintf(name, "%.110s.%03d", stem, ++k);
            if (!join(to, dir, name))
            {
                out = 0;
                break;
            }
            file_name_fit(to);
            out = Fcreate(to, 0);
            if (out < 0)
            {
                wrong("can't be written", to);
                out = 0;
                break;
            }
            printf("%s\n", to);
            left = size;
        }
        if (Fwrite((int)out, n, buf) != n)
        {
            wrong("the disk is full", to);
        }
        left -= n;
    }
    if (out)
    {
        Fclose((int)out);
    }
    Fclose((int)in);
}

int main(int argc, char **argv)
{
    int i;
    long size;
    if (argc < 4)
    {
        printf("SPLIT KB folder file...\n");
        return 1;
    }
    Psignal(15, stop);
    size = atol(argv[1]) * 1024;
    size = size > 0 ? size : 720 * 1024L;
    for (i = 3; i < argc; i++)
    {
        cut(argv[i], argv[2], size);
    }
    return bad;
}
