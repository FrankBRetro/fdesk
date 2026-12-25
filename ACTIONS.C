/* Actions: everything that FDesk does has a name, a key, a picture and one or more command lines, all of which can be changed.
 * They are in FDESK.ACT, a text file:
 *     action Copy              begins one; then come
 *      icon COPY   key F3   hint ...   colours 0 1   quiet   do Copy
 *     toolbar Copy             what is in the bars, one after the other; - is a gap
 *     buttons Copy
 *     across 1
 *     dock C:\APPS\EDWORD\EDWORD.PRG|EdWord|EDWOR
 *     when *.LZH|Unpack        what is done with such files, or when something is dropped
 * A command line is one of the commands below, the name of an action, or a program with what it gets.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <formlow.h>
#include <toolbar.h>
#include <tablelow.h>
#include <tos.h>
#include <ctype.h>

ACTION *action[ACTIONS];
int     nactions;
char    bar[BARS][ONBAR][24];
int     nbar[BARS], pad_across = 1;
WHEN    when[DROPS + KINDS];
int     nwhen;
static const char *const drops[DROPS] = { "Drop", "Drop with Control", "Drop with Shift", "Drop with Alternate" };

static const char standard[] =
    "action Open\nicon RUN\nkey ^O\nhint Open what is chosen\ndo Open\n"
    "action Show the contents\nicon VIEW\nkey ^E\nhint Look into the chosen files\ndo View\n"
    "action Information\nicon INFO\nkey ^I\nhint Size, date and name of what is chosen\ndo Info\n"
    "action Rename\nicon RENAM\nkey F2\nhint Another name for what is chosen\ndo Rename\n"
    "action New folder\nicon NEWDI\nkey ^N\nhint A new folder in the source\ncolours 0 4\ndo NewFolder\n"
    "action New window\nicon WINDO\nkey F7\nhint Another window, with the disks\ndo NewWindow\n"
    "action Put on the desktop\nicon STAR\nkey ^D\nhint An icon on the desktop for what is chosen\ndo PutOut\n"
    "action Quit\nkey ^Q\nhint Leave FDesk\ndo Quit\n"
    "action Cut\nkey ^X\nhint Paste moves it from here\ndo Cut\n"
    "action Clip\nkey ^C\nhint Paste copies it from here\ndo Clip\n"
    "action Paste\nkey ^V\nhint Put here what was cut or clipped\ndo Paste\n"
    "action Choose all\nicon ALL\nkey ^A\nhint Choose everything in this window\ndo All\n"
    "action Choose none\nicon NONE\nkey F9\nhint Nothing is chosen any more\ndo None\n"
    "action Choose like\nicon FIND\nkey F8\nhint Choose names like *.TXT\ndo Choose {ask Names like:}\n"
    "action Trash\nicon TRASH\nkey ^T Delete\nhint Put what is chosen into the trash\ncolours 0 2\ndo Trash\n"
    "action Empty the trash\nicon DELET\nhint Delete what is in the trash for good\ndo EmptyTrash\n"
    "action Delete\nicon DELET\nhint Delete what is chosen, for good\ncolours 0 2\ndo Delete\n"
    "action Copy\nicon COPY\nkey F3\nhint Copy what is chosen to the destination\ncolours 0 11\ndo Copy\n"
    "action Move\nicon MOVE\nkey F4\nhint Move what is chosen to the destination\ncolours 0 11\ndo Move\n"
    "action Swap\nicon SWAP\nkey F5\nhint Exchange source and destination\ndo Swap\n"
    "action Same folder\nicon WINDO\nkey F6\nhint Show the source's folder in the destination too\ndo Same\n"
    "action Parent\nicon UP\nkey ^P Backspace\nhint The folder that this one is in\ndo Parent\n"
    "action Disks\nicon DISKS\nkey F1\nhint A list of all disks\ndo Disks\n"
    "action Go to\nicon FIND\nkey ^G\nhint Type in where to go\ndo Go\n"
    "action Look again\nicon AGAIN\nkey ^R\nhint Read the folders again\ndo Again\n"
    "action As a list\nicon LIST\nkey ^L\nhint With sizes and dates\ndo List\n"
    "action As icons\nicon ICONS\nkey ^K\nhint Files as icons\ndo Icons\n"
    "action By name\nhint Sort by name\ndo Sort name\n"
    "action By size\nhint Sort by size\ndo Sort size\n"
    "action By date\nhint Sort by date\ndo Sort date\n"
    "action Hidden files\nkey ^H\nhint Show hidden files, or not\ndo Hidden\n"
    "action Tidy the desktop\nhint Put the icons in order\ndo Tidy\n"
    "action Pack\nicon PACK\nhint Pack what is chosen into a ZIP in the destination\ncolours 1 6\ndo Shell zip -r {d}\"{ask Name of the archive:}\" {O}\n"
    "action Unpack\nicon UNPAC\nhint Unpack the chosen ZIP into the destination\ncolours 1 6\ndo Shell unzip -d {d} {f}\n"
    "action Unpack LHA\nicon UNPAC\nhint Unpack the chosen LZH into the destination\ncolours 1 6\ndo Shell cd {d} ; lha x {f}\n"
    "action Unpack TAR\nicon UNPAC\nhint Unpack the chosen TAR or TGZ into the destination\ncolours 1 6\ndo Shell tar -x -C {d} -f {f}\n"
    "action Choose others\nicon ALL\nhint Choose what is not chosen, and the other way round\ndo Toggle\n"
    "action Top\nicon UP\nhint The first folder of this disk\ndo Root\n"
    "action Copy as\nicon COPY\nhint Copy under a new name\ncolours 0 11\ndo CopyAs\n"
    "action Move as\nicon MOVE\nhint Move under a new name\ncolours 0 11\ndo MoveAs\n"
    "action Duplicate\nicon COPY\nhint A copy in the same folder\ncolours 0 11\ndo Duplicate\n"
    "action Check fit\nicon DISKS\nhint Does it fit on the destination's disk?\ndo CheckFit\n"
    "action Get sizes\nicon INFO\nhint How much is in the folders\ndo GetSizes\n"
    "action Hex read\nicon VIEW\nhint Show files byte by byte\ndo HexRead\n"
    "action Find file\nicon FIND\nkey ^F\nhint Look for names in the source and all its folders\ncolours 1 5\ndo Background FINDFILE \"{ask Names like:}\" {s}\n"
    "action Search\nicon FIND\nhint Look for a text in what is chosen\ncolours 1 5\ndo Background SEARCH \"{ask Text to look for:}\" {F}\n"
    "action Listing\nicon LIST\nhint A list of all that is in the source\ndo Background LISTING {s}\n"
    "action Join\nicon PACK\nhint Make one file of those that are chosen\ndo Background JOIN {d}\"{ask Name of the new file:}\" {F}\n"
    "action Split\nicon UNPAC\nhint Cut files into pieces, in the destination\ndo Background SPLIT {ask How many KB each?} {d} {F}\n"
    "action Protect\nhint Make files read-only\nquiet\ndo Background PROTECT +r {F}\n"
    "action Unprotect\nhint Files can be changed again\nquiet\ndo Background PROTECT -r {F}\n"
    "action Date stamp\nhint Give files the date and time of now\nquiet\ndo Background PROTECT now {F}\n"
    "action Command\nicon SHELL\nkey F10\nhint Type a command for the shell\ncolours 0 1\ndo Shell {ask Command:}\n"
    "action Actions\nicon PREFS\nhint Change what FDesk can do\ndo Actions\n"
    "action Bars\nhint Change the bars\ndo Bars\n"
    "action Mouse and files\nhint What a drop or a double click does\ndo When\n"
    "action Buttons\nhint Show the window with the buttons, or not\ndo Buttons\n"
    "action Dock\nhint Show the programs at the bottom, or not\ndo Dock\n"
    "action Programs in the dock\nhint Change what is in the dock\ndo EditDock\n"
    "action Preferences\nicon PREFS\nhint Change the preferences\ndo Prefs\n"
    "action Colours\nhint The colours while FDesk is in front\ndo Colours\n"
    "action Save the desktop\nkey ^S\nhint Icons and windows will come back like this\ndo Save\n"
    "action Tile\nhint All windows beside each other\ndo Tile\n"
    "action Cascade\nhint All windows one behind the other\ndo Cascade\n"
    "action Next\nkey ^W\nhint The next window to the front\ndo Next\n"
    "action Close\nkey ^U\nhint Close this window\ndo Close\n"
    "toolbar Parent\ntoolbar Disks\ntoolbar -\ntoolbar As a list\ntoolbar As icons\ntoolbar -\ntoolbar Copy\ntoolbar Move\ntoolbar New folder\ntoolbar Rename\ntoolbar Trash\ntoolbar -\ntoolbar Show the contents\ntoolbar Information\ntoolbar Look again\n"
    "buttons Choose all\nbuttons Choose none\nbuttons Copy\nbuttons Move\nbuttons New folder\nbuttons Trash\nbuttons Delete\nbuttons Pack\nbuttons Unpack\nbuttons Swap\nbuttons Same folder\nbuttons Get sizes\nbuttons Find file\nbuttons Search\nbuttons Command\nacross 1\n"
    "when Drop|Copy\nwhen Drop with Control|Move\nwhen Drop with Shift|Move\nwhen Drop with Alternate|PutOut\n"
    "when *.ZIP|Unpack\nwhen *.LZH|Unpack LHA\nwhen *.LHA|Unpack LHA\nwhen *.TAR|Unpack TAR\nwhen *.TGZ|Unpack TAR\n";

char *copy_of(const char *s)
{
    char *p = malloc(strlen(s) + 1);
    if (p)
    {
        strcpy(p, s);
    }
    return p;
}

/* ---- the file ---- */

