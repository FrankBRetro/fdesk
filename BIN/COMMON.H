/* What FDesk's command-line programs share. They work in any shell too. A program is one file, with this in it.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <folder.h>
#include <tos.h>
#define ROOM 140

static int stopped, bad;
static void stop(long signal)
{
    (void)signal;
    stopped = 1;
}

static int wrong(const char *what, const char *path)
{
    printf("%s: %s\n", path, what);
    bad = 1;
    return 0;
}

static int join(char *b, const char *dir, const char *name)
{
    int n = strlen(dir);
    if (n + strlen(name) > 125)
    {
        return wrong("the path is too long", name);
    }
    sprintf(b, n && dir[n-1] != '\\' && dir[n-1] != '/' ? "%s\\%s" : "%s%s", dir, name);
    return 1;
}

static int is_folder(const char *p)
{
    long a = Fattrib(p, 0, 0);
    return strlen(p) <= 3 || (a >= 0 && a & 16);
}

static void slash_off(char *p)
{
    int n = strlen(p);
    if (n > 3 && (p[n-1] == '\\' || p[n-1] == '/'))
    {
        p[n-1] = 0;
    }
}

/* calls each(path, info, deep) for a file or folder and all that is in it; info is NULL for the first one */
static void walk(const char *path, const FILEINFO *info, int deep, void (*each)(const char *path, const FILEINFO *info, int deep))
{
    FILEINFO *v;
    char p[ROOM];
    int i, n;
    if (stopped)
    {
        return;
    }
    each(path, info, deep);
    if (!is_folder(path) || !join(p, path, "*.*"))
    {
        return;
    }
    n = folder_read(p, &v);
    if (n < 0)
    {
        wrong("can't be read", path);
        return;
    }
    for (i = 0; i < n && !stopped; i++)
    {
        if (!join(p, path, v[i].name))
        {
            continue;
        }
        if (v[i].folder)
        {
            walk(p, &v[i], deep + 1, each);
        }
        else
        {
            each(p, &v[i], deep + 1);
        }
    }
    free(v);
}
