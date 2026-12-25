/* The dock: a row of programs at the bottom of the screen. Those that are running have a dot; a click brings them to the front,
 * and starts the others. At first it holds what is found in C:\APPS: each NAME\NAME.PRG.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <formlow.h>
#include <toolbar.h>
#include <tos.h>
#include <ctype.h>

DOCKED docked[DOCKS];
int    ndocked;

/* ---- what is in it ---- */

/* the names as their programs write them; others get one large letter */
static void nice_name(const char *path, char *name, char *icon)
{
    static const char *const known[] = { "EdWord", "EdCounts", "FArchive", "Fbench", "FCap", "FPaint", "FView", "MShell", "SpIDE", "STopus", "TaskMan", "YCopy",
                                         "FSheet", "FCal", "FDraw", "FSound", "FContact", "Debase", "Backer", "FDiff", "FFract" };
    char b[ROOM];
    int i;
    strcpy(b, file_name(path));
    b[strcspn(b, ".")] = 0;
    for (i = 0; i < (int)(sizeof known / sizeof *known); i++)
    {
        if (!stricmp(b, known[i]))
        {
            strcpy(name, known[i]);
            sprintf(icon, "%.5s", b);
            return;
        }
    }
    *icon = 0;
    if (!stricmp(b, "TEXT"))
    {
        strcpy(name, "TeXT");
        strcpy(icon, "ETEXT");
        return;
    }
    for (i = 1; b[i]; i++)
    {
        b[i] = tolower(b[i]);
    }
    sprintf(name, "%.8s", b);
}

void dock_add(char *s)
{
    DOCKED *d = &docked[ndocked];
    char *n = strchr(s, '|'), *i = n ? strchr(n + 1, '|') : NULL;
    if (ndocked == DOCKS || !*s)
    {
        return;
    }
    if (n)
    {
        *n++ = 0;
    }
    if (i)
    {
        *i++ = 0;
    }
    sprintf(d->path, "%.71s", s);
    if (n)
    {
        sprintf(d->name, "%.11s", n);
        sprintf(d->icon, "%.47s", i ? i : "");
    }
    else
    {
        nice_name(d->path, d->name, d->icon);
    }
    ndocked++;
}

static int has(const char *path)
{
    int i;
    for (i = 0; i < ndocked; i++)
    {
        if (!stricmp(docked[i].path, path))
        {
            return 1;
        }
    }
    return 0;
}

int dock_find(void)
{
    static const char *const ending[] = { "PRG", "APP", "GTP" };
    char apps[64], p[ROOM];
    FILEINFO *v;
    int i, k, n, found = 0;
    sprintf(apps, "%.50s", setting_text("apps", "C:\\APPS"));
    slash_off(apps);
    sprintf(p, "%s\\*.*", apps);
    if (!file_is_folder(apps) || (n = folder_read(p, &v)) < 0)
    {
        return 0;
    }
    for (i = 0; i < n; i++)
    {
        for (k = 0; k < 3 && v[i].folder && strlen(v[i].name) < 9; k++)
        {
            sprintf(p, "%s\\%s\\%s.%s", apps, v[i].name, v[i].name, ending[k]);
            if (strlen(p) < 72 && !has(p) && _file_kind(p))
            {
                dock_add(p);
                found++;
                break;
            }
        }
    }
    free(v);
    return found;
}

/* ---- what is running ---- */

static int id_of(int i)
{
    char n[12];
    const char *s = file_name(docked[i].path);
    int k;
    for (k = 0; k < 8; k++)
    {
        n[k] = *s && *s != '.' ? toupper(*s++) : ' ';
    }
    n[8] = 0;
    return appl_find(n);
}

void dock_look(void)
{
    int i;
    for (i = 0; i < ndocked && frm_dock.win && aes_count != 1; i++)
    {
        toolbar_mark(&dock_pad, i, id_of(i) >= 0 ? BLUE : 0);
    }
}