static void forget_all(void)
{
    while (nactions)
    {
        free(action[--nactions]->does);
        free(action[nactions]);
    }
    while (nwhen)
    {
        free(when[--nwhen].does);
    }
    nbar[BAR_TOOLS] = nbar[BAR_PAD] = 0;
    ndocked = 0;
}

void when_put(const char *what, const char *does)
{
    int i;
    for (i = 0; i < nwhen && stricmp(when[i].what, what); i++)
    {
    }
    if (i == nwhen)
    {
        if (nwhen == DROPS + KINDS)
        {
            return;
        }
        sprintf(when[nwhen++].what, "%.23s", what);
        when[i].does = NULL;
    }
    free(when[i].does);
    when[i].does = copy_of(does);
}

/* the word at the start of a line, and what is behind it */
static char *is(char *line, const char *word)
{
    int n = strlen(word);
    if (strncmp(line, word, n) || (line[n] && line[n] != ' '))
    {
        return NULL;
    }
    return line[n] ? line + n + 1 : line + n;
}

static void read_them(char *s)
{
    ACTION *a = NULL;
    char *end, *v;
    int i;
    for (i = 0; i < DROPS; i++)
    {
        when_put(drops[i], "");
    }
    for (; *s; s = end)
    {
        end = s + strcspn(s, "\r\n");
        while (*end == '\r' || *end == '\n')
        {
            *end++ = 0;
        }
        while (*s == ' ' || *s == '\t')
        {
            s++;
        }
        if ((v = is(s, "action")) != NULL)
        {
            a = nactions < ACTIONS ? calloc(1, sizeof(ACTION)) : NULL;
            if (!a || (a->does = copy_of("")) == NULL)
            {
                free(a);
                a = NULL;
                continue;
            }
            sprintf(a->name, "%.20s", v);
            a->fg = 1;
            a->bg = 8;
            action[nactions++] = a;
        }
        else if ((v = is(s, "toolbar")) != NULL || (v = is(s, "buttons")) != NULL)
        {
            i = *s == 't' ? BAR_TOOLS : BAR_PAD;
            if (nbar[i] < ONBAR)
            {
                sprintf(bar[i][nbar[i]++], "%.23s", v);
            }
        }
        else if ((v = is(s, "across")) != NULL)
        {
            pad_across = atoi(v);
            pad_across = pad_across < 1 ? 1 : pad_across > 8 ? 8 : pad_across;
        }
        else if ((v = is(s, "dock")) != NULL)
        {
            dock_add(v);
        }
        else if ((v = is(s, "when")) != NULL)
        {
            char *q = strchr(v, '|');
            if (q)
            {
                *q = 0;
                when_put(v, q + 1);
            }
        }
        else if (!a)
        {
            continue;
        }
        else if ((v = is(s, "icon")) != NULL)
        {
            sprintf(a->icon, "%.63s", v);
        }
        else if ((v = is(s, "key")) != NULL)
        {
            sprintf(a->key, "%.23s", v);
        }
        else if ((v = is(s, "hint")) != NULL)
        {
            sprintf(a->hint, "%.55s", v);
        }
        else if ((v = is(s, "colours")) != NULL)
        {
            a->fg = strtol(v, &v, 10) & 15;
            a->bg = strtol(v, NULL, 10) & 15;
        }
        else if (is(s, "quiet"))
        {
            a->quiet = 1;
        }
        else if ((v = is(s, "do")) != NULL)
        {
            char *n = malloc(strlen(a->does) + strlen(v) + 2);
            if (n)
            {
                sprintf(n, *a->does ? "%s\n%s" : "%s%s", a->does, v);
                free(a->does);
                a->does = n;
            }
        }
    }
}

