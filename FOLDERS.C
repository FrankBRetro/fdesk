/* The windows that show folders.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <formlow.h>
#include <tos.h>

int show_hidden, show_icons;
static FORM *side[2];                   /* source and destination */

CONTROL *files_of(FORM *f)
{
    return f && f->kind == FK_WINDOW ? form_control(f, "files") : NULL;
}

FORM *front_folder(void)
{
    FORM *f = form_top();
    return files_of(f) ? f : NULL;
}

/* ---- kinds of files ---- */

static int is_one_of(const char *ending, const char *list)
{
    char one[8];
    while (*list)
    {
        int k = strcspn(list, " ");
        sprintf(one, "%.*s", k, list);
        if (!stricmp(ending, one))
        {
            return 1;
        }
        list += k + (list[k] != 0);
    }
    return 0;
}

const PICTURE *picture_of(const char *name)
{
    static const struct { CONTROL *icon; const char *endings; } kinds[] =
    {
        { &desk_ktext, "TXT ASC DOC RTF ME 1ST NOW MD INF CNF INI LOG NFO DIZ HTM HTML CSV XML" },
        { &desk_kpicture, "IMG PNG GIF JPG JPEG IFF ILBM LBM TIF TIFF TGA BMP NEO SPU PCX GEM PI1 PI2 PI3 PC1 PC2 PC3 DEGAS" },
        { &desk_karchive, "ZIP LZH LHA ARC ARJ ZOO TAR GZ TGZ BZ2 RAR ST MSA STX" },
        { &desk_kmusic, "MOD SND SNDH WAV AVR AIF AIFF MID MIDI YM XM S3M MP2 MP3" },
        { &desk_ksource, "C H S I ASM INC BAS LST GFA PAS PRJ FRM RSC REX PY SH MAK" }
    };
    const char *e = strrchr(name, '.');
    int i;
    if (!e || !e[1])
    {
        return NULL;
    }
    for (i = 0; i < 5; i++)
    {
        if (is_one_of(e + 1, kinds[i].endings))
        {
            return *(const PICTURE *const *)kinds[i].icon->picture;
        }
    }
    return NULL;
}

int look_at(const char *folder, const FILEINFO *f, const PICTURE **icon)
{
    const PICTURE *p;
    if (!show_hidden && (f->attr & 2 || (strlen(folder) == 3 && !stricmp(f->name, "TRASH"))))
    {
        return 0;                                       /* the trash is on the desktop */
    }
    if (f->folder)
    {
        return FILES_PEN(BLUE);
    }
    if (!file_is_program(f->name) && (p = picture_of(f->name)) != NULL)
    {
        *icon = p;
    }
    return 1;
}

/* ---- source and destination ---- the window that comes to the front is the source, and the one that was it before the destination */

static int is_open(FORM *f)
{
    FORM *g;
    for (g = form_next(NULL); g; g = form_next(g))
    {
        if (g == f)
        {
            return f->win && files_of(f);
        }
    }
    return 0;
}

FORM *source(void)
{
    return side[0] && is_open(side[0]) ? side[0] : NULL;
}

FORM *dest(void)
{
    return side[1] && is_open(side[1]) ? side[1] : NULL;
}

static void strip_again(FORM *f)
{
    if (f && is_open(f))
    {
        ctl_redraw(form_control(f, "strip"));
    }
}

void sides(FORM *from, FORM *to)
{
    FORM *a = source(), *b = dest();
    side[0] = from;
    side[1] = to == from ? NULL : to;
    strip_again(a);
    strip_again(b);
    if (from != a && from != b)
    {
        strip_again(from);
    }
    if (to != a && to != b)
    {
        strip_again(to);
    }
}

void on_folder_front(FORM *f, CONTROL *c)
{
    (void)c;
    if (f->in_front && f != source())
    {
        sides(f, source() ? source() : dest());
    }
}

void on_folder_close(FORM *f, CONTROL *c)
{
    FORM *g, *other = NULL, *a = source() == f ? dest() : source();
    (void)c;
    for (g = form_next(NULL); g; g = form_next(g))      /* the next best window takes its place */
    {
        if (g != f && g != a && is_open(g))
        {
            other = g;
        }
    }
    if (f == source() || f == dest())
    {
        sides(a ? a : other, a ? other : NULL);
    }
}

/* ---- a window: the strip, the bar, the files and the path ---- */

