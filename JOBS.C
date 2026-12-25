/* Copying, moving and deleting, and programs in the background, each with a window that shows how far it is; and the trash.
 * Under MiNT and MultiTOS every job is a process of its own, FDJOB.TTP or a program, so that one can go on with other things and
 * start more jobs. A plain TOS cannot do that: there FDesk does the work itself, and only its window and the Stop button answer.
 * What is thrown away goes into the folder \TRASH of its own disk, which needs no copying. Floppies have none.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <formlow.h>
#include <tos.h>

int use_trash = 1, ask_first;
static int working, stop;
static long done, all;
static const char *const doing[] = { "Copying", "Moving", "Into the trash", "Deleting" };

typedef struct JOB
{
    TASK  t;
    FORM *w;                            /* its window. It comes after a moment, so that short jobs have none */
    RUN  *run;
    int   what, wait, stopped;          /* what: J_COPY..., or -1: a program */
    char *paths, to[ROOM], title[70];
    char *out;                          /* what a program has printed */
    long  n, room;
    char  line[160], error[120];
    int   nline;
    struct JOB *next;
} JOB;
static JOB *first;
#define MOST_OUTPUT 60000

char *in_words(double n, char *b)
{
    if (n < 1000)
    {
        sprintf(b, n == 1 ? "1 byte" : "%d bytes", (int)n);
    }
    else if (n < 1000 * 1024.0)
    {
        sprintf(b, "%.0f KB", n / 1024);
    }
    else if (n < 1000 * 1048576.0)
    {
        sprintf(b, "%.1f MB", n / 1048576);
    }
    else
    {
        sprintf(b, "%.1f GB", n / 1073741824.0);
    }
    return b;
}

static int join(char *to, const char *folder, const char *name)
{
    int n = strlen(folder);
    if (n + strlen(name) > 125)
    {
        return 0;
    }
    sprintf(to, n && folder[n-1] != '\\' ? "%s\\%s" : "%s%s", folder, name);
    return 1;
}

void size_of(const char *path, long *files, long *folders, double *bytes)
{
    FILEINFO *v;
    char p[ROOM];
    int i, n;
    if (!join(p, path, "*.*") || (n = folder_read(p, &v)) < 0)
    {
        return;
    }
    for (i = 0; i < n; i++)
    {
        if (!v[i].folder)
        {
            ++*files;
            *bytes += v[i].size;
        }
        else if (++*folders, join(p, path, v[i].name))
        {
            size_of(p, files, folders, bytes);
        }
    }
    free(v);
}

/* ---- the window ---- */

/* before each file */
static int step(const char *path)
{
    if (frm_busy.win)
    {
        ctl_set_text(&busy_file, file_name(path));
        ctl_set(&busy_bar, all ? done * 100 / all : 0);
        if (!app_poll())
        {
            stop = 1;
        }
        graf_mouse(BUSYBEE, NULL);
    }
    done++;
    return !stop;
}

void on_busy_stop(FORM *f, CONTROL *c)
{
    JOB *j;
    (void)c;
    for (j = first; j; j = j->next)
    {
        if (j->w == f)
        {
            j->stopped = 1;
            task_stop(&j->t);
            return;
        }
    }
    stop = 1;
}

void on_busy_close(FORM *f, CONTROL *c)
{
    on_busy_stop(f, c);
    f->tag = -1;                                        /* it goes when the job has ended */
}

/* ---- the trash ---- */

static int in_trash(const char *p)
{
    char t[12];
    sprintf(t, "%.7s", p + 2);
    return p[1] == ':' && (!stricmp(t, "\\TRASH\\") || !stricmp(p + 2, "\\TRASH"));
}