void actions_standard(void)
{
    char *t = copy_of(standard);
    forget_all();
    if (t)
    {
        read_them(t);
        free(t);
    }
    dock_find();
    actions_changed();
}

void actions_load(void)
{
    char p[ROOM], *t;
    sprintf(p, "%sFDESK.ACT", home);
    t = file_read(p, NULL);
    if (t)
    {
        read_them(t);
        free(t);
    }
    if (!nactions)
    {
        actions_standard();
        return;
    }
    actions_changed();
}

void actions_save(void)
{
    long n = 200;
    int i, k;
    char *b, *q, p[ROOM];
    for (i = 0; i < nactions; i++)
    {
        n += sizeof(ACTION) + 60 + 6 * strlen(action[i]->does);
    }
    for (i = 0; i < nwhen; i++)
    {
        n += 40 + strlen(when[i].does);
    }
    n += (nbar[0] + nbar[1]) * 36L + ndocked * (sizeof(DOCKED) + 12L);
    b = q = malloc(n);
    if (!b)
    {
        app_say("There is not enough memory to save the actions.");
        return;
    }
    q += sprintf(q, "; FDesk's actions. README.md explains this file\r\n");
    for (i = 0; i < nactions; i++)
    {
        const ACTION *a = action[i];
        const char *s = a->does;
        q += sprintf(q, "action %s\r\n", a->name);
        if (*a->icon)
        {
            q += sprintf(q, " icon %s\r\n", a->icon);
        }
        if (*a->key)
        {
            q += sprintf(q, " key %s\r\n", a->key);
        }
        if (*a->hint)
        {
            q += sprintf(q, " hint %s\r\n", a->hint);
        }
        if (a->fg != 1 || a->bg != 8)
        {
            q += sprintf(q, " colours %d %d\r\n", a->fg, a->bg);
        }
        if (a->quiet)
        {
            q += sprintf(q, " quiet\r\n");
        }
        while (*s)
        {
            k = strcspn(s, "\n");
            q += sprintf(q, " do %.*s\r\n", k, s);
            s += k + (s[k] != 0);
        }
    }
    for (i = 0; i < nbar[BAR_TOOLS]; i++)
    {
        q += sprintf(q, "toolbar %s\r\n", bar[BAR_TOOLS][i]);
    }
    for (i = 0; i < nbar[BAR_PAD]; i++)
    {
        q += sprintf(q, "buttons %s\r\n", bar[BAR_PAD][i]);
    }
    q += sprintf(q, "across %d\r\n", pad_across);
    for (i = 0; i < ndocked; i++)
    {
        q += sprintf(q, "dock %s|%s|%s\r\n", docked[i].path, docked[i].name, docked[i].icon);
    }
    for (i = 0; i < nwhen; i++)
    {
        q += sprintf(q, "when %s|%s\r\n", when[i].what, when[i].does);
    }
    sprintf(p, "%sFDESK.ACT", home);
    if (!file_write(p, b, q - b))
    {
        app_say("The actions could not be saved: FDESK.ACT cannot be written.");
    }
    free(b);
}

ACTION *action_find(const char *name)
{
    int i;
    for (i = 0; i < nactions; i++)
    {
        if (!stricmp(action[i]->name, name))
        {
            return action[i];
        }
    }
    return NULL;
}

/* ---- keys ---- */

void key_name(int key, int ks, char *b)
{
    static const char rows[] = "\020QWERTYUIOP\036ASDFGHJKL\054ZXCVBNM";
    int scan = key >> 8 & 255, c = key & 255;
    *b = 0;
    if (scan >= 0x3b && scan <= 0x44)
    {
        sprintf(b, "F%d", scan - 0x3a + (ks & 3 ? 10 : 0));
    }
    else if (scan >= 0x54 && scan <= 0x5d)
    {
        sprintf(b, "F%d", scan - 0x54 + 11);
    }
    else if (scan == 0x62 || scan == 0x52 || scan == 0x53 || scan == 0x0e)
    {
        strcpy(b, scan == 0x62 ? "Help" : scan == 0x52 ? "Insert" : scan == 0x53 ? "Delete" : "Backspace");
    }
    else if (ks & K_CTRL && c >= 1 && c <= 26)
    {
        sprintf(b, "^%c", c + 64);
    }
    else if (ks & K_ALT)
    {
        const char *p;
        int at = 0;
        for (p = rows; *p; p++)
        {
            if (*p < 'A')
            {
                at = *p;
            }
            else if (at++ == scan)
            {
                sprintf(b, "Alt-%c", *p);
                return;
            }
        }
    }
}

static int has_key(const ACTION *a, const char *k)
{
    const char *s = a->key;
    int n = strlen(k);
    while (*s)
    {
        int m = strcspn(s, " ");
        if (m == n && !strncmp(s, k, n))
        {
            return 1;
        }
        s += m + (s[m] != 0);
    }
    return 0;
}

int key_pressed(int key, int ks)
{
    char k[12];
    int i;
    FORM *f = form_top();
    key_name(key, ks, k);
    if (!*k || (f && !files_of(f) && f != &frm_buttons && *k != '^' && *k != 'F'))          /* Delete and the like are for files */
    {
        return 0;
    }
    for (i = 0; i < nactions; i++)
    {
        if (has_key(action[i], k))
        {
            if (f && files_of(f) && *k != '^')
            {
                from_desk = 0;
            }
            action_do(action[i]);
            return 1;
        }
    }
    return 0;
}

/* ---- the menu ---- its entries have the names of actions; those that have none come into the empty ones of "Actions" */

#define ENTRIES 90
static char entry[ENTRIES][24];
static int  own_slot[ENTRIES], known;

static void put_menu(int i, const ACTION *a)
{
    char b[50];
    if (!a)
    {
        menu_label(&app_menu[i], "");
        return;
    }
    if (*a->key)
    {
        sprintf(b, "%s\t%.*s", a->name, (int)strcspn(a->key, " "), a->key);
    }
    else
    {
        strcpy(b, a->name);
    }
    menu_label(&app_menu[i], b);
}

