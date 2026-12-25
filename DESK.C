/* The background: icons for the drives, for files that were put there, and the trash.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <share.h>
#include <formlow.h>
#include <tos.h>

char home[ROOM];
int  from_desk;

/* ---- paths ---- */

int is_drive(const char *p)
{
    int n = strlen(p);
    return n >= 2 && n <= 3 && p[1] == ':';
}

int is_floppy(const char *p)
{
    return p[0] && p[1] == ':' && ((p[0] & 0xdf) == 'A' || (p[0] & 0xdf) == 'B');
}

void slash_off(char *p)
{
    int n = strlen(p);
    if (n > 3 && p[n-1] == '\\')
    {
        p[n-1] = 0;
    }
}

const char *leaf(const char *path)
{
    static char b[ROOM];
    sprintf(b, "%.139s", path);
    slash_off(b);
    return file_name(b);
}

char *one_line(const char **s, char *path)
{
    int n = strcspn(*s, "\n");
    if (!n)
    {
        return NULL;
    }
    sprintf(path, "%.*s", n < ROOM ? n : ROOM - 1, *s);
    *s += n;
    if (**s)
    {
        ++*s;
    }
    return path;
}

/* ---- what is chosen ---- */

char *chosen(void)
{
    FORM *w = source();
    CONTROL *c;
    long n = 0;
    char *b, *q;
    if (w && !from_desk)
    {
        const char *s = files_picked(files_of(w));
        return *s ? copy_of(s) : NULL;
    }
    for (c = icon_next(&frm_desk, NULL); c; c = icon_next(&frm_desk, c))
    {
        if (icon_picked(c) && *icon_note(c))
        {
            n += strlen(icon_note(c)) + 1;
        }
    }
    if (!n || (b = q = malloc(n + 1)) == NULL)
    {
        return NULL;
    }
    for (c = icon_next(&frm_desk, NULL); c; c = icon_next(&frm_desk, c))
    {
        if (icon_picked(c) && *icon_note(c))
        {
            q += sprintf(q, "%s%s", q > b ? "\n" : "", icon_note(c));
        }
    }
    return b;
}

void on_icon_picked(FORM *f, CONTROL *c)
{
    (void)f;
    if (icon_picked(c))
    {
        from_desk = 1;
    }
}

/* ---- the icons ---- */

/* the name of a disk. Floppies are left alone: they would have to turn for it */
/* ST low: windows and bars have to do with less */
int low_screen(void)
{
    GRECT d;
    wind_rect(0, WF_CURRXYWH, &d);
    return d.w < 400;
}

static void volume_name(int drive, char *name)
{
    DTA d;
    void *old;
    char p[8];
    *name = 0;
    if (drive < 2)
    {
        return;
    }
    sprintf(p, "%c:\\*.*", 'A' + drive);
    old = Fgetdta();
    Fsetdta(&d);
    if (Fsfirst(p, 8) >= 0 && d.d_attrib & 8)
    {
        sprintf(name, "%.12s", d.d_fname);
    }
    Fsetdta(old);
}

void drives(void)
{
    int i;
    char path[4], name[16], text[24];
    CONTROL *c;
    for (i = 0; i < 26; i++)
    {
        sprintf(path, "%c:\\", 'A' + i);
        c = icon_find(&frm_desk, path);
        if (!drive_there(i))
        {
            if (c)
            {
                icon_remove(c);
            }
            continue;
        }
        if (c)
        {
            continue;
        }
        volume_name(i, name);
        sprintf(text, *name ? "%c: %s" : "%c:", 'A' + i, name);
        c = icon_add(i < 2 ? &desk_floppy : &desk_hard, text, -1, -1);
        if (!c)
        {
            return;
        }
        icon_set_note(c, path);
    }
}

CONTROL *put_out(const char *path, int x, int y)
{
    char p[ROOM];
    const PICTURE *pic;
    CONTROL *c = icon_find(&frm_desk, path);
    int folder = file_is_folder(path);
    if (c)
    {
        return c;
    }
    c = icon_add(&desk_item, "", x, y);
    if (!c)
    {
        app_say("There is not enough memory for another icon.");
        return NULL;
    }
    sprintf(p, "%.138s", path);
    slash_off(p);
    ctl_set_text(c, file_name(p));
    pic = folder ? &pic_folder : file_is_program(p) ? &pic_program : picture_of(p);
    if (pic)
    {
        icon_picture(c, pic, NULL);
    }
    if (folder)
    {
        strcat(p, "\\");
    }
    icon_set_note(c, p);
    return c;
}

