/* The preferences, in FDESK.INF, and where everything is on the desktop, in FDESK.DSK. A line for each thing:
 *     drive 8 8 C:\            icon 96 72 C:\TEXTS\            trash 560 312
 *     window 1 40 60 420 240 C:\TEXTS\                         (1: as icons)
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <formlow.h>
#include <toolbar.h>

static int same_windows;

/* ---- where things are ---- */

void layout_save(void)
{
    char *b, *q, p[ROOM];
    CONTROL *c;
    FORM *f;
    int last;
    long n = 100;
    for (c = icon_next(&frm_desk, NULL); c; c = icon_next(&frm_desk, c))
    {
        n += 180;
    }
    for (f = form_next(NULL); f; f = form_next(f))
    {
        n += 200;
    }
    b = q = malloc(n);
    if (!b)
    {
        return;
    }
    q += sprintf(q, "trash %d %d\r\n", desk_trash.x, desk_trash.y);
    for (c = icon_next(&frm_desk, NULL); c; c = icon_next(&frm_desk, c))
    {
        if (*icon_note(c))
        {
            q += sprintf(q, "%s %d %d %s\r\n", is_drive(icon_note(c)) ? "drive" : "icon", c->x, c->y, icon_note(c));
        }
    }
    for (last = 0; last < 2; last++)                    /* the source comes last: so it will be in front again */
    {
        for (f = form_next(NULL); f; f = form_next(f))
        {
            GRECT r;
            if (!f->win || !files_of(f) || (f == source()) != last)
            {
                continue;
            }
            form_where(f, &r);
            q += sprintf(q, "window %d %d %d %d %d %s\r\n", table_icons(files_of(f)), r.x, r.y, r.w, r.h, files_folder(files_of(f)));
        }
    }
    sprintf(p, "%sFDESK.DSK", home);
    if (!file_write(p, b, q - b))
    {
        app_say("The desktop could not be saved: FDESK.DSK cannot be written.");
    }
    free(b);
}

/* so many numbers, and what is behind them */
static char *numbers(char *s, int n, int *v)
{
    while (n--)
    {
        *v++ = (int)strtol(s, &s, 10);
    }
    while (*s == ' ')
    {
        s++;
    }
    return s;
}

void layout_load(void)
{
    char p[ROOM], *b, *s, *end;
    int v[5], trash = 0;
    CONTROL *c;
    FORM *f;
    sprintf(p, "%sFDESK.DSK", home);
    b = file_read(p, NULL);
    for (s = b; s && *s; s = end)
    {
        end = s + strcspn(s, "\r\n");
        while (*end == '\r' || *end == '\n')
        {
            *end++ = 0;
        }
        if (!strncmp(s, "trash ", 6))
        {
            numbers(s + 6, 2, v);
            ctl_move(&desk_trash, v[0], v[1]);
            trash = 1;
        }
        else if (!strncmp(s, "drive ", 6))
        {
            c = icon_find(&frm_desk, numbers(s + 6, 2, v));
            if (c)
            {
                ctl_move(c, v[0], v[1]);
            }
        }
        else if (!strncmp(s, "icon ", 5))
        {
            s = numbers(s + 5, 2, v);
            if (*s && !is_floppy(s) && _file_kind(s))
            {
                put_out(s, v[0], v[1]);
            }
        }
        else if (!strncmp(s, "window ", 7) && same_windows)
        {
            s = numbers(s + 7, 5, v);
            if (is_floppy(s) || (*s && !file_is_folder(s)) || (f = open_folder(s)) == NULL)
            {
                continue;
            }
            form_place(f, v[1], v[2], v[3], v[4]);
            folder_view(f, v[0]);
        }
    }
    free(b);
    if (!trash && setting_number("dock", 1))             /* above the dock */
    {
        ctl_move(&desk_trash, desk_trash.x, desk_trash.y - (dock_high() * 16 + app_ch - 1) / app_ch);
    }
}

/* ---- the preferences ---- */

static char shell_is[64];

const char *shell(void)
{
    static const char *const usual[] = { "C:\\APPS\\MSHELL\\MSH.TTP", "C:\\MSHELL\\MSH.TTP" };
    int i;
    for (i = 0; !*shell_is && i < 2; i++)
    {
        if (_file_kind(usual[i]))
        {
            strcpy(shell_is, usual[i]);
        }
    }
    return shell_is;
}