/* ST low has room for 40 letters, and TOS for 8000 bytes of screen behind a menu: some entries are only keys and buttons there */
static int too_much(const char *name)
{
    static const char *const less[] = { "Pack", "Unpack", "Programs in the dock", "Mouse and files", "Copy as", "Move as", "Duplicate", "Tidy the desktop" };
    int i;
    for (i = 0; i < 8; i++)
    {
        if (!strcmp(less[i], name))
        {
            return low_screen();
        }
    }
    return 0;
}

static void menu_fill(void)
{
    int i, k;
    if (!known)
    {
        for (i = 0; app_menu[i].kind != MK_END && i < ENTRIES; i++)
        {
            if (app_menu[i].kind == MK_ITEM)
            {
                sprintf(entry[i], "%.23s", app_menu[i].text);
                own_slot[i] = !*entry[i] && !low_screen();
                if (too_much(entry[i]))
                {
                    *entry[i] = 0;
                    menu_label(&app_menu[i], "");
                }
            }
            else if (app_menu[i].kind == MK_TITLE && low_screen())
            {
                const char *t = app_menu[i].text;
                menu_label(&app_menu[i], !strcmp(t, "Folder") ? "Go" : !strcmp(t, "Actions") ? "Do" : !strcmp(t, "Window") ? "Win" : t);
            }
        }
        known = i;
    }
    for (i = 0; i < known; i++)
    {
        if (app_menu[i].kind == MK_ITEM && !own_slot[i])
        {
            put_menu(i, action_find(entry[i]));
        }
    }
    for (i = 0; i < known; i++)
    {
        if (own_slot[i])
        {
            *entry[i] = 0;
        }
    }
    for (i = k = 0; k < 2 * nactions; k++)              /* first the user's own ones, then those of ours that are not in the menu yet */
    {
        const ACTION *a = action[k % nactions];
        char n[34];
        int j;
        sprintf(n, "action %s\n", a->name);
        if ((strstr(standard, n) == NULL) != (k < nactions))
        {
            continue;
        }
        for (j = 0; j < known && stricmp(entry[j], a->name); j++)
        {
        }
        while (i < known && !own_slot[i])
        {
            i++;
        }
        if (i == known)
        {
            break;
        }
        if (j == known)
        {
            strcpy(entry[i++], a->name);
        }
    }
    for (i = 0; i < known; i++)
    {
        if (own_slot[i])
        {
            put_menu(i, *entry[i] ? action_find(entry[i]) : NULL);
        }
    }
}

void tick(const char *name, int on)
{
    int i;
    for (i = 0; i < known; i++)
    {
        if (!strcmp(entry[i], name))
        {
            menu_check(&app_menu[i], on);
        }
    }
}

void m_action(FORM *f, CONTROL *c)
{
    ACTION *a = action_find(entry[(MENUITEM *)c - app_menu]);
    (void)f;
    if (a)
    {
        action_do(a);
    }
}

void actions_changed(void)
{
    menu_fill();
    bars_again();
}

/* ---- the bars ---- */

const PICTURE *icon_in(FORM *f, const char *prefix, const char *name)
{
    char n[16];
    CONTROL *c;
    sprintf(n, "%s%.5s", prefix, name);
    for (c = f->ctl; c < f->ctl + f->n; c++)
    {
        if (!stricmp(c->name, n))
        {
            return *(const PICTURE *const *)c->picture;
        }
    }
    return NULL;
}

const PICTURE *action_icon(const ACTION *a)
{
    return !a || !*a->icon || strlen(a->icon) > 5 ? NULL : icon_in(&frm_pics, "p_", a->icon);
}

void bar_fill(CONTROL *c)
{
    static const PICTURE *pic[ONBAR];
    char *t = malloc(ONBAR * 70), *q = t;
    int i;
    if (!t)
    {
        return;
    }
    *t = 0;
    for (i = 0; i < nbar[BAR_TOOLS]; i++)
    {
        const ACTION *a = action_find(bar[BAR_TOOLS][i]);
        pic[i] = action_icon(a);
        q += sprintf(q, "%s", i ? "\n" : "");
        if (!a)
        {
            strcpy(q, "-");
        }
        else if (pic[i] || !*a->icon)
        {
            strcpy(q, a->name);
        }
        else
        {
            sprintf(q, "=%s", a->icon);
        }
        q += strlen(q);
    }
    toolbar_set(c, t, pic);
    free(t);
}

/* ---- the window with the buttons ---- */

#define PAD_W 13                        /* letters */
static int pad_x, pad_y, pad_placed;

static void pad_fill(void)
{
    GRECT d;
    int i, n = nbar[BAR_PAD], rows, most, across = pad_across;
    char *t = malloc(ONBAR * 24 + 1), *q = t;
    wind_rect(0, WF_WORKXYWH, &d);
    most = (d.h - dock_high() - 3 * app_ch) / (app_ch + app_ch / 8);        /* as many as fit above the dock, then another column */
    while (across < 8 && (n + across - 1) / across > most)
    {
        across++;
    }
    rows = (n + across - 1) / across;
    buttons_pad.max = across;
    frm_buttons.w = buttons_pad.w = across * PAD_W * 8;
    frm_buttons.h = buttons_pad.h = ((rows ? rows : 1) * (app_ch + app_ch / 8) * 16 + app_ch - 1) / app_ch;
    if (!t)
    {
        return;
    }
    *t = 0;
    for (i = 0; i < n; i++)
    {
        q += sprintf(q, "%s%s", i ? "\n" : "", action_find(bar[BAR_PAD][i]) ? bar[BAR_PAD][i] : "-");
    }
    toolbar_set(&buttons_pad, t, NULL);
    free(t);
    for (i = 0; i < n; i++)
    {
        const ACTION *a = action_find(bar[BAR_PAD][i]);
        if (a)
        {
            toolbar_colour(&buttons_pad, i, a->fg, a->bg);
        }
    }
}

int pad_shown(void)
{
    return frm_buttons.win != 0;
}