/* another name if there is such a file in the trash already: "Letter (2).txt", or LETTER~2.TXT */
static int unused_name(char *to)
{
    char name[ROOM], b[ROOM], *n = (char *)file_name(to), *e;
    int i, longer = file_name_max(to) > 12, stem;
    strcpy(name, n);
    e = strrchr(name, '.');
    stem = e && e > name ? e - name : strlen(name);
    e = name + stem;
    for (i = 2; i < 100; i++)
    {
        if (longer)
        {
            sprintf(b, "%.*s (%d)%s", stem, name, i, e);
        }
        else
        {
            sprintf(b, "%.*s~%d%s", stem > (i > 9 ? 5 : 6) ? (i > 9 ? 5 : 6) : stem, name, i, e);
        }
        if (n - to + strlen(b) > 125)
        {
            return 0;
        }
        strcpy(n, b);
        if (!_file_kind(to))
        {
            return 1;
        }
    }
    return 0;
}

static int throw_away(const char *path)
{
    char dir[12], to[ROOM], from[ROOM];
    strcpy(from, path);
    slash_off(from);
    sprintf(dir, "%c:\\TRASH", *path);
    if (!file_is_folder(dir) && !folder_make(dir))
    {
        return 0;
    }
    if (!join(to, dir, file_name(from)) || (_file_kind(to) && !unused_name(to)))
    {
        return 0;
    }
    return Frename(0, from, to) >= 0;
}

/* the disks that can have one: not A:, B: and MiNT's U: */
static int next_trash(int drive, char *path)
{
    for (drive++; drive < 26; drive++)
    {
        sprintf(path, "%c:\\TRASH", 'A' + drive);
        if (drive > 1 && drive != 'U' - 'A' && drive_there(drive) && file_is_folder(path))
        {
            return drive;
        }
    }
    return -1;
}

void trash_look(void)
{
    char p[16];
    int d = -1, full = 0;
    while (!full && (d = next_trash(d, p)) >= 0)
    {
        FILEINFO *v;
        strcat(p, "\\*.*");
        if (folder_read(p, &v) > 0)
        {
            full = 1;
        }
        free(v);
    }
    if (ctl_value(&desk_trash) != full)
    {
        ctl_set(&desk_trash, full);
    }
}

/* ---- a job ---- */

static int work(int what, const char *paths, const char *to)
{
    const char *s;
    char p[ROOM], now[ROOM];
    long folders = 0;
    double bytes = 0;
    int n = 0;
    working = 1;
    stop = 0;
    done = all = 0;
    graf_mouse(BUSYBEE, NULL);
    if (what != J_TRASH)
    {
        for (s = paths; one_line(&s, p); )
        {
            if (what == J_MOVE && (*p & 0xdf) == (*to & 0xdf))
            {
                all++;                                  /* it only gets another name */
            }
            else if (file_is_folder(p))
            {
                size_of(p, &all, &folders, &bytes);
            }
            else
            {
                all++;
            }
        }
        if (what == J_MOVE)
        {
            all *= (*paths & 0xdf) == (*to & 0xdf) ? 1 : 2;     /* copied, then deleted */
        }
        if (all > 3)
        {
            ctl_set_text(&busy_what, doing[what]);
            ctl_set_text(&busy_file, "");
            ctl_set(&busy_bar, 0);
            form_show(&frm_busy);
        }
        folder_step = step;
        n = what == J_COPY ? files_copy(paths, to) : what == J_MOVE ? files_move(paths, to) : files_delete(paths);
        folder_step = NULL;
    }
    else
    {
        for (s = paths; one_line(&s, p); )
        {
            if (throw_away(p))
            {
                n++;
                continue;
            }
            slash_off(p);
            graf_mouse(ARROW, NULL);
            {
                char q[220];
                sprintf(q, "%.60s cannot be put into the trash. Delete it for good?", file_name(p));
                if (app_yes(q))
                {
                    n += files_delete(p);
                }
            }
            graf_mouse(BUSYBEE, NULL);
        }
    }
    graf_mouse(ARROW, NULL);
    if (frm_busy.win)
    {
        form_close(&frm_busy);
    }
    if (what != J_COPY)                                 /* icons on the desktop follow */
    {
        for (s = paths; one_line(&s, p); )
        {
            slash_off(p);
            if (is_drive(p) || _file_kind(p))
            {
                continue;
            }
            gone(p, what == J_MOVE && join(now, to, file_name(p)) && _file_kind(now) ? now : NULL);
        }
    }
    working = 0;
    look_again(-1);
    trash_look();
    return n;
}