/* ---- colours of our own ---- those that the pictures were drawn for, a little softer than the system's */

static const char usual_colours[] =       /* red, green and blue of each pen, 0 to F */
     "FFF" "000" "E22" "2C3" "25E" "2CE" "FE4" "D3D" "CCC" "777" "900" "073" "117" "088" "A73" "808";
static char  colours_are[52];
static short rgb[16][3];
static int   pen;

static int digit(int c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0;
}

/* 0: the system's */
static void own_colours(int on)
{
    int i, k;
    for (i = 0; i < 16; i++)
    {
        for (k = 0; k < 3; k++)
        {
            rgb[i][k] = digit(colours_are[i * 3 + k]) * 1000 / 15;
        }
    }
    desk_colours(&frm_desk, on ? (const short (*)[3])rgb : NULL);
}

static void set_colours(const char *s)
{
    int i;
    for (i = 0; i < 48; i++)
    {
        colours_are[i] = strlen(s) >= 48 ? s[i] : usual_colours[i];
    }
    colours_are[48] = 0;
}

static int wants_colours(void)
{
    return app_colours == 16 && setting_number("ownpal", 1) && !(setting_number("how", 0) && setting_number("pal", 0));
}

void colours_draw(FORM *f, CONTROL *c)
{
    GRECT r;
    int i, w, h;
    (void)f;
    ctl_rect(c, &r);
    w = r.w / 8;
    h = r.h / 2;
    for (i = 0; i < 16; i++)
    {
        int x = i % 8 * w, y = i / 8 * h;
        draw_color(i);
        draw_box(x + 2, y + 2, w - 4, h - 4);
        draw_color(BLACK);
        draw_frame(x + 2, y + 2, w - 4, h - 4);
        if (i == pen)
        {
            draw_frame(x, y, w, h);
            draw_frame(x + 1, y + 1, w - 2, h - 2);
        }
    }
}

static void show_pen(void)
{
    static CONTROL *const s[] = { &colours_r, &colours_g, &colours_b }, *const v[] = { &colours_vr, &colours_vg, &colours_vb };
    char b[4];
    int k;
    for (k = 0; k < 3; k++)
    {
        int n = digit(colours_are[pen * 3 + k]);
        ctl_set(s[k], n);
        sprintf(b, "%d", n);
        ctl_set_text(v[k], b);
    }
}

void colours_click(FORM *f, CONTROL *c)
{
    GRECT r;
    int i;
    ctl_rect(c, &r);
    i = (int)(f->x / (r.w / 8)) + (int)(f->y / (r.h / 2)) * 8;
    if (i >= 0 && i < 16)
    {
        pen = i;
        show_pen();
        ctl_redraw(c);
    }
}

void on_colours_slide(FORM *f, CONTROL *c)
{
    static const char hex[] = "0123456789ABCDEF";
    int k = c == &colours_r ? 0 : c == &colours_g ? 1 : 2;
    (void)f;
    colours_are[pen * 3 + k] = hex[ctl_value(c) & 15];
    show_pen();
    own_colours(ctl_value(&colours_use));
}

void on_colours_use(FORM *f, CONTROL *c)
{
    (void)f;
    own_colours(ctl_value(c));
}

void on_colours_usual(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    set_colours("");
    show_pen();
    own_colours(ctl_value(&colours_use));
}

void edit_colours(void)
{
    char was[52];
    if (app_colours != 16)
    {
        app_say("This is for screens with 16 colours.");
        return;
    }
    strcpy(was, colours_are);
    ctl_set(&colours_use, setting_number("ownpal", 1));
    show_pen();
    if (form_modal(&frm_colours))
    {
        set_setting_number("ownpal", ctl_value(&colours_use));
        set_setting_text("colours", colours_are);
    }
    else
    {
        strcpy(colours_are, was);
    }
    own_colours(wants_colours());
    bars_again();
}

static const short dots[] = { 7, 6, 5, 4, 3, 2, 1 };
static char image_is[64];