void pad_show(int on)
{
    GRECT r, d;
    if (frm_buttons.win)
    {
        form_where(&frm_buttons, &r);
        pad_x = r.x;
        pad_y = r.y;
        pad_placed = 1;
        form_drop(&frm_buttons);                        /* it may have another size when it comes back */
        form_add(&frm_buttons);
    }
    tick("Buttons", on);
    if (!on)
    {
        return;
    }
    pad_fill();
    wind_rect(0, WF_WORKXYWH, &d);
    if (!pad_placed)
    {
        r.x = d.x;
        r.y = d.y;
        r.w = buttons_pad.w * app_cw / 8;
        r.h = 16;
        wind_calc(WC_BORDER, NAME | CLOSER | MOVER, &r, &r);
        pad_x = d.x + d.w - r.w - 6;
        pad_y = d.y + 8;
    }
    form_place(&frm_buttons, pad_x, pad_y, 0, 0);
    form_show(&frm_buttons);
}

void pad_click(FORM *f, CONTROL *c)
{
    ACTION *a = action_find(bar[BAR_PAD][ctl_value(c)]);
    (void)f;
    if (a)
    {
        action_do(a);
    }
}

/* files are dropped on a button: the action gets them */
void pad_drop(FORM *f, CONTROL *c)
{
    int i = toolbar_at(c, f->x, f->y);
    ACTION *a = i >= 0 ? action_find(bar[BAR_PAD][i]) : NULL;
    if (a)
    {
        line_do(a->does, drop_text(), NULL, NULL, a->quiet);
    }
}

void on_buttons_close(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    tick("Buttons", 0);
}

/* ---- what the button under the mouse is for ---- the strip of a window says it */

char hint[90];
FORM *hint_form;
static int   hovering;
static FORM *over_form;

void hints(void)
{
    GRECT r;
    short x, y, b, k;
    int i = -1;
    FORM *f = over_form, *g;
    CONTROL *c = NULL;
    const ACTION *a = NULL;
    char t[90] = "";
    if (hovering && f == &frm_dock && f->win)
    {
        const char *n;
        graf_mkstate(&x, &y, &b, &k);
        n = dock_hint(x, y);
        if (n)
        {
            sprintf(t, "%.80s", n);
        }
    }
    else if (hovering && f && f->win)
    {
        c = f == &frm_buttons ? &buttons_pad : form_control(f, "bar");
        graf_mkstate(&x, &y, &b, &k);
        ctl_rect(c, &r);
        i = toolbar_at(c, x - r.x, y - r.y);
        a = i >= 0 ? action_find(bar[f == &frm_buttons ? BAR_PAD : BAR_TOOLS][i]) : NULL;
    }
    if (a)
    {
        sprintf(t, *a->key ? "%s (%s)" : "%s", *a->hint ? a->hint : a->name, a->key);
    }
    g = !*t ? NULL : f == &frm_buttons || f == &frm_dock ? source() : f;
    if (!strcmp(t, hint) && g == hint_form)
    {
        return;
    }
    f = hint_form;
    hint_form = g;
    strcpy(hint, t);
    for (g = form_next(NULL); g; g = form_next(g))
    {
        if (g->win && files_of(g) && (g == f || g == hint_form))
        {
            ctl_redraw(form_control(g, "strip"));
        }
    }
}

void on_bar_over(FORM *f, CONTROL *c)
{
    (void)c;
    hovering = f->over;
    over_form = f;
    hints();
    clock_look();
}

int hover(void)
{
    return hovering;
}

void pad_over(FORM *f, CONTROL *c)
{
    on_bar_over(f, c);
}

void dock_over(FORM *f, CONTROL *c)
{
    on_bar_over(f, c);
}

/* ---- doing it ---- */

enum { V_OPEN, V_VIEW, V_INFO, V_RENAME, V_NEWFOLDER, V_NEWWINDOW, V_PUTOUT, V_CUT, V_CLIP, V_PASTE, V_ALL, V_NONE, V_CHOOSE, V_TRASH, V_EMPTY, V_DELETE, V_COPY, V_MOVE,
       V_SWAP, V_SOURCE, V_DEST, V_SAME, V_PARENT, V_DISKS, V_GO, V_AGAIN, V_LIST, V_ICONS, V_SORT, V_HIDDEN, V_TIDY, V_SHELL, V_BACKGROUND, V_SAY, V_ASK, V_ACTIONS, V_BARS, V_WHEN, V_BUTTONS, V_PREFS, V_SAVE,
       V_TILE, V_CASCADE, V_NEXT, V_CLOSE, V_QUIT, V_TOGGLE, V_ROOT, V_COPYAS, V_MOVEAS, V_DUPLICATE, V_CHECKFIT, V_GETSIZES, V_HEX, V_NOTCHOOSE, V_DOCK, V_DOCKED, V_COLOURS };
const char *const verb[] = { "Open", "View", "Info", "Rename", "NewFolder", "NewWindow", "PutOut", "Cut", "Clip", "Paste", "All", "None", "Choose", "Trash", "EmptyTrash", "Delete", "Copy", "Move",
       "Swap", "Source", "Dest", "Same", "Parent", "Disks", "Go", "Again", "List", "Icons", "Sort", "Hidden", "Tidy", "Shell", "Background", "Say", "Ask", "Actions", "Bars", "When", "Buttons", "Prefs", "Save",
       "Tile", "Cascade", "Next", "Close", "Quit", "Toggle", "Root", "CopyAs", "MoveAs", "Duplicate", "CheckFit", "GetSizes", "HexRead", "Unchoose", "Dock", "EditDock", "Colours", NULL };

static FORM *need_source(void)
{
    FORM *f = source();
    if (!f)
    {
        app_say("This is for a folder's window: open one first.");
    }
    return f;
}

static int need_files(RUN *r)
{
    if (!r->files)
    {
        app_say("Choose files or folders first.");
    }
    return r->files != NULL;
}

static int need_folder(const char *p, const char *what)
{
    char b[120];
    if (*p)
    {
        return 1;
    }
    sprintf(b, *what == 'd' ? "There is no destination: open a second window with the folder that it should go to." : "Open a folder first.");
    app_say(b);
    return 0;
}

