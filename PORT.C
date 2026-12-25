/* The port for scripts, "FDESK": what other programs can ask for, through STREX.
 *   OPEN path              a folder in a window, or a file as with a double click
 *   SOURCE [path]          tells the source's folder, or goes to another one there       DEST [path]     the same for the destination
 *   FILES [mask]           what is in the source, a line each; folders end in \
 *   SELECT mask            chooses in the source; SELECT * all, SELECT without a mask nothing       SELECTED    the paths of what is chosen
 *   ACTION name            does one of the actions       ACTIONS    their names       DO line    a line as in the actions: DO Shell lha x {f}
 *   COPY path TO folder    MOVE path TO folder    TRASH path    without questions, beside FDesk where the system can
 *   JOBS                   how many of those still go on     START program [args]     DOCK    the programs in the dock
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <formlow.h>
#include <strex.h>
#include <table.h>

static void open_later(char *a)
{
    if (!*a || file_is_folder(a))
    {
        open_folder(a);
    }
    else
    {
        open_path(a);
    }
}

static void action_later(char *a)
{
    ACTION *q = action_find(a);
    if (q)
    {
        action_do(q);
    }
}

static void do_later(char *a)
{
    line_do(a, NULL, NULL, NULL, 0);
}

static int kind;
static void job_later(char *a)
{
    char *to = strchr(a, '\n');
    if (to)
    {
        *to++ = 0;
    }
    job(kind, a, to, NULL);
}

static void start_later(char *a)
{
    char *t = strchr(a, ' ');
    if (t)
    {
        *t++ = 0;
    }
    start(a, t ? t : "", NULL);
}

/* the names in the source: all that fit the mask, or the paths of those that are chosen */
static long list(const char *mask, int chosen)
{
    FORM *f = source();
    CONTROL *c;
    char *b, *q;
    int i, n;
    long r = 1;
    if (!f)
    {
        return strex_fail("There is no source.");
    }
    c = files_of(f);
    if (chosen)
    {
        strex_result(files_picked(c));
        return STREX_OK;
    }
    n = table_rows(c);
    for (i = 0; i < n; i++)
    {
        const FILEINFO *v = (const FILEINFO *)table_tag(c, i);
        r += v ? strlen(v->name) + 2 : 0;
    }
    b = q = malloc(r);
    if (!b)
    {
        return strex_fail("There is not enough memory.");
    }
    *b = 0;
    for (i = 0; i < n; i++)
    {
        const FILEINFO *v = (const FILEINFO *)table_tag(c, i);
        if (v && (!*mask || _fits(mask, v->name)))
        {
            q += sprintf(q, "%s%s%s", q > b ? "\n" : "", v->name, v->folder ? "\\" : "");
        }
    }
    strex_result(b);
    free(b);
    return STREX_OK;
}

static long choose(const char *mask)
{
    FORM *f = source();
    CONTROL *c;
    int i, n = 0;
    char b[12];
    if (!f)
    {
        return strex_fail("There is no source.");
    }
    c = files_of(f);
    table_pick(c, -1, 0);
    for (i = 0; *mask && i < table_rows(c); i++)
    {
        const FILEINFO *v = (const FILEINFO *)table_tag(c, i);
        if (v && strcmp(v->name, "..") && _fits(mask, v->name))
        {
            table_pick(c, i, 1);
            n++;
        }
    }
    ctl_redraw(c);
    status(f);
    sprintf(b, "%d", n);
    strex_result(b);
    return STREX_OK;
}

static long side(FORM *f, const char *path)
{
    if (!f)
    {
        return strex_fail("There is no such window.");
    }
    if (*path)
    {
        if (!file_is_folder(path))
        {
            return strex_fail("There is no such folder.");
        }
        go_to(f, path);
    }
    strex_result(files_folder(files_of(f)));
    return STREX_OK;
}

static long command(char *cmd, char *arg)
{
    static const char *const jobs_[] = { "COPY", "MOVE", "TRASH" };
    char *b, *q;
    int i;
    if (!strcmp(cmd, "OPEN"))
    {
        if (*arg && !file_is_folder(arg) && !_file_kind(arg))
        {
            return strex_fail("There is no such file.");
        }
        strex_later(open_later, arg);
        return STREX_OK;
    }
    if (!strcmp(cmd, "SOURCE"))
    {
        return side(source(), arg);
    }
    if (!strcmp(cmd, "DEST"))
    {
        return side(dest(), arg);
    }
    if (!strcmp(cmd, "FILES"))
    {
        return list(arg, 0);
    }
    if (!strcmp(cmd, "SELECTED"))
    {
        return list("", 1);
    }
    if (!strcmp(cmd, "SELECT"))
    {
        return choose(arg);
    }
    if (!strcmp(cmd, "ACTION"))
    {
        if (!action_find(arg))
        {
            return strex_fail("There is no such action.");
        }
        strex_later(action_later, arg);
        return STREX_OK;
    }
    if (!strcmp(cmd, "ACTIONS") || !strcmp(cmd, "DOCK"))
    {
        int all = *cmd == 'A' ? nactions : ndocked;
        b = q = malloc(all * 26L + 1);
        if (!b)
        {
            return strex_fail("There is not enough memory.");
        }
        *b = 0;
        for (i = 0; i < all; i++)
        {
            q += sprintf(q, "%s%.24s", i ? "\n" : "", *cmd == 'A' ? action[i]->name : docked[i].name);
        }
        strex_result(b);
        free(b);
        return STREX_OK;
    }
    if (!strcmp(cmd, "DO"))
    {
        strex_later(do_later, arg);
        return STREX_OK;
    }
    if (!strcmp(cmd, "JOBS"))
    {
        char t[12];
        sprintf(t, "%d", jobs());
        strex_result(t);
        return STREX_OK;
    }
    if (!strcmp(cmd, "START"))
    {
        strex_later(start_later, arg);
        return STREX_OK;
    }
    for (i = 0; i < 3; i++)
    {
        if (!strcmp(cmd, jobs_[i]))
        {
            q = i < 2 ? strstr(arg, " TO ") : NULL;
            if (!q && i < 2)
            {
                q = strstr(arg, " to ");
            }
            if (i < 2 && (!q || !file_is_folder(q + 4)))
            {
                return strex_fail("TO and a folder are expected.");
            }
            if (q)
            {
                *q = '\n';
                memmove(q + 1, q + 4, strlen(q + 4) + 1);
                *q = 0;
            }
            if (!file_is_folder(arg) && !_file_kind(arg))
            {
                return strex_fail("There is no such file.");
            }
            if (q)
            {
                *q = '\n';
            }
            kind = i == 0 ? J_COPY : i == 1 ? J_MOVE : J_TRASH;
            strex_later(job_later, arg);
            return STREX_OK;
        }
    }
    return STREX_UNKNOWN;
}

void port_open(void)
{
    strex_open("FDESK", command);
}
