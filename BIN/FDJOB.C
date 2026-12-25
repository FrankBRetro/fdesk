/* FDJOB: copies, moves and deletes for FDesk, as a process of its own, so that the desktop can go on.
 * What to do is in the environment: FDJOB=C, M or D, the folder, and the paths, each in a line. With c or m the
 * second line is not a folder but the new path of the one that follows. It answers on its standard output:
 *     P 420 NAME       so many thousandths are done, and what is being done
 *     E text           something went wrong; it goes on with the next path
 * Its end code is 0, or 1 if anything went wrong, or 2 if it was stopped.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <folder.h>
#include <tos.h>

#define ROOM 140
static double all, done;
static int stopped, bad, last = -1;
static char *buf;
static long size;

static void stop(long signal)
{
    (void)signal;
    stopped = 1;
}

static void say(int kind, const char *text, const char *name)
{
    printf("%c %s%s\n", kind, text, name);
    fflush(stdout);
}

static void wrong(const char *what, const char *path)
{
    char b[80];
    if (!stopped)
    {
        sprintf(b, "%s ", what);
        say('E', b, file_name(path));
        bad = 1;
    }
}

static void progress(const char *path, double more)
{
    int now;
    char b[12];
    static char was[ROOM];
    done += more;
    now = all > 0 ? (int)(done * 1000 / all) : 0;
    now = now > 1000 ? 1000 : now;
    if (now / 10 != last / 10 || strcmp(was, path))
    {
        last = now;
        strcpy(was, path);
        sprintf(b, "%d ", now);
        say('P', b, file_name(path));
    }
}

static int join(char *b, const char *dir, const char *name)
{
    int n = strlen(dir);
    if (n + strlen(name) > 125)
    {
        wrong("The path is too long:", name);
        return 0;
    }
    sprintf(b, n && dir[n-1] != '\\' ? "%s\\%s" : "%s%s", dir, name);
    return 1;
}

static int is_folder(const char *p)
{
    return strlen(p) <= 3 || (Fattrib(p, 0, 0) >= 0 && Fattrib(p, 0, 0) & 16);
}

static int is_there(const char *p)
{
    return Fattrib(p, 0, 0) >= 0;
}

/* how much there is to do: a file counts as its size and a little more */
static void measure(const char *p, long bytes)
{
    FILEINFO *v;
    char b[ROOM];
    int i, n;
    if (stopped)
    {
        return;
    }
    all += 2000;
    if (!is_folder(p))
    {
        all += bytes;
        return;
    }
    if (!join(b, p, "*.*") || (n = folder_read(b, &v)) < 0)
    {
        return;
    }
    for (i = 0; i < n; i++)
    {
        if (v[i].folder)
        {
            if (join(b, p, v[i].name))
            {
                measure(b, 0);
            }
        }
        else
        {
            all += 2000.0 + v[i].size;
        }
    }
    free(v);
}

static long size_of(const char *p)
{
    long h = Fopen(p, 0), n = 0;
    if (h >= 0)
    {
        n = Fseek(0, (int)h, 2);
        Fclose((int)h);
    }
    return n;
}

static int copy_file(const char *from, const char *to)
{
    long a = Fopen(from, 0), b, n = 0;
    short when[2] = { 0, 0 };
    int ok = 1, attr = (int)Fattrib(from, 0, 0);
    progress(from, 0);
    if (a < 0)
    {
        wrong("Can't be read:", from);
        return 0;
    }
    if (is_there(to))
    {
        Fattrib(to, 1, 0);
    }
    b = Fcreate(to, 0);
    if (b < 0)
    {
        Fclose((int)a);
        wrong("Can't be written:", to);
        return 0;
    }
    Fdatime(when, (int)a, 0);
    while (ok && !stopped && (n = Fread((int)a, size, buf)) > 0)
    {
        if (Fwrite((int)b, n, buf) != n)
        {
            ok = 0;
            wrong("The disk is full:", to);
        }
        progress(from, (double)n);
    }
    if (n < 0)
    {
        ok = 0;
        wrong("Can't be read:", from);
    }
    if (ok && when[1])
    {
        Fdatime(when, (int)b, 1);
    }
    Fclose((int)a);
    if (Fclose((int)b) < 0 && ok)
    {
        ok = 0;
        wrong("The disk is full:", to);
    }
    if (!ok || stopped)
    {
        Fdelete(to);
        return 0;
    }
    if (attr > 0 && attr & 1)
    {
        Fattrib(to, 1, attr & 7);
    }
    progress(from, 2000);
    return 1;
}