/* {f} and the like. shell: a \ at the end gets a second one, as it would hide what follows. NULL: the user said Cancel */
static char *put_in(RUN *r, const char *line, int in_shell)
{
    long room = 400 + strlen(line) + (r->files ? 2 * strlen(r->files) + 400 : 0) * (1 + (strstr(line, "{F}") || strstr(line, "{O}")) * 2);
    char *b = malloc(room), *q = b, p[ROOM + 4];
    if (!b)
    {
        app_say("There is not enough memory for this.");
        return NULL;
    }
    while (*line && q - b < room - 330)
    {
        const char *s = r->files ? r->files : "", *end = strchr(line, '}');
        int c, n = 0;
        if (*line != '{' || !end)
        {
            *q++ = *line++;
            continue;
        }
        c = line[1];
        if (!strncmp(line, "{ask", 4))
        {
            char t[80], a[62] = "";
            sprintf(t, "%.*s", end - line > 70 ? 65 : (int)(end - line) - 4, line + 4);
            if (!app_ask(*t == ' ' ? t + 1 : t, a, 61) || !*a)
            {
                free(b);
                return NULL;
            }
            q += sprintf(q, "%s", a);
        }
        else if (end == line + 2 && strchr("fFoOnsd", c))
        {
            if (strchr("fFoOn", c) && !need_files(r))
            {
                free(b);
                return NULL;
            }
            if ((c == 's' && !need_folder(r->from, "source")) || (c == 'd' && !need_folder(r->to, "destination")))
            {
                free(b);
                return NULL;
            }
            do
            {
                const char *w = p;
                if (c == 's' || c == 'd')
                {
                    strcpy(p, c == 's' ? r->from : r->to);
                }
                else if (!one_line(&s, p))
                {
                    break;
                }
                else
                {
                    slash_off(p);
                    if (c != 'f' && c != 'F')
                    {
                        w = file_name(p);
                    }
                    if (c == 'n' && strrchr(w, '.') > w)
                    {
                        *strrchr(p, '.') = 0;
                    }
                }
                if (in_shell && *w && w[strlen(w) - 1] == '\\')
                {
                    strcat(p, "\\");
                }
                if (q - b > room - 300)
                {
                    break;
                }
                q += sprintf(q, strchr(w, ' ') ? "%s\"%s\"" : "%s%s", n++ ? " " : "", w);
            }
            while (c == 'F' || c == 'O');
        }
        else
        {
            *q++ = *line++;
            continue;
        }
        line = end + 1;
    }
    *q = 0;
    return b;
}

static int verb_of(const char *line, const char **args)
{
    int n = strcspn(line, " "), i;
    char w[14];
    if (n > 12)
    {
        return -1;
    }
    sprintf(w, "%.*s", n, line);
    for (i = 0; verb[i] && stricmp(verb[i], w); i++)
    {
    }
    *args = line + n + (line[n] == ' ');
    return verb[i] ? i : -1;
}

static void each_window(int v)
{
    FORM *f = source(), *g = f ? f : front_folder();
    if (v == V_AGAIN)
    {
        drives();
        look_again(-1);
        trash_look();
        return;
    }
    if (g || (g = need_source()) != NULL)
    {
        CONTROL *c = files_of(g);
        if (v == V_ALL || v == V_NONE)
        {
            from_desk = 0;
            table_pick(c, -1, v == V_ALL);
            c->value = table_picked(c, -1);
            ctl_redraw(c);
        }
        else if (v == V_TOGGLE)
        {
            int i;
            for (i = 0; i < table_rows(c); i++)
            {
                ((TABLE *)c->data)->row[i].picked ^= 1;
            }
            c->value = table_picked(c, -1);
            from_desk = 0;
            ctl_redraw(c);
        }
        else if (v == V_ROOT)
        {
            char p[8];
            sprintf(p, "%.3s", files_folder(c));
            go_to(g, p);
        }
        else if (v == V_PARENT)
        {
            files_up(c);
        }
        else if (v == V_DISKS)
        {
            go_to(g, "");
        }
        else
        {
            folder_view(g, v == V_ICONS);
        }
        status(g);
    }
}

static void choose_like(const char *mask, int on)
{
    FORM *f = need_source();
    CONTROL *c;
    int i;
    if (!f || !*mask)
    {
        return;
    }
    c = files_of(f);
    from_desk = 0;
    for (i = 0; i < table_rows(c); i++)
    {
        const FILEINFO *v = (const FILEINFO *)table_tag(c, i);
        if (v && !v->folder && _fits(mask, v->name))
        {
            table_pick(c, i, on);
        }
    }
    ctl_redraw(c);
    status(f);
}

/* the chosen things under new names: into the destination, or beside themselves */
static int as(RUN *r, int v)
{
    const char *s = r->files;
    char p[ROOM], to[ROOM], name[62], q[90];
    int ok = 1, n = 0;
    while (ok && one_line(&s, p) && n++ < 20)
    {
        int more = *s != 0;
        slash_off(p);
        sprintf(name, "%.60s", file_name(p));
        sprintf(q, "New name for %.60s:", name);
        if (!app_ask(q, name, 61) || !*name)
        {
            return 0;
        }
        if (v == V_DUPLICATE)
        {
            strcpy(to, p);
            *(char *)file_name(to) = 0;
        }
        else
        {
            strcpy(to, r->to);
        }
        if (strcspn(name, "\\/:*?") < strlen(name) || strlen(to) + strlen(name) > 125)
        {
            app_say("This name can't be used.");
            return 0;
        }
        strcat(to, name);
        file_name_fit(to);
        ok = job_as(v == V_MOVEAS, p, to, more ? NULL : r);
    }
    return ok;
}

/* how much is chosen, and does it go on the destination's disk? */
static void check_fit(RUN *r)
{
    const char *s = r->files;
    char p[ROOM], a[24], b[24], t[200];
    long n = 0, folders = 0;
    unsigned long d[4];
    double bytes = 0, room;
    graf_mouse(BUSYBEE, NULL);
    while (one_line(&s, p))
    {
        if (file_is_folder(p))
        {
            size_of(p, &n, &folders, &bytes);
        }
        else
        {
            FILEINFO *v;
            if (folder_read(p, &v) > 0)
            {
                bytes += v->size;
                n++;
            }
            free(v);
        }
    }
    if (Dfree(d, (*r->to & 0xdf) - 'A' + 1) < 0)
    {
        graf_mouse(ARROW, NULL);
        app_say("The destination's disk can't be read.");
        return;
    }
    graf_mouse(ARROW, NULL);
    room = (double)d[0] * d[2] * d[3];
    bytes += (double)(n + folders) * d[2] * d[3] / 2;           /* on average half of each file's last cluster is empty */
    sprintf(t, bytes <= room ? "It fits: about %s, and %s are free." : "It does not fit: about %s, but only %s are free.", in_words(bytes, a), in_words(room, b));
    app_say(t);
}