/* ---- jobs of their own ---- */

int jobs(void)
{
    JOB *j;
    int n = 0;
    for (j = first; j; j = j->next)
    {
        n++;
    }
    return n + working;
}

/* the windows that show a folder in which something has changed */
static void look_around(JOB *j)
{
    const char *s;
    char p[ROOM], was[ROOM] = "";
    if (j->what < 0)
    {
        look_again(-1);                                 /* who knows what it did */
        return;
    }
    if (*j->to)
    {
        look_there(j->to);
    }
    if (j->what == J_COPY)
    {
        return;
    }
    for (s = j->paths; one_line(&s, p); )
    {
        char now[ROOM];
        slash_off(p);
        if (!is_drive(p) && !_file_kind(p))             /* icons on the desktop follow */
        {
            gone(p, j->what == J_MOVE && join(now, j->to, file_name(p)) && _file_kind(now) ? now : NULL);
        }
        *(char *)file_name(p) = 0;
        if (strcmp(p, was))
        {
            strcpy(was, p);
            look_there(p);
        }
    }
    trash_look();
}

static void job_window(JOB *j)
{
    GRECT r;
    JOB *k;
    int n = 0;
    j->w = form_new(&frm_busy);
    if (!j->w)
    {
        return;
    }
    ctl_set_text(form_control(j->w, "what"), j->title);
    ctl_hide(form_control(j->w, "bar"), j->what < 0);
    if (!form_show(j->w))
    {
        form_drop(j->w);
        j->w = NULL;
        return;
    }
    for (k = first; k; k = k->next)
    {
        n += k->w != NULL;
    }
    form_where(j->w, &r);
    form_place(j->w, r.x + (n - 1) % 4 * 2 * app_cw, r.y + (n - 1) % 4 * 2 * app_ch, r.w, r.h);
}

/* a whole line from FDJOB, or the last one that a program has printed */
static void job_line(JOB *j)
{
    char *s = j->line;
    if (j->what < 0)
    {
        if (j->w && *s)
        {
            ctl_set_text(form_control(j->w, "file"), s);
        }
        return;
    }
    if (*s == 'P' && j->w)
    {
        int n = (int)strtol(s + 1, &s, 10);
        ctl_set_text(form_control(j->w, "file"), *s ? s + 1 : s);
        ctl_set(form_control(j->w, "bar"), n / 10);
    }
    else if (*s == 'E' && !*j->error)
    {
        sprintf(j->error, "%.119s", s + 2);
    }
}

static void job_heard(JOB *j, const char *s, int n)
{
    if (j->what < 0 && j->n + n < MOST_OUTPUT)
    {
        if (j->n + n + 1 > j->room)
        {
            char *p = realloc(j->out, j->room + n + 2000);
            if (p)
            {
                j->out = p;
                j->room += n + 2000;
            }
        }
        if (j->n + n + 1 <= j->room)
        {
            memcpy(j->out + j->n, s, n);
            j->n += n;
        }
    }
    for (; n--; s++)
    {
        if (*s == '\n' || *s == '\r')
        {
            j->line[j->nline] = 0;
            if (j->nline)
            {
                job_line(j);
            }
            j->nline = 0;
        }
        else if (j->nline < 159)
        {
            j->line[j->nline++] = *s;
        }
    }
}