typedef struct { long files, folders, picked, picked_folders; double all, some; } COUNTS;

static void count(CONTROL *c, COUNTS *n)
{
    int i;
    memset(n, 0, sizeof *n);
    for (i = 0; i < table_rows(c); i++)
    {
        const FILEINFO *v = (const FILEINFO *)table_tag(c, i);
        if (v && v->folder)
        {
            n->folders++;
        }
        else if (v)
        {
            n->files++;
            n->all += v->size;
        }
    }
    for (i = -1; (i = table_picked(c, i)) >= 0; )
    {
        const FILEINFO *v = (const FILEINFO *)table_tag(c, i);
        if (v && v->folder)
        {
            n->picked_folders++;
        }
        else if (v)
        {
            n->picked++;
            n->some += v->size;
        }
    }
}

void strip_draw(FORM *f, CONTROL *c)
{
    GRECT r;
    COUNTS n;
    char b[120], s[24], a[24];
    int i, w, which = f == source() ? 0 : f == dest() ? 1 : 2, few = draw_colours() < 16, back;
    static const char *const word[] = { "SOURCE", "DEST", "" };
    static const char color[] = { DARK_GREEN, RED, LIGHT_GREY };
    ctl_rect(c, &r);
    back = few ? which ? WHITE : BLACK : color[which];
    draw_color(back);
    draw_box(0, 0, r.w, r.h);
    draw_color(BLACK);
    draw_line(0, r.h - 1, r.w, r.h - 1);
    draw_color(back == WHITE || back == LIGHT_GREY ? BLACK : WHITE);
    draw_style(few && which == 1 ? BOLD : PLAIN);
    w = draw_text_width(word[which]);
    draw_style(PLAIN);
    if (hint_form == f)
    {
        strcpy(b, hint);
    }
    else if (!*files_folder(files_of(f)))
    {
        sprintf(b, "%d disks", table_rows(files_of(f)));
    }
    else
    {
        count(files_of(f), &n);
        if (n.picked + n.picked_folders)
        {
            sprintf(b, r.w > 60 * app_cw ? "Folders %ld/%ld  Files %ld/%ld  %s of %s" : "D %ld/%ld  F %ld/%ld  %s/%s", n.picked_folders, n.folders, n.picked, n.files, in_words(n.some, s), in_words(n.all, a));
        }
        else
        {
            sprintf(b, "Folders %ld  Files %ld  %s", n.folders, n.files, in_words(n.all, a));
        }
    }
    i = (r.w - w - 20) / app_cw;
    draw_textn(6, (r.h - app_ch) / 2, b, i > (int)strlen(b) ? (int)strlen(b) : i < 0 ? 0 : i);
    if (which < 2)
    {
        draw_style(few && which == 1 ? BOLD : PLAIN);
        draw_text(r.w - w - 8, (r.h - app_ch) / 2, word[which]);
    }
}

/* a click on it makes the window the destination, or the source if it was that */
void strip_click(FORM *f, CONTROL *c)
{
    (void)c;
    if (f == dest() || (f != source() && !dest()))
    {
        sides(f, source() == f ? dest() : source());
    }
    else if (f == source())
    {
        sides(dest(), f);
    }
    else
    {
        sides(source(), f);
    }
}

void path_draw(FORM *f, CONTROL *c)
{
    GRECT r;
    const char *p = files_folder(files_of(f));
    int n, room;
    ctl_rect(c, &r);
    draw_color(WHITE);
    draw_box(0, 0, r.w, r.h);
    draw_color(BLACK);
    draw_line(0, 0, r.w, 0);
    p = *p ? p : "Disks";
    n = strlen(p);
    room = (r.w - 24) / app_cw;
    draw_text(6, (r.h - app_ch) / 2 + 1, n > room && room > 0 ? p + n - room : p);
}

void path_click(FORM *f, CONTROL *c)
{
    char p[ROOM];
    (void)c;
    strcpy(p, files_folder(files_of(f)));
    if (app_ask("Go to which folder?", p, 61) && *p)
    {
        go_to(f, p);
    }
}

/* the name of the folder, and what is free on its disk. That takes a while on big ones, so it is kept until something changes */
static double room_on[26];
static char   room_known[26];