static int copy(const char *from, const char *to)
{
    FILEINFO *v;
    char a[ROOM], b[ROOM];
    int i, n, ok = 1;
    if (stopped)
    {
        return 0;
    }
    if (!is_folder(from))
    {
        return copy_file(from, to);
    }
    if (!is_folder(to) && Dcreate(to) < 0)
    {
        wrong("The folder can't be made:", to);
        return 0;
    }
    if (!join(a, from, "*.*") || (n = folder_read(a, &v)) < 0)
    {
        wrong("Can't be read:", from);
        return 0;
    }
    for (i = 0; i < n && !stopped; i++)
    {
        if (!join(a, from, v[i].name) || !join(b, to, v[i].name))
        {
            ok = 0;
            continue;
        }
        file_name_fit(b);
        ok &= copy(a, b);
    }
    free(v);
    progress(from, 2000);
    return ok && !stopped;
}

static int delete(const char *p)
{
    FILEINFO *v;
    char a[ROOM];
    int i, n, ok = 1;
    if (stopped)
    {
        return 0;
    }
    if (!is_there(p))
    {
        return 1;                                       /* somebody was faster */
    }
    if (!is_folder(p))
    {
        progress(p, 2000);
        if (Fdelete(p) < 0)
        {
            wrong("Can't be deleted:", p);
            return 0;
        }
        return 1;
    }
    if (strlen(p) < 4 || !join(a, p, "*.*"))            /* never a whole disk */
    {
        return 0;
    }
    n = folder_read(a, &v);
    for (i = 0; i < n && !stopped; i++)
    {
        ok &= join(a, p, v[i].name) && delete(a);
    }
    free(v);
    if (!ok || stopped)
    {
        return 0;
    }
    progress(p, 2000);
    if (Ddelete(p) < 0)
    {
        wrong("Can't be deleted:", p);
        return 0;
    }
    return 1;
}

int main(void)
{
    char *s = getenv("FDJOB"), *q, *paths, to[ROOM], b[ROOM];
    int what, i, exact;
    if (!s || !(q = strchr(s, '\n')))
    {
        printf("This program belongs to FDesk, which starts it by itself.\r\n");
        return 1;
    }
    Psignal(15, stop);
    exact = *s >= 'a';
    what = *s & 0xdf;
    s = q + 1;
    q = strchr(s, '\n');
    if (!q)
    {
        return 1;
    }
    sprintf(to, "%.*s", (int)(q - s), s);
    paths = q + 1;
    for (size = 65536; size > 1024 && (buf = malloc(size)) == NULL; size /= 2)
    {
    }
    if (!buf)
    {
        wrong("Not enough memory", "");
        return 1;
    }
    for (i = 0; i < 2; i++)                             /* first how much it is, then the work */
    {
        for (s = paths; *s && !stopped; )
        {
            char p[ROOM];
            int n = strcspn(s, "\n"), same;
            sprintf(p, "%.*s", n > 126 ? 126 : n, s);
            s += n + (s[n] != 0);
            n = strlen(p);
            if (n > 3 && p[n-1] == '\\')
            {
                p[n-1] = 0;
            }
            same = what == 'M' && (*p & 0xdf) == (*to & 0xdf);
            if (!i)
            {
                if (same)
                {
                    all += 2000;
                }
                else
                {
                    measure(p, what == 'D' || is_folder(p) ? 0 : size_of(p));
                }
                continue;
            }
            if (what == 'D')
            {
                delete(p);
                continue;
            }
            if (exact)
            {
                strcpy(b, to);
            }
            else if (n <= 3)                            /* a whole disk: what is on it */
            {
                strcpy(b, to);
            }
            else if (!join(b, to, file_name(p)))
            {
                continue;
            }
            else
            {
                file_name_fit(b);
            }
            if (same)
            {
                progress(p, 2000);
                if (!is_there(b) && Frename(0, p, b) >= 0)
                {
                    continue;
                }
                if (!is_folder(p) && is_there(b) && Fdelete(b) >= 0 && Frename(0, p, b) >= 0)
                {
                    continue;
                }
            }
            if (copy(p, b) && what == 'M')
            {
                double keep = done;
                delete(p);
                done = keep;
            }
        }
    }
    return stopped ? 2 : bad;
}