static void job_end(JOB *j)
{
    JOB **p;
    RUN *r = j->run;
    int ok = !j->stopped && !j->t.code && !*j->error;
    for (p = &first; *p && *p != j; p = &(*p)->next)
    {
    }
    if (*p)
    {
        *p = j->next;
    }
    if (j->w)
    {
        FORM *w = j->w;
        form_drop(w);
        form_close(w);
    }
    look_around(j);
    if (*j->error)
    {
        app_say(j->error);
    }
    else if (j->what >= 0 && !ok && !j->stopped)
    {
        app_say("The job has ended before it was done.");
    }
    else if (j->what < 0 && j->n && !(r && r->quiet && !j->t.code))
    {
        view_text(j->title, j->out, j->n);
    }
    else if (j->what < 0 && j->t.code && !j->stopped)
    {
        char b[140];
        sprintf(b, "%.60s has ended with the code %d.", j->title, j->t.code);
        app_say(b);
    }
    free(j->out);
    free(j->paths);
    free(j);
    run_on(r, ok);
}

/* five times a second while there is anything to look after */
static void beat(FORM *f, CONTROL *c)
{
    static int inside;
    JOB *j;
    char b[257];
    int n, k;
    (void)f;
    (void)c;
    static int turn;
    hints();
    if (++turn >= (first || hover() ? 10 : 2))          /* every two seconds */
    {
        turn = 0;
        dock_look();
    }
    if (inside)
    {
        return;                                         /* a message of ours is on the screen */
    }
    inside = 1;
    for (j = first; j; j = j->next)
    {
        for (k = 0; k < 20 && (n = task_read(&j->t, b, 256)) > 0; k++)
        {
            job_heard(j, b, n);
        }
        if (n < 0)
        {
            job_end(j);
            break;                                      /* the list is another one now */
        }
        if (!j->w && ++j->wait > 3)
        {
            job_window(j);
        }
    }
    inside = 0;
    clock_look();
}

void clock_look(void)
{
    int dots = dock_shown() && aes_count != 1;
    app_every(first ? 200 : hover() ? 250 : dots ? 1000 : 0, first || hover() || dots ? beat : NULL);
}

static JOB *job_new(int what, const char *title, const char *paths, const char *to, RUN *r)
{
    JOB *j = calloc(1, sizeof(JOB));
    if (!j)
    {
        return NULL;
    }
    j->what = what;
    j->run = r;
    sprintf(j->title, "%.69s", title);
    j->paths = copy_of(paths);
    strcpy(j->to, to);
    if (!j->paths)
    {
        free(j);
        return NULL;
    }
    return j;
}

static void job_begins(JOB *j)
{
    JOB **p;
    for (p = &first; *p; p = &(*p)->next)
    {
    }
    *p = j;
    clock_look();
}

/* 1: a process does it. 0: this system cannot, or FDJOB.TTP is not there */
static int apart(int how, const char *paths, const char *to, RUN *r)
{
    char prg[ROOM], title[70], *b, code;
    int what = how & 3;
    JOB *j;
    int ok;
    sprintf(prg, "%sBIN\\FDJOB.TTP", home);
    if (aes_count == 1 || !_file_kind(prg) || (b = malloc(strlen(paths) + 170)) == NULL)
    {
        return 0;
    }
    code = what == J_COPY ? 'C' : what == J_MOVE ? 'M' : 'D';
    sprintf(b, "FDJOB=%c\n%s\n%s", how & J_AS ? code | 32 : code, to, paths);
    sprintf(title, *to ? "%s to %.50s" : "%s", doing[what], to);
    if (how & J_AS)                                     /* what has to be looked at again is its folder */
    {
        char dir[ROOM];
        strcpy(dir, to);
        *(char *)file_name(dir) = 0;
        j = job_new(what, title, paths, dir, r);
    }
    else
    {
        j = job_new(what, title, paths, to, r);
    }
    ok = j && task_start(&j->t, prg, "", b);
    free(b);
    if (ok)
    {
        job_begins(j);
    }
    else if (j)
    {
        free(j->paths);
        free(j);
    }
    return ok;
}