/* asks a program to bring its window to the front. 0: it has none that we can find */
#define WF_OWNER 20
static int to_front(int id)
{
    int w;
    if (aes_count == 1)
    {
        return 0;
    }
    for (w = 1; w < 128; w++)
    {
        short who = -1, open = 0, a, b, m[8];
        if (wind_get(w, WF_OWNER, &who, &open, &a, &b) && who == id && open)
        {
            memset(m, 0, sizeof m);
            m[0] = WM_TOPPED;
            m[1] = aes_info(2);
            m[3] = w;
            appl_write(id, 16, m);
            return 1;
        }
    }
    return 0;
}

/* ---- the window ---- */

int dock_shown(void)
{
    return frm_dock.win != 0;
}

static int small(void)
{
    return setting_number("docksmall", low_screen()) != 0;
}

int dock_high(void)
{
    return !setting_number("dock", 1) ? 0 : small() ? 34 : 58;
}

/* the lines and pictures for the tool bar */
static void dock_fill(void)
{
    static const PICTURE *pic[DOCKS];
    char *t = malloc(ndocked * 64 + 40), *q = t;
    int i;
    if (!t)
    {
        return;
    }
    *t = 0;
    for (i = 0; i < ndocked; i++)
    {
        const DOCKED *d = &docked[i];
        pic[i] = strlen(d->icon) < 6 && *d->icon ? icon_in(&frm_apps, "a_", d->icon) : NULL;
        if (!pic[i] && !*d->icon)
        {
            pic[i] = &pic_program;
        }
        q += sprintf(q, "%s=%s %s", i ? "\n" : "", pic[i] ? "x" : d->icon, d->name);
    }
    if (!ndocked)
    {
        strcpy(t, "Drop programs here");
    }
    toolbar_small(&dock_pad, small());
    toolbar_set(&dock_pad, t, ndocked ? pic : NULL);
    free(t);
}

void dock_show(int on)
{
    GRECT d;
    int w, h = small() ? 30 : 54;
    if (frm_dock.win)
    {
        form_drop(&frm_dock);
        form_add(&frm_dock);                            /* it may have another size when it comes back */
    }
    tick("Dock", on);
    clock_look();
    if (!on)
    {
        return;
    }
    wind_rect(0, WF_WORKXYWH, &d);
    dock_fill();
    w = toolbar_width(&dock_pad, d.w - 2);
    frm_dock.w = dock_pad.w = w * 8 / app_cw;
    frm_dock.h = dock_pad.h = (h * 16 + app_ch - 1) / app_ch;
    form_place(&frm_dock, d.x + (d.w - w - 2) / 2, d.y + d.h - h - 2, 0, 0);
    form_show(&frm_dock);
    dock_look();
    clock_look();
}

const char *dock_hint(int x, int y)
{
    GRECT r;
    int i;
    ctl_rect(&dock_pad, &r);
    i = toolbar_at(&dock_pad, x - r.x, y - r.y);
    return i >= 0 && i < ndocked ? docked[i].path : NULL;
}

void dock_click(FORM *f, CONTROL *c)
{
    int i = ctl_value(c), id;
    char b[90];
    (void)f;
    if (i >= ndocked || _form_shift & K_ALT)            /* with Alternate it is for the dock itself */
    {
        edit_dock();
        return;
    }
    id = aes_count == 1 ? -1 : id_of(i);
    if (id >= 0)
    {
        if (to_front(id))
        {
            return;
        }
        sprintf(b, "%s is running already. Start it once more?", docked[i].name);
        if (!app_yes(b))
        {
            return;
        }
    }
    if (!start(docked[i].path, "", NULL))
    {
        sprintf(b, "%.60s can't be started. Is it still there?", docked[i].path);
        app_say(b);
    }
}

/* a program is dropped: it gets a place. Other files go to the program under the mouse */
void dock_drop(FORM *f, CONTROL *c)
{
    const char *s = drop_text();
    char p[ROOM];
    int i = toolbar_at(c, f->x, f->y), added = 0;
    while (one_line(&s, p))
    {
        if (file_is_program(p) && strlen(p) < 72 && !has(p) && ndocked < DOCKS)
        {
            dock_add(p);
            added = 1;
        }
    }
    if (added)
    {
        actions_save();
        dock_show(1);
    }
    else if (i >= 0 && i < ndocked)
    {
        start_with(docked[i].path, drop_text());
    }
}