static void background(void)
{
    static char now[80];
    char want[80];
    int color = setting_number("color", 0), d = setting_number("dots", 0), how = setting_number("how", 0);
    if (color < 1 || color > 16)
    {
        desk_fill(&frm_desk, 0, 0);
    }
    else
    {
        desk_fill(&frm_desk, color - 1, dots[d < 0 || d > 6 ? 0 : d]);
    }
    sprintf(want, "%d %d %s", how, (int)setting_number("pal", 0), how ? image_is : "");
    if (strcmp(now, want))                              /* reading it takes a while */
    {
        strcpy(now, want);
        if (!desk_picture(&frm_desk, how ? image_is : "", (how ? how - 1 : 0) + (setting_number("pal", 0) ? DESK_COLOURS : 0)))
        {
            app_say("The picture for the background can't be read. It has to be a GEM image, .IMG, and fit into the memory.");
        }
    }
}

void prefs_read(void)
{
    show_icons = setting_number("icons", 0) != 0;
    show_hidden = setting_number("hidden", 0) != 0;
    same_windows = setting_number("windows", 1) != 0;
    use_trash = setting_number("trash", 1) != 0;
    ask_first = setting_number("ask", 0) != 0;
    sprintf(shell_is, "%.63s", setting_text("shell", ""));
    sprintf(image_is, "%.63s", setting_text("image", ""));
    tick("Hidden files", show_hidden);
    set_colours(setting_text("colours", ""));
    own_colours(wants_colours());
    background();
}

void on_prefs_pick(FORM *f, CONTROL *c)
{
    char p[ROOM];
    (void)f;
    (void)c;
    strcpy(p, *image_is ? image_is : home);
    if (file_pick(p, "Picture for the background", "*.IMG") && *file_name(p) && strlen(p) < 64)
    {
        strcpy(image_is, p);
        if (!ctl_value(&prefs_how))
        {
            ctl_set(&prefs_how, 1);
        }
    }
}

void on_prefs_shell(FORM *f, CONTROL *c)
{
    char p[ROOM];
    (void)f;
    (void)c;
    strcpy(p, *shell() ? shell() : home);
    if (file_pick(p, "The shell, such as MSH.TTP", "*.TTP") && *file_name(p) && strlen(p) < 61)
    {
        ctl_set_text(&prefs_shell, p);
    }
}

void prefs_edit(void)
{
    int was = show_hidden;
    char image[64];
    strcpy(image, image_is);
    ctl_set(show_icons ? &prefs_icons : &prefs_list, 1);
    ctl_set(&prefs_hidden, show_hidden);
    ctl_set(&prefs_again, same_windows);
    ctl_set(&prefs_pad, pad_shown());
    ctl_set(&prefs_dock, dock_shown());
    ctl_set(&prefs_trash, use_trash);
    ctl_set(&prefs_ask, ask_first);
    ctl_set(&prefs_color, setting_number("color", 0));
    ctl_set(&prefs_dots, setting_number("dots", 0));
    ctl_set(&prefs_how, setting_number("how", 0));
    ctl_set(&prefs_pal, setting_number("pal", 0));
    ctl_set_text(&prefs_shell, shell());
    if (!form_modal(&frm_prefs))
    {
        strcpy(image_is, image);
        return;
    }
    set_setting_number("icons", ctl_value(&prefs_icons));
    set_setting_number("hidden", ctl_value(&prefs_hidden));
    set_setting_number("windows", ctl_value(&prefs_again));
    set_setting_number("buttons", ctl_value(&prefs_pad));
    set_setting_number("dock", ctl_value(&prefs_dock));
    set_setting_number("trash", ctl_value(&prefs_trash));
    set_setting_number("ask", ctl_value(&prefs_ask));
    set_setting_number("color", ctl_value(&prefs_color));
    set_setting_number("dots", ctl_value(&prefs_dots));
    set_setting_number("how", *image_is ? ctl_value(&prefs_how) : 0);
    set_setting_number("pal", ctl_value(&prefs_pal));
    set_setting_text("image", image_is);
    set_setting_text("shell", ctl_text(&prefs_shell));
    prefs_read();
    if (ctl_value(&prefs_pad) != pad_shown())
    {
        pad_show(ctl_value(&prefs_pad));
    }
    if (ctl_value(&prefs_dock) != dock_shown())
    {
        dock_show(ctl_value(&prefs_dock));
    }
    if (show_hidden != was)
    {
        look_again(-1);
    }
}

void on_prefs_colours(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    edit_colours();
}