int job_program(const char *program, const char *args, const char *title, RUN *r)
{
    JOB *j;
    char dir[ROOM];
    int drive = Dgetdrv(), ok = 0;
    if (aes_count == 1)                                 /* no processes here: it gets the whole screen */
    {
        ok = start(program, args, *r->from ? r->from : NULL);
        look_again(-1);
        return ok;
    }
    j = job_new(-1, title, "", "", r);
    if (!j)
    {
        app_say("There is not enough memory for this.");
        return 0;
    }
    Dgetpath(dir, 0);
    if (*r->from)                                       /* it begins in the source folder */
    {
        Dsetdrv((*r->from & 0xdf) - 'A');
        {
            char p[ROOM];
            strcpy(p, r->from + 2);
            if (strlen(p) > 1)
            {
                p[strlen(p) - 1] = 0;
            }
            Dsetpath(p);
        }
    }
    ok = task_start(&j->t, program, args, NULL);
    Dsetdrv(drive);
    Dsetpath(*dir ? dir : "\\");
    if (!ok)
    {
        char b[160];
        sprintf(b, "%.60s could not be started.", program);
        app_say(b);
        free(j->paths);
        free(j);
        return 0;
    }
    job_begins(j);
    return 2;
}

/* before a job begins: what is to be done with files that are there already? Takes out what is to stay. 0: Cancel */
static int replace_what(char *paths, const char *to)
{
    char *o = paths, p[ROOM], b[ROOM], t[120];
    const char *s = paths;
    int all_of_them = 0, r;
    while (one_line(&s, p))
    {
        slash_off(p);
        if (!is_drive(p) && join(b, to, file_name(p)))
        {
            file_name_fit(b);
            if (!stricmp(b, p))
            {
                continue;                               /* onto itself */
            }
            if (!all_of_them && _file_kind(b))
            {
                sprintf(t, "[2][%.28s|is there already. Replace it?][Replace|All|Skip]", file_name(b));
                r = app_alert(1, t);
                if (r == 3)
                {
                    continue;
                }
                all_of_them = r == 2;
            }
        }
        if (o > paths)
        {
            *o++ = '\n';
        }
        strcpy(o, p);                                   /* never longer than what has been read */
        o += strlen(o);
    }
    *o = 0;
    return o > paths;
}

static int inside_itself(const char *paths, const char *to)
{
    char p[ROOM];
    while (one_line(&paths, p))
    {
        int n;
        slash_off(p);
        n = strlen(p);
        if (n > 3 && !strnicmp(p, to, n) && (to[n] == '\\' || !to[n]) && file_is_folder(p))
        {
            app_say("A folder can't go into itself.");
            return 1;
        }
    }
    return 0;
}

/* one file or folder under another name. 0, 1 or 2, as job does it */
int job_as(int move, const char *from, const char *to, RUN *r)
{
    char p[ROOM], t[120];
    int ok;
    strcpy(p, from);
    slash_off(p);
    if (working || is_drive(p) || !stricmp(p, to) || inside_itself(p, to))
    {
        return 0;
    }
    if (_file_kind(to))
    {
        sprintf(t, "%.40s is there already. Replace it?", file_name(to));
        if (!app_yes(t))
        {
            return 0;
        }
    }
    if (aes_count != 1 && apart((move ? J_MOVE : J_COPY) | J_AS, p, to, r))
    {
        return 2;
    }
    graf_mouse(BUSYBEE, NULL);
    ok = move ? file_move(p, to) : file_copy(p, to);
    graf_mouse(ARROW, NULL);
    look_again(-1);
    if (!ok)
    {
        app_say("That did not work.");
    }
    return ok;
}