/* ---- the dialog ---- */

static int altered;

static void fill_docked(int chosen_)
{
    int i;
    char b[100];
    table_clear(&docked_list);
    for (i = 0; i < ndocked; i++)
    {
        sprintf(b, "%s\t%s", docked[i].name, docked[i].path);
        table_add(&docked_list, b, 0, i);
    }
    if (ndocked)
    {
        ctl_set(&docked_list, chosen_ < 0 ? 0 : chosen_ < ndocked ? chosen_ : ndocked - 1);
    }
    ctl_redraw(&docked_list);
}

static int the_one(void)
{
    int i = ctl_value(&docked_list);
    return i >= 0 && i < ndocked ? (int)table_tag(&docked_list, i) : -1;
}

static void again(int i)
{
    altered = 1;
    fill_docked(i);
}

void on_docked_add(FORM *f, CONTROL *c)
{
    char p[ROOM];
    (void)f;
    (void)c;
    sprintf(p, "%.50s", setting_text("apps", "C:\\APPS"));
    if (!file_is_folder(p))
    {
        strcpy(p, home);
    }
    else if (p[strlen(p) - 1] != '\\')
    {
        strcat(p, "\\");
    }
    if (!file_pick(p, "A program for the dock", "*.*") || !*file_name(p))
    {
        return;
    }
    if (!file_is_program(p) || strlen(p) > 71 || has(p) || ndocked == DOCKS)
    {
        app_say(!file_is_program(p) ? "This is not a program." : has(p) ? "It is in the dock already." : ndocked == DOCKS ? "The dock is full." : "The path is too long.");
        return;
    }
    dock_add(p);
    again(ndocked - 1);
}

void on_docked_find(FORM *f, CONTROL *c)
{
    char b[60];
    int n = dock_find();
    (void)f;
    (void)c;
    again(ndocked - 1);
    sprintf(b, n == 1 ? "%d program found." : "%d programs found.", n);
    app_say(n ? b : "There are no others in the folder of programs, C:\\APPS.");
}

void on_docked_name(FORM *f, CONTROL *c)
{
    int i = the_one();
    char b[14];
    (void)f;
    (void)c;
    if (i < 0)
    {
        return;
    }
    strcpy(b, docked[i].name);
    if (app_ask("Name below the picture:", b, 10) && *b && !strchr(b, '|'))
    {
        strcpy(docked[i].name, b);
        again(i);
    }
}

void on_docked_icon(FORM *f, CONTROL *c)
{
    int i = the_one();
    char p[ROOM];
    (void)f;
    (void)c;
    if (i < 0)
    {
        return;
    }
    strcpy(p, strlen(docked[i].icon) > 5 ? docked[i].icon : home);
    if (file_pick(p, "A picture, 32 x 32 dots", "*.IMG") && *file_name(p))
    {
        if (strlen(p) > 47)
        {
            app_say("The path is too long.");
            return;
        }
        strcpy(docked[i].icon, p);
        again(i);
    }
}

static void swap_with(int by)
{
    int i = the_one();
    DOCKED d;
    if (i < 0 || i + by < 0 || i + by >= ndocked)
    {
        return;
    }
    d = docked[i];
    docked[i] = docked[i + by];
    docked[i + by] = d;
    again(i + by);
}

void on_docked_up(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    swap_with(-1);
}

void on_docked_down(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    swap_with(1);
}

void on_docked_remove(FORM *f, CONTROL *c)
{
    int i = the_one();
    (void)f;
    (void)c;
    if (i < 0)
    {
        return;
    }
    ndocked--;
    memmove(docked + i, docked + i + 1, (ndocked - i) * sizeof *docked);
    again(i);
}

void edit_dock(void)
{
    int was = small();
    altered = 0;
    fill_docked(0);
    ctl_set(was ? &docked_small : &docked_large, 1);
    form_modal(&frm_docked);
    if (ctl_value(&docked_small) != was)
    {
        set_setting_number("docksmall", !was);
        if (dock_shown())
        {
            dock_show(1);
        }
    }
    if (altered)
    {
        actions_save();
        if (dock_shown())
        {
            dock_show(1);
        }
    }
}