/* the sizes of folders, in the list */
static void get_sizes(void)
{
    FORM *f = need_source();
    CONTROL *c;
    int i, some;
    if (!f)
    {
        return;
    }
    c = files_of(f);
    some = table_picked(c, -1) >= 0;
    graf_mouse(BUSYBEE, NULL);
    for (i = 0; i < table_rows(c) && *files_folder(c); i++)
    {
        FILEINFO *v = (FILEINFO *)table_tag(c, i);
        char p[ROOM], b[16];
        long n = 0, folders = 0;
        double bytes = 0;
        if (!v || !v->folder || (some && !((TABLE *)c->data)->row[i].picked))
        {
            continue;
        }
        size_of(files_path(c, i, p), &n, &folders, &bytes);
        v->size = (long)bytes;
        sprintf(b, "%ld", v->size);
        table_set_cell(c, i, 1, b);
    }
    graf_mouse(ARROW, NULL);
    status(f);
    ctl_redraw(c);
}

static void new_folder(void)
{
    char name[48] = "", p[ROOM];
    FORM *f = need_source();
    if (!f || !need_folder(files_folder(files_of(f)), "source") || !app_ask("Name of the new folder:", name, 41) || !*name)
    {
        return;
    }
    if (strcspn(name, "\\/:*?") < strlen(name) || strlen(files_folder(files_of(f))) + strlen(name) > 124)
    {
        app_say("A name can't have \\ / : * or ? in it, and the whole path at most 124 letters.");
        return;
    }
    sprintf(p, "%s%s", files_folder(files_of(f)), name);
    file_name_fit(p);
    if (file_is_folder(p) || !folder_make(p))
    {
        app_say(file_is_folder(p) ? "There is a folder of that name already." : "The folder could not be made.");
        return;
    }
    look_there(files_folder(files_of(f)));
}

static char *board;                     /* what was cut or clipped: paths */
static int   board_move;

static void close_front(void)
{
    FORM *f = form_top();
    if (f && f->doc)
    {
        doc_close(f);
    }
    else if (f)
    {
        form_close(f);
    }
}