int job(int what, const char *from, const char *where, RUN *run)
{
    char *paths, *q, p[ROOM], to[ROOM], b[240];
    const char *s;
    int n = 0, r, for_good = what == J_DELETE || !use_trash, disks = 0;
    if (working)
    {
        app_say("One thing at a time: something is being copied, moved or deleted.");
        return 0;
    }
    if (where && *where && inside_itself(from, where))
    {
        return 0;
    }
    paths = q = malloc(strlen(from) + 1);
    if (!paths)
    {
        app_say("There is not enough memory for this.");
        return 0;
    }
    sprintf(to, "%.139s", where ? where : "");
    *q = 0;
    for (s = from; one_line(&s, p); )                   /* whole disks can be copied, but not moved or deleted */
    {
        if (is_drive(p))
        {
            disks++;
            if (what != J_COPY)
            {
                continue;
            }
        }
        if (what == J_TRASH && (is_floppy(p) || in_trash(p)))
        {
            for_good = 1;
        }
        q += sprintf(q, "%s%s", q > paths ? "\n" : "", p);
        n++;
    }
    r = n > 0;
    if (!n)
    {
        app_say("A disk can only be copied.");
    }
    s = paths;
    if (r && what == J_COPY && disks)
    {
        sprintf(b, "Copy everything from %s to %.80s?", disks > 1 ? "these disks" : one_line(&s, p), to);
        r = app_yes(b);
    }
    if (r && what >= J_TRASH)
    {
        if (for_good)
        {
            what = J_DELETE;
        }
        if (for_good || ask_first)
        {
            char many[20];
            sprintf(many, "these %d", n);
            sprintf(b, for_good ? "Delete %.60s for good?" : "Put %.60s into the trash?", n > 1 ? many : leaf(paths));
            r = app_yes(b);
        }
    }
    if (r && aes_count != 1 && what <= J_MOVE)
    {
        r = replace_what(paths, to);
        if (r && apart(what, paths, to, run))
        {
            r = 2;
        }
        else if (r)
        {
            r = work(what, paths, to) > 0;
        }
    }
    else if (r && what == J_DELETE && apart(what, paths, "", run))
    {
        r = 2;
    }
    else if (r)
    {
        r = work(what, paths, to) > 0;
    }
    free(paths);
    return r;
}

/* ---- the trash can on the desktop ---- */

void on_trash_open(FORM *f, CONTROL *c)
{
    char p[16];
    int d = -1, n = 0;
    (void)f;
    (void)c;
    while ((d = next_trash(d, p)) >= 0)
    {
        FILEINFO *v;
        char q[20];
        sprintf(q, "%s\\*.*", p);
        if (folder_read(q, &v) > 0)
        {
            n++;
            open_folder(p);
        }
        free(v);
    }
    if (!n)
    {
        app_say("The trash is empty.");
    }
}

void on_trash_drop(FORM *f, CONTROL *c)
{
    CONTROL *i, *next;
    (void)c;
    if (drop_from() && drop_from()->type == CT_ICON)    /* icons: only they go, not their files */
    {
        for (i = icon_next(f, NULL); i; i = next)
        {
            next = icon_next(f, i);
            if (icon_picked(i) && *icon_note(i) && !is_drive(icon_note(i)))
            {
                icon_remove(i);
            }
        }
        return;
    }
    line_do("Trash", drop_text(), NULL, NULL, 0);
}

void trash_empty(RUN *r)
{
    char p[16];
    int d = -1;
    long files = 0, folders = 0;
    double bytes = 0;
    char b[120], s[24], all_of_it[26 * 10] = "";
    (void)r;
    if (working)
    {
        return;
    }
    stop = 0;
    while ((d = next_trash(d, p)) >= 0)
    {
        size_of(p, &files, &folders, &bytes);
        sprintf(all_of_it + strlen(all_of_it), "%s%s", *all_of_it ? "\n" : "", p);
    }
    if (!files && !folders)
    {
        app_say("The trash is empty.");
        return;
    }
    sprintf(b, "Delete what is in the trash for good? Files: %ld, folders: %ld, %s", files, folders, in_words(bytes, s));
    if (!app_yes(b))
    {
        return;
    }
    if (apart(J_DELETE, all_of_it, "", NULL))
    {
        return;
    }
    for (d = -1; !stop && (d = next_trash(d, p)) >= 0; )
    {
        work(J_DELETE, p, "");
    }
}