static void title(FORM *f)
{
    const char *p = files_folder(files_of(f));
    char b[90], s[24], n[60];
    int d = (*p & 0xdf) - 'A';
    if (!*p)
    {
        strcpy(b, "Disks");
    }
    else
    {
        sprintf(n, "%.50s", strlen(p) <= 3 ? p : leaf(p));
        if (d >= 2 && d < 26 && !room_known[d])
        {
            unsigned long v[4];
            room_known[d] = 1;
            room_on[d] = Dfree(v, d + 1) >= 0 ? (double)v[0] * v[2] * v[3] : -1;
        }
        if (d < 2 || d > 25 || room_on[d] < 0)
        {
            strcpy(b, n);
        }
        else
        {
            sprintf(b, "%s, %s free", n, in_words(room_on[d], s));
        }
    }
    if (strcmp(f->title, b))
    {
        form_title(f, b);
    }
}

void status(FORM *f)
{
    if (!files_of(f))
    {
        return;
    }
    title(f);
    ctl_redraw(form_control(f, "strip"));
    ctl_redraw(form_control(f, "path"));
}

void folder_view(FORM *f, int icons)
{
    files_view(files_of(f), icons);
}

/* the bar is as high as its pictures, whatever the size of the letters */
static void dress(FORM *f)
{
    CONTROL *b = form_control(f, "bar"), *c = files_of(f);
    int h = nbar[BAR_TOOLS] ? (28 * 16 + app_ch - 1) / app_ch : 0, by = h - b->h;
    if (app_ch >= 16 && h)
    {
        h = 28;
        by = h - b->h;
    }
    ctl_hide(b, !h);
    if (by && h)
    {
        ctl_size(b, b->w, h);
    }
    if (h)
    {
        bar_fill(b);
    }
    by = b->y + h - c->y;
    if (by)
    {
        ctl_move(c, 0, c->y + by);
        ctl_size(c, c->w, c->h - by);
    }
}

void bars_again(void)
{
    FORM *f;
    for (f = form_next(NULL); f; f = form_next(f))
    {
        if (f->win && files_of(f))
        {
            dress(f);
            form_redraw(f);
        }
    }
    if (pad_shown())
    {
        pad_show(1);
    }
    if (dock_shown())
    {
        dock_show(1);
    }
    if (pad_shown() || dock_shown())
    {
        if (source())
        {
            form_front(source());                       /* it has come to the front */
        }
    }
}

/* ---- opening ---- */

static void to_path(const char *path, char *p)
{
    sprintf(p, "%.138s", path);
    if (*p && p[strlen(p) - 1] != '\\')
    {
        strcat(p, "\\");
    }
}

void go_to(FORM *f, const char *path)
{
    char p[ROOM];
    to_path(path, p);
    if (!*p)
    {
        files_disks(files_of(f));
    }
    else
    {
        files_show(files_of(f), p);
    }
    from_desk = 0;
    status(f);
}

FORM *open_folder(const char *path)
{
    FORM *f;
    char p[ROOM];
    to_path(path, p);
    for (f = form_next(NULL); f; f = form_next(f))      /* it is open already */
    {
        if (f->win && files_of(f) && !stricmp(files_folder(files_of(f)), p))
        {
            form_show(f);
            return f;
        }
    }
    return new_window(p);
}

FORM *new_window(const char *path)
{
    FORM *f = form_new(&frm_folder);
    CONTROL *c;
    char p[ROOM];
    to_path(path, p);
    if (!f)
    {
        app_say("There is not enough memory for another window.");
        return NULL;
    }
    c = files_of(f);
    if (show_icons)
    {
        files_view(c, 1);
    }
    dress(f);
    if (*p)
    {
        files_show(c, p);
        if (stricmp(files_folder(c), p))                /* it could not be read, and we have been told why */
        {
            form_drop(f);
            return NULL;
        }
    }
    else
    {
        files_disks(c);
    }
    title(f);
    {
        GRECT d, b;                                     /* beside the disks and the buttons, and each a little lower than the last one */
        static int n;
        int x, w, h;
        wind_rect(0, WF_WORKXYWH, &d);
        x = d.x + 9 * app_cw;
        w = d.x + d.w - x;
        if (pad_shown())
        {
            form_where(&frm_buttons, &b);
            if (b.x > d.x + d.w / 2)
            {
                w = b.x - x;
            }
        }
        d.h -= dock_high();
        if (low_screen())
        {
            x = d.x + 2;
            w = d.w + app_cw;
        }
        w -= 5 * app_cw;
        w = w > 64 * app_cw ? 64 * app_cw : w < 34 * app_cw ? 34 * app_cw : w;
        h = low_screen() ? d.h - 8 : d.h * 2 / 3;
        h = h > 24 * app_ch ? 24 * app_ch : h < 12 * app_ch ? 12 * app_ch : h;
        h = h > d.h - app_ch ? d.h - app_ch : h;
        form_place(f, x + n % 4 * app_cw, d.y + 4 + n % 4 * (d.h - h - 8) / 3, w, h);
        n++;
    }
    if (!form_show(f))
    {
        return NULL;
    }
    from_desk = 0;
    on_folder_front(f, NULL);
    if (f != source())
    {
        sides(f, source());
    }
    return f;
}