void gone(const char *path, const char *now)
{
    char a[ROOM], b[ROOM];
    CONTROL *c, *next;
    sprintf(a, "%.139s", path);
    slash_off(a);
    for (c = icon_next(&frm_desk, NULL); c; c = next)
    {
        next = icon_next(&frm_desk, c);
        sprintf(b, "%.139s", icon_note(c));
        slash_off(b);
        if (stricmp(a, b) || is_drive(b))
        {
            continue;
        }
        if (!now)
        {
            icon_remove(c);
            continue;
        }
        sprintf(b, file_is_folder(now) ? "%.137s\\" : "%.138s", now);
        icon_set_note(c, b);
        ctl_set_text(c, leaf(now));
    }
}

void on_desk_open(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    drives();
}

/* ---- what one can do with them ---- */

void on_icon_open(FORM *f, CONTROL *c)
{
    (void)f;
    from_desk = 1;
    open_path(icon_note(c));
}

/* files are dropped on an icon: into the folder or disk, or a program gets them */
void on_icon_drop(FORM *f, CONTROL *c)
{
    const char *to = icon_note(c);
    (void)f;
    if (file_is_folder(to))
    {
        const char *does = when[drop_keys() & K_CTRL ? 1 : drop_keys() & 3 ? 2 : 0].does;
        what_do(*does ? does : "Copy", drop_text(), "", to);
    }
    else if (file_is_program(to))
    {
        start_with(to, drop_text());
    }
    else
    {
        app_say("Files can be dropped on disks, folders, programs and the trash.");
    }
}

/* on the background itself: each gets an icon. Nothing is copied */
void on_desk_drop(FORM *f, CONTROL *c)
{
    const char *s = drop_text();
    char p[ROOM];
    int k = 0;
    (void)c;
    while (one_line(&s, p))
    {
        put_out(p, f->x * 8 / app_cw - 36 + 24 * k, f->y * 16 / app_ch - 16 + 16 * k);
        k++;
    }
}

void put_out_all(const char *s)
{
    char p[ROOM];
    while (one_line(&s, p))
    {
        put_out(p, -1, -1);
    }
}

/* ---- the start and the end ---- */

/* the settings are beside the program, wherever we were started from */
static void find_home(void)
{
    static char cmd[256], tail[256];
    void *a[2];
    char *q;
    int n;
    a[0] = cmd;
    a[1] = tail;
    aes_call(120, NULL, 0, a, 2, NULL, 0);              /* shel_read */
    q = strrchr(cmd, '\\');
    if (cmd[0] && cmd[1] == ':' && q && q - cmd < 120 && Fattrib(cmd, 0, 0) >= 0)
    {
        q[1] = 0;
        strcpy(home, cmd);
        return;
    }
    home[0] = 'A' + Dgetdrv();
    home[1] = ':';
    Dgetpath(home + 2, 0);
    n = strlen(home);
    if (home[n-1] != '\\')
    {
        strcpy(home + n, "\\");
    }
}

/* other programs tell the desktop that they have changed files on a drive */
#define SH_WDRAW 72
static int message(short *m)
{
    if (m[0] == SH_WDRAW)
    {
        look_again(m[3]);
        return 1;
    }
    return 0;
}

/* files and folders that other programs send */
static void given(const char *path)
{
    if (file_is_folder(path))
    {
        new_window(path);
    }
    else
    {
        open_path(path);
    }
}

void desk_start(void)
{
    char dir[ROOM];
    int drive = Dgetdrv();
    find_home();
    Dgetpath(dir, 0);
    Dsetdrv((home[0] & 0xdf) - 'A');
    {
        char p[ROOM];
        strcpy(p, home + 2);
        if (strlen(p) > 1)
        {
            p[strlen(p) - 1] = 0;
        }
        Dsetpath(p);
    }
    actions_load();
    prefs_read();                               /* this finds the file with the settings, once and for all */
    Dsetdrv(drive);
    Dsetpath(*dir ? dir : "\\");
    files_look = look_at;
    hook_first = message;
    hook_keys = key_pressed;
    layout_load();
    if (setting_number("dock", 1))
    {
        dock_show(1);
    }
    if (setting_number("buttons", !low_screen()))
    {
        pad_show(1);
    }
    if (source())
    {
        form_front(source());
    }
    trash_look();
    share_files(given);
    port_open();
}

/* the desktop is the first of the forms, so at the end this comes while the windows are still open */
void on_desk_close(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    layout_save();
}