/* one line. 0: stop here; 1: the next one; 2: a job is at work, which will call run_on */
static int step(RUN *r, const char *line, int deep)
{
    const char *args;
    char *t, p[ROOM], dir[ROOM];
    const char *s;
    int v = verb_of(line, &args), n, ok = 1;
    ACTION *a;
    FORM *f;
    if ((a = action_find(line)) != NULL && (v < 0 || *args))
    {
        const char *q = a->does;
        if (deep > 4)
        {
            app_say("This action uses itself.");
            return 0;
        }
        if (!strchr(q, '\n'))
        {
            r->quiet |= a->quiet;
            return step(r, q, deep + 1);
        }
        line_do(q, r->files, r->from, r->to, a->quiet);                 /* several lines: they go their own way */
        return 1;
    }
    switch (v)
    {
        case V_OPEN:
            if (!need_files(r))
            {
                return 0;
            }
            for (s = r->files, n = 0; one_line(&s, p) && n < 8; n++)
            {
                open_path(p);
            }
            return 1;
        case V_VIEW:
            if (!need_files(r))
            {
                return 0;
            }
            view_paths(r->files);
            return 1;
        case V_INFO:
        case V_RENAME:
            if (!need_files(r))
            {
                return 0;
            }
            for (s = r->files, n = 0; one_line(&s, p) && n < 8; n++)
            {
                information(p);
            }
            return 1;
        case V_NEWFOLDER:
            new_folder();
            return 1;
        case V_NEWWINDOW:
            if (*args && (t = put_in(r, args, 0)) != NULL)
            {
                new_window(*t == '"' ? "" : t);
                free(t);
                return 1;
            }
            new_window("");
            return 1;
        case V_PUTOUT:
            if (!need_files(r))
            {
                return 0;
            }
            put_out_all(r->files);
            return 1;
        case V_CUT:
        case V_CLIP:
            if (!need_files(r))
            {
                return 0;
            }
            free(board);
            board = copy_of(r->files);
            board_move = v == V_CUT;
            return 1;
        case V_PASTE:
            if (!board)
            {
                app_say("Nothing has been cut or clipped yet.");
                return 0;
            }
            f = need_source();
            if (!f || !need_folder(files_folder(files_of(f)), "source"))
            {
                return 0;
            }
            strcpy(dir, files_folder(files_of(f)));
            n = job(board_move ? J_MOVE : J_COPY, board, dir, r);
            if (n && board_move)
            {
                free(board);
                board = NULL;
            }
            return n;
        case V_ALL:
        case V_NONE:
        case V_TOGGLE:
        case V_ROOT:
        case V_PARENT:
        case V_DISKS:
        case V_AGAIN:
        case V_LIST:
        case V_ICONS:
            each_window(v);
            return 1;
        case V_CHOOSE:
        case V_NOTCHOOSE:
        case V_SAY:
        case V_ASK:
        case V_GO:
            if (v == V_GO && !*args)
            {
                f = need_source();
                if (!f)
                {
                    return 0;
                }
                strcpy(p, files_folder(files_of(f)));
                if (app_ask("Go to which folder?", p, 61) && *p)
                {
                    go_to(f, p);
                }
                return 1;
            }
            t = put_in(r, args, 0);
            if (!t)
            {
                return 0;
            }
            if (v == V_CHOOSE || v == V_NOTCHOOSE)
            {
                choose_like(t, v == V_CHOOSE);
            }
            else if (v == V_SAY)
            {
                app_say(t);
            }
            else if (v == V_ASK)
            {
                ok = app_yes(t);
            }
            else if ((f = need_source()) != NULL)
            {
                go_to(f, t);
            }
            free(t);
            return ok;
        case V_HEX:
            if (!need_files(r))
            {
                return 0;
            }
            view_bytes = 1;
            view_paths(r->files);
            view_bytes = 0;
            return 1;
        case V_COPYAS:
        case V_MOVEAS:
            if (!need_folder(r->to, "destination"))
            {
                return 0;
            }                                           /* fall through */
        case V_DUPLICATE:
            return need_files(r) ? as(r, v) : 0;
        case V_CHECKFIT:
            if (!need_files(r) || !need_folder(r->to, "destination"))
            {
                return 0;
            }
            check_fit(r);
            return 1;
        case V_GETSIZES:
            get_sizes();
            return 1;
        case V_TRASH:
        case V_DELETE:
            return need_files(r) ? job(v == V_TRASH ? J_TRASH : J_DELETE, r->files, NULL, r) : 0;
        case V_EMPTY:
            trash_empty(r);
            return 0;
        case V_COPY:
        case V_MOVE:
            if (!need_files(r))
            {
                return 0;
            }
            if (*args)                                  /* to a place of its own */
            {
                t = put_in(r, args, 0);
                if (!t)
                {
                    return 0;
                }
                sprintf(dir, "%.138s", *t == '"' ? t + 1 : t);
                free(t);
                dir[strcspn(dir, "\"")] = 0;
                if (!file_is_folder(dir))
                {
                    app_say("The folder for this is not there.");
                    return 0;
                }
                if (dir[strlen(dir) - 1] != '\\')
                {
                    strcat(dir, "\\");
                }
            }
            else
            {
                strcpy(dir, r->to);
            }
            if (!need_folder(dir, "destination"))
            {
                return 0;
            }
            return job(v == V_COPY ? J_COPY : J_MOVE, r->files, dir, r);
        case V_SWAP:
            if (dest())
            {
                sides(dest(), source());
            }
            return 1;
        case V_SOURCE:
        case V_DEST:
            f = front_folder();
            if (f)
            {
                sides(v == V_SOURCE ? f : f == source() ? dest() : source(), v == V_DEST ? f : f == dest() ? source() : dest());
            }
            return 1;
        case V_SAME:
            f = need_source();
            if (f && dest())
            {
                strcpy(p, files_folder(files_of(f)));
                go_to(dest(), p);
            }
            else if (f)
            {
                new_window(files_folder(files_of(f)));
            }
            return 1;
        case V_SORT:
            f = need_source();
            if (f)
            {
                table_sort(files_of(f), !stricmp(args, "size") ? 1 : !stricmp(args, "date") ? 2 : 0, 0);
                ctl_redraw(files_of(f));
            }
            return 1;
        case V_HIDDEN:
            show_hidden = !show_hidden;
            set_setting_number("hidden", show_hidden);
            tick("Hidden files", show_hidden);
            look_again(-1);
            return 1;
        case V_TIDY:
            icons_arrange(&frm_desk);
            return 1;
        case V_SHELL:
        case V_BACKGROUND:
            t = put_in(r, args, v == V_SHELL);
            if (!t)
            {
                return 0;
            }
            if (v == V_SHELL)
            {
                char *b = malloc(strlen(t) + 8);
                if (!*shell())
                {
                    app_say("Choose a shell first, such as MSH.TTP: Actions | Preferences.");
                    ok = 0;
                }
                else if (b)
                {
                    sprintf(b, "-c \001%s\001", t);
                    ok = job_program(shell(), b, t, r);
                }
                free(b);
            }
            else
            {
                n = strcspn(t, " ");
                if (!strchr(t, '\\') || strchr(t, '\\') > t + n)      /* one of ours */
                {
                    sprintf(p, "%sBIN\\%.*s.TTP", home, n > 12 ? 12 : n, t);
                }
                else
                {
                    sprintf(p, "%.*s", n > 126 ? 126 : n, t);
                }
                ok = job_program(p, t + n + (t[n] == ' '), t, r);
            }
            free(t);
            return ok;
        case V_ACTIONS:
            edit_actions();
            return 1;
        case V_BARS:
            edit_bars();
            return 1;
        case V_WHEN:
            edit_when();
            return 1;
        case V_BUTTONS:
            pad_show(!pad_shown());
            set_setting_number("buttons", pad_shown());
            return 1;
        case V_DOCK:
            dock_show(!dock_shown());
            set_setting_number("dock", dock_shown());
            return 1;
        case V_COLOURS:
            edit_colours();
            return 1;
        case V_DOCKED:
            edit_dock();
            return 1;
        case V_PREFS:
            prefs_edit();
            return 1;
        case V_SAVE:
            layout_save();
            return 1;
        case V_TILE:
            win_tile();
            return 1;
        case V_CASCADE:
            win_cascade();
            return 1;
        case V_NEXT:
            win_menu_next(NULL, NULL);
            return 1;
        case V_CLOSE:
            close_front();
            return 1;
        case V_QUIT:
            if (jobs() && !app_yes("Something is still being done. Stop it and quit?"))
            {
                return 0;
            }
            app_quit();
            return 0;
    }
    t = put_in(r, line, 0);                             /* a program */
    if (!t)
    {
        return 0;
    }
    n = *t == '"' ? 0 : strcspn(t, " ");
    if (!n)
    {
        n = strcspn(t + 1, "\"");
        sprintf(p, "%.*s", n > 126 ? 126 : n, t + 1);
        n += 2;
    }
    else
    {
        sprintf(p, "%.*s", n > 126 ? 126 : n, t);
    }
    s = t + n;
    while (*s == ' ')
    {
        s++;
    }
    ok = start(p, s, *r->from ? r->from : NULL);
    if (!ok)
    {
        char b[200];
        sprintf(b, "\"%.60s\" is not an action, a command or a program that can be started.", p);
        app_say(b);
    }
    free(t);
    return ok;
}

static void run_end(RUN *r)
{
    free(r->does);
    free(r->files);
    free(r);
}

void run_on(RUN *r, int ok)
{
    if (!r)
    {
        return;
    }
    while (ok == 1 && *r->next)
    {
        char line[200];
        int n = strcspn(r->next, "\n");
        sprintf(line, "%.*s", n > 199 ? 199 : n, r->next);
        r->next += n + (r->next[n] != 0);
        ok = step(r, line, 0);
    }
    if (ok != 2)
    {
        run_end(r);
    }
}

void line_do(const char *does, const char *files, const char *from, const char *to, int quiet)
{
    RUN *r = calloc(1, sizeof(RUN));
    FORM *f = source(), *d = dest();
    if (!r || (r->does = copy_of(does)) == NULL)
    {
        free(r);
        app_say("There is not enough memory for this.");
        return;
    }
    r->next = r->does;
    r->files = files ? copy_of(files) : chosen();
    r->quiet = quiet;
    if (from || f)
    {
        strcpy(r->from, from ? from : files_folder(files_of(f)));
    }
    if (to || d)
    {
        strcpy(r->to, to ? to : files_folder(files_of(d)));
    }
    run_on(r, 1);
}

void what_do(const char *does, const char *files, const char *from, const char *to)
{
    ACTION *a = action_find(does);
    line_do(a ? a->does : does, files, from, to, a ? a->quiet : 0);
}

void action_do(ACTION *a)
{
    line_do(a->does, NULL, NULL, NULL, a->quiet);
}
