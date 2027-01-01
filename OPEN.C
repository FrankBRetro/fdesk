/* What happens when something is opened: folders, programs, and files with the program for their kind.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <share.h>
#include <formlow.h>
#include <tos.h>

/* ---- starting ---- */

/* 1: it runs, or it has run already */
int start(const char *path, const char *tail, const char *folder)
{
    char dir[ROOM], t[128];
    int drive = Dgetdrv(), ok;
    if (!file_is_program(path))
    {
        return 0;
    }
    if (aes_count == 1)
    {
        layout_save();                                  /* who knows how it ends */
    }
    (void)folder;                                       /* GEM starts programs in their own folder */
    Dgetpath(dir, 0);
    sprintf(t, "%.125s", tail);
    ok = program_run(path, t);
    Dsetdrv(drive);
    if (aes_count == 1)                                 /* files may have changed */
    {
        drives();
        look_again(-1);
    }
    return ok;
}

static void run(const char *path, const char *tail)
{
    if (!start(path, tail, NULL))
    {
        app_say("The program could not be started.");
    }
}

void start_with(const char *path, const char *paths)
{
    char tail[128], p[ROOM];
    int n = 0, left = 0;
    if (share_running(path) >= 0)               /* it gets a message, instead of being started once more */
    {
        while (one_line(&paths, p))
        {
            slash_off(p);
            left |= !share_open(path, p);
        }
        if (!left)
        {
            return;
        }
    }
    left = 0;
    while (one_line(&paths, p))
    {
        slash_off(p);
        if (n + strlen(p) + 3 > 125)
        {
            left++;
            continue;
        }
        n += sprintf(tail + n, strchr(p, ' ') ? "%s\"%s\"" : "%s%s", n ? " " : "", p);
    }
    tail[n] = 0;
    if (left)
    {
        app_say("Not all the names fit into a command line, which has room for 125 letters. The program gets the first ones.");
    }
    run(path, tail);
}

static int ends(const char *p, const char *e)
{
    int n = strlen(p), k = strlen(e);
    return n > k && !stricmp(p + n - k, e);
}

/* what is to be done with such files: a line for line_do, or NULL */
static const char *kind_does(const char *path)
{
    int i;
    for (i = DROPS; i < nwhen; i++)
    {
        if (*when[i].does && _fits(when[i].what, file_name(path)))
        {
            return when[i].does;
        }
    }
    return NULL;
}

/* SpriNTtoDOS: the launcher's list says which program opens which files, in EMUDESK.INF. 1: it has been started */
static int installed(const char *path)
{
    char name[ROOM], *t, *p, *q, *e = strrchr(file_name(path), '.');
    const char *home = getenv("SPRINTDIR");
    int h, done = 0;
    long n;
    if (!e || !home)
    {
        return 0;
    }
    sprintf(name, "%.100s\\EMUDESK.INF", home);
    h = (int)Fopen(name, 0);
    if (h < 0)
    {
        return 0;
    }
    n = Fseek(0L, h, 2);
    Fseek(0L, h, 0);
    t = n > 0 ? malloc(n + 1) : NULL;
    if (t)
    {
        n = Fread(h, n, t);
        t[n < 0 ? 0 : n] = 0;
        for (p = strtok(t, "\r\n"); p && !done; p = strtok(NULL, "\r\n"))     /* #G 04 06 C:\...\FVIEW.APP@ *.GIF@ ... */
        {
            q = strchr(p, '@');
            if (strlen(p) < 12 || p[0] != '#' || !q || strncmp(q, "@ *", 3))
            {
                continue;
            }
            *q = 0;
            q += 3;
            if (strchr(q, '@'))
            {
                *strchr(q, '@') = 0;
                if (!stricmp(q, e) && file_is_program(p + 9))
                {
                    start_with(p + 9, path);
                    done = 1;
                }
            }
        }
        free(t);
    }
    Fclose(h);
    return done;
}

void open_path(const char *path)
{
    char b[200], pattern[12];
    const char *e = strrchr(file_name(path), '.'), *does;
    int i;
    if (!_file_kind(path))
    {
        sprintf(b, "%.60s is not there any more.", leaf(path));
        app_say(b);
        return;
    }
    if (file_is_folder(path))
    {
        open_folder(path);
        return;
    }
    if (file_is_program(path))
    {
        char tail[61] = "";
        if ((ends(path, ".TTP") || ends(path, ".GTP")) && !app_ask("What should the program be given? File names, options, or nothing:", tail, 61))
        {
            return;
        }
        run(path, tail);
        return;
    }
    does = kind_does(path);
    if (does)
    {
        what_do(does, path, NULL, NULL);
        return;
    }
    if (installed(path))
    {
        return;
    }
    if (!e || picture_of(path) == picture_of("A.TXT") || picture_of(path) == picture_of("A.C") || ends(path, ".IMG"))
    {
        view_file(path);
        return;
    }
    sprintf(b, "[2][FDesk does not know yet what to|do with files that end in %.6s][Show it|Choose...|Cancel]", e);
    i = app_alert(1, b);
    if (i == 1)
    {
        view_file(path);
    }
    else if (i == 2 && strlen(e) < 9)
    {
        sprintf(pattern, "*%s", e);
        if (when_ask(pattern) && (does = kind_does(path)) != NULL)
        {
            what_do(does, path, NULL, NULL);
        }
    }
}

void view_paths(const char *s)
{
    char p[ROOM];
    int n = 0;
    while (one_line(&s, p) && n++ < 4)
    {
        if (file_is_folder(p))
        {
            open_folder(p);
        }
        else
        {
            view_file(p);
        }
    }
}