static void look_at_these(int drive, const char *folder)
{
    FORM *f, *next;
    memset(room_known, 0, sizeof room_known);
    for (f = form_next(NULL); f; f = next)
    {
        const char *p;
        next = form_next(f);
        if (!f->win || !files_of(f))
        {
            continue;
        }
        p = files_folder(files_of(f));
        if (*p && !file_is_folder(p))
        {
            form_close(f);
            continue;
        }
        if ((!folder || !stricmp(p, folder)) && (drive < 0 || (p[0] & 0xdf) - 'A' == drive))
        {
            files_refresh(files_of(f));
        }
        status(f);
    }
}

void look_again(int drive)
{
    look_at_these(drive, NULL);
}

void look_there(const char *folder)
{
    look_at_these(-1, folder);
}

/* another folder in the same window, or another choice */
void on_folder_change(FORM *f, CONTROL *c)
{
    static FORM *of;
    static char was[ROOM];
    from_desk = 0;
    if (of != f || strcmp(was, files_folder(c)))
    {
        of = f;
        strcpy(was, files_folder(c));
        status(f);
        return;
    }
    ctl_redraw(form_control(f, "strip"));
}

void on_file_open(FORM *f, CONTROL *c)
{
    char p[ROOM];
    (void)f;
    from_desk = 0;
    open_path(files_path(c, ctl_value(c), p));
}

/* what is to be done with files that are dropped depends on the keys that are down */
static void dropped(const char *files, const char *from, const char *to)
{
    int k = drop_keys(), i = k & K_CTRL ? 1 : k & 3 ? 2 : k & K_ALT ? 3 : 0;
    what_do(*when[i].does ? when[i].does : "Copy", files, from, to);
}

/* files are dropped on a window: on one of its folders or programs, or into the folder that it shows */
void on_folder_drop(FORM *f, CONTROL *c)
{
    int row = table_at(c, f->x, f->y);
    char to[ROOM], from[ROOM];
    strcpy(from, drop_from() && drop_from()->type == CT_FILES ? files_folder(drop_from()) : "");
    if (row >= 0 && !(drop_from() == c && c->value >= 0 && row == ctl_value(c)))
    {
        files_path(c, row, to);
        if (file_is_folder(to))
        {
            dropped(drop_text(), from, to);
            return;
        }
        if (file_is_program(to))
        {
            start_with(to, drop_text());
            return;
        }
    }
    if (drop_from() != c && *files_folder(c))
    {
        dropped(drop_text(), from, files_folder(c));
    }
}

void on_folder_key(FORM *f, CONTROL *c)
{
    (void)c;
    from_desk = 0;
    if ((f->keycode & 255) == 13 && table_picked(files_of(f), table_picked(files_of(f), -1)) >= 0)
    {
        line_do("Open", NULL, NULL, NULL, 0);           /* several: all of them */
        f->keycode = 0;
    }
}

void on_bar(FORM *f, CONTROL *c)
{
    int i = ctl_value(c);
    ACTION *a = i >= 0 && i < nbar[BAR_TOOLS] ? action_find(bar[BAR_TOOLS][i]) : NULL;
    from_desk = 0;
    if (f != source())
    {
        sides(f, source());                             /* the bar of a window is for that window */
    }
    if (a)
    {
        action_do(a);
    }
}

/* files are dropped on one of its buttons */
void on_bar_drop(FORM *f, CONTROL *c)
{
    int i = toolbar_at(c, f->x, f->y);
    ACTION *a = i >= 0 ? action_find(bar[BAR_TOOLS][i]) : NULL;
    if (a)
    {
        line_do(a->does, drop_text(), NULL, NULL, a->quiet);
    }
}
