/* PROTECT WHAT PATH...   changes files, and all that is in folders. WHAT is one or more of
 *     +r -r   read-only or not      +h -h   hidden or not      now   the date and time of this moment
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "COMMON.H"
static int on, off, now;
static long done;

static void change(const char *path, const FILEINFO *info, int deep)
{
    long a = Fattrib(path, 0, 0);
    (void)info;
    (void)deep;
    if (a < 0 || a & 16)
    {
        return;
    }
    if (now)
    {
        long h;
        if (a & 1)
        {
            Fattrib(path, 1, (int)a & ~1);
        }
        h = Fopen(path, 2);
        if (h < 0)
        {
            wrong("can't be changed", path);
        }
        else
        {
            unsigned short when[2];
            when[0] = (unsigned short)Tgettime();
            when[1] = (unsigned short)Tgetdate();
            Fdatime(when, (int)h, 1);
            Fclose((int)h);
        }
    }
    a = ((a | on) & ~off) & 0x27;
    if ((on || off || now) && Fattrib(path, 1, (int)a) < 0)
    {
        wrong("can't be changed", path);
        return;
    }
    done++;
}

int main(int argc, char **argv)
{
    int i;
    for (i = 1; i < argc; i++)
    {
        const char *s = argv[i];
        if (!strcmp(s, "now"))
        {
            now = 1;
        }
        else if ((*s == '+' || *s == '-') && s[1] && !s[2] && strchr("rh", s[1]))
        {
            *(*s == '+' ? &on : &off) |= s[1] == 'r' ? 1 : 2;
        }
        else
        {
            break;
        }
    }
    if (i == 1 || i == argc)
    {
        printf("PROTECT +r|-r|+h|-h|now... path...\n");
        return 1;
    }
    Psignal(15, stop);
    for (; i < argc; i++)
    {
        slash_off(argv[i]);
        walk(argv[i], NULL, 0, change);
    }
    printf("%ld files changed\n", done);
    return bad;
}
