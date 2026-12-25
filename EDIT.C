/* The dialogs in which actions, bars, and what the mouse does are changed.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <formlow.h>
#include <toolbar.h>

/* ---- a command line ---- */

static void into_line(const char *s)
{
    char b[80];
    sprintf(b, "%.62s", s);
    ctl_set_text(&command_line, b);
    ctl_focus(&command_line);
}

static void add_to_line(const char *s)
{
    char b[200];
    const char *t = ctl_text(&command_line);
    if (strlen(t) + strlen(s) > 62)
    {
        app_say("The line is full.");
        return;
    }
    sprintf(b, "%s%s", t, s);
    into_line(b);
}

void on_cmd_verb(FORM *f, CONTROL *c)
{
    char b[40];
    (void)f;
    if (ctl_value(c) >= 0)
    {
        into_line(ctl_line(c, b, 40));
    }
}

void on_cmd_act(FORM *f, CONTROL *c)
{
    on_cmd_verb(f, c);
}

void on_cmd_code(FORM *f, CONTROL *c)
{
    char b[60];
    (void)f;
    if (ctl_value(c) >= 0)
    {
        ctl_line(c, b, 60);
        b[strcspn(b, "}") + 1] = 0;
        add_to_line(b);
    }
}

void on_cmd_program(FORM *f, CONTROL *c)
{
    char p[ROOM], b[ROOM + 10];
    (void)f;
    (void)c;
    strcpy(p, home);
    if (file_pick(p, "Which program?", "*.*") && *file_name(p))
    {
        if (!file_is_program(p))
        {
            app_say("This is not a program.");
            return;
        }
        sprintf(b, strchr(p, ' ') ? "\"%s\" {f}" : "%s {f}", p);
        into_line(b);
    }
}

/* the names of all actions, a line for each. free() it */
static char *all_names(void)
{
    char *b = malloc(ACTIONS * 24 + 1), *q = b;
    int i;
    if (!b)
    {
        return NULL;
    }
    *b = 0;
    for (i = 0; i < nactions; i++)
    {
        q += sprintf(q, "%s%s", i ? "\n" : "", action[i]->name);
    }
    return b;
}

static int ask_line(char *line)
{
    char *b = all_names(), v[600];
    int i;
    *v = 0;
    for (i = 0; verb[i]; i++)
    {
        sprintf(v + strlen(v), "%s%s", i ? "\n" : "", verb[i]);
    }
    ctl_set_text(&command_verbs, v);
    ctl_set_text(&command_acts, b ? b : "");
    free(b);
    ctl_set_text(&command_line, line);
    if (!form_modal(&frm_command))
    {
        return 0;
    }
    strcpy(line, ctl_text(&command_line));
    return *line != 0;
}

/* ---- one action ---- */

static char does[600];                  /* its lines, while it is being changed */
static char key_is[24], icon_is[64];
static char icon_file[64];

static void nth_line(int i, char *b)
{
    const char *s = does;
    while (i-- && *s)
    {
        s += strcspn(s, "\n");
        s += *s != 0;
    }
    sprintf(b, "%.*s", (int)strcspn(s, "\n"), s);
}

static int lines(void)
{
    const char *s;
    int n = *does != 0;
    for (s = does; *s; s++)
    {
        n += *s == '\n';
    }
    return n;
}

/* puts a line in the place of line i; NULL: takes it out; i behind the last: a new one */
static void set_line(int i, const char *text)
{
    char b[600], l[80];
    int k, n = lines();
    *b = 0;
    for (k = 0; k < n || k <= i; k++)
    {
        if (k == i && !text)
        {
            continue;
        }
        if (k < n)
        {
            nth_line(k, l);
        }
        sprintf(b + strlen(b), "%s%s", *b ? "\n" : "", k == i ? text : l);
    }
    strcpy(does, b);
    ctl_set_text(&action_does, does);
    k = lines();
    if (k)
    {
        ctl_set(&action_does, i < k ? i : k - 1);
    }
}

void on_does_add(FORM *f, CONTROL *c)
{
    char l[80] = "";
    (void)f;
    (void)c;
    if (lines() == 8)
    {
        app_say("There is room for eight lines. One of them can be another action.");
        return;
    }
    if (ask_line(l))
    {
        set_line(lines(), l);
    }
}

void on_does_change(FORM *f, CONTROL *c)
{
    int i = ctl_value(&action_does);
    char l[80];
    if (i < 0 || !lines())
    {
        on_does_add(f, c);
        return;
    }
    nth_line(i, l);
    if (ask_line(l))
    {
        set_line(i, l);
    }
}

void on_does_remove(FORM *f, CONTROL *c)
{
    int i = ctl_value(&action_does);
    (void)f;
    (void)c;
    if (i >= 0 && lines())
    {
        set_line(i, NULL);
    }
}

void on_does_up(FORM *f, CONTROL *c)
{
    int i = ctl_value(&action_does);
    char a[80], b[80];
    (void)f;
    (void)c;
    if (i > 0)
    {
        nth_line(i - 1, a);
        nth_line(i, b);
        set_line(i, a);
        set_line(i - 1, b);
    }
}

static void show_icon(void)
{
    static const PICTURE *pic[1];
    ACTION a;
    char b[80];
    memset(&a, 0, sizeof a);
    strcpy(a.icon, icon_is);
    pic[0] = action_icon(&a);
    if (pic[0])
    {
        toolbar_set(&action_show, " ", pic);
    }
    else
    {
        sprintf(b, *icon_is ? "=%s" : "-", icon_is);
        toolbar_set(&action_show, b, NULL);
    }
}

void on_action_icon(FORM *f, CONTROL *c)
{
    int i = ctl_value(c);
    char b[24];
    (void)f;
    if (i < 0)
    {
        return;
    }
    ctl_line(c, b, 24);
    strcpy(icon_is, !i ? "" : !strcmp(b, "A file") ? icon_file : b);
    show_icon();
}

void on_action_file(FORM *f, CONTROL *c)
{
    char p[ROOM];
    (void)f;
    (void)c;
    strcpy(p, *icon_file ? icon_file : home);
    if (file_pick(p, "A picture, about 20 x 18 dots", "*.IMG") && *file_name(p) && strlen(p) < 60)
    {
        strcpy(icon_file, p);
        strcpy(icon_is, p);
        ctl_set(&action_pic, frm_pics.n + 1);
        show_icon();
    }
}

static char pressed_[16];
void on_press_key(FORM *f, CONTROL *c)
{
    short x, y, b, k;
    (void)c;
    graf_mkstate(&x, &y, &b, &k);
    key_name(f->keycode, k, pressed_);
    f->keycode = 0;
    if (*pressed_)
    {
        f->result = 3;
        form_close(f);
        f->result = 3;
    }
}

void on_action_press(FORM *f, CONTROL *c)
{
    int r, i;
    ACTION *a = (ACTION *)f->data;
    (void)c;
    *pressed_ = 0;
    r = form_modal(&frm_press);
    if (*pressed_)
    {
        char t[120];
        for (i = 0; i < nactions; i++)
        {
            int n = strlen(pressed_);
            const char *s = action[i]->key;
            if (action[i] != a && !strncmp(s, pressed_, n) && (!s[n] || s[n] == ' '))
            {
                sprintf(t, "This is the key for \"%s\". Take it from there?", action[i]->name);
                if (!app_yes(t))
                {
                    return;
                }
                strcpy(t, s[n] ? s + n + 1 : "");
                strcpy(action[i]->key, t);
            }
        }
        strcpy(key_is, pressed_);
    }
    else if (r == 3)
    {
        *key_is = 0;
    }
    ctl_set_text(&action_key, *key_is ? key_is : "none");
}

/* 0: Cancel. a is as it was then */
static int one_action(ACTION *a)
{
    char icons[300];
    int i, n = 0, other = 1;
    CONTROL *c;
    strcpy(icons, "None");
    for (c = frm_pics.ctl; c < frm_pics.ctl + frm_pics.n; c++)
    {
        char b[12];
        sprintf(b, "%.*s", (int)strcspn(c->text, "\n"), c->text);
        sprintf(icons + strlen(icons), "\n%s", b);
        n++;
        if (!strcmp(b, a->icon))
        {
            other = -n;
        }
    }
    strcat(icons, "\nA file");
    *icon_file = 0;
    if (*a->icon && other > 0)
    {
        strcpy(icon_file, a->icon);
    }
    frm_action.data = a;
    sprintf(does, "%.590s", a->does);
    strcpy(key_is, a->key);
    strcpy(icon_is, a->icon);
    ctl_set_text(&action_name, a->name);
    ctl_set_text(&action_hint, a->hint);
    ctl_set_text(&action_key, *a->key ? a->key : "none");
    ctl_set_text(&action_does, does);
    if (*does)
    {
        ctl_set(&action_does, 0);
    }
    ctl_set_text(&action_pic, icons);
    ctl_set(&action_pic, other < 0 ? -other : *a->icon ? n + 1 : 0);
    ctl_set(&action_fg, a->fg);
    ctl_set(&action_bg, a->bg);
    ctl_set(&action_quiet, a->quiet);
    show_icon();
    for (;;)
    {
        ACTION *same;
        char *s;
        if (!form_modal(&frm_action))
        {
            return 0;
        }
        s = ctl_text(&action_name);
        same = action_find(s);
        if (!*s || *s == '-' || strchr(s, '|') || (same && same != a))
        {
            app_say(same && same != a ? "There is an action of that name already." : "The action needs a name, which can't begin with - or have a | in it.");
            continue;
        }
        break;
    }
    if (strcmp(a->name, ctl_text(&action_name)))        /* the bars know it by its name */
    {
        for (i = 0; i < BARS; i++)
        {
            int k;
            for (k = 0; k < nbar[i]; k++)
            {
                if (!stricmp(bar[i][k], a->name))
                {
                    strcpy(bar[i][k], ctl_text(&action_name));
                }
            }
        }
        for (i = 0; i < nwhen; i++)
        {
            if (!stricmp(when[i].does, a->name))
            {
                free(when[i].does);
                when[i].does = copy_of(ctl_text(&action_name));
            }
        }
    }
    strcpy(a->name, ctl_text(&action_name));
    strcpy(a->hint, ctl_text(&action_hint));
    strcpy(a->key, key_is);
    strcpy(a->icon, icon_is);
    a->fg = ctl_value(&action_fg) < 0 ? 1 : ctl_value(&action_fg);
    a->bg = ctl_value(&action_bg) < 0 ? 8 : ctl_value(&action_bg);
    a->quiet = ctl_value(&action_quiet);
    free(a->does);
    a->does = copy_of(does);
    return 1;
}

/* ---- all actions ---- */

static void fill_actions(int chosen_)
{
    int i;
    char b[120];
    table_clear(&actions_list);
    for (i = 0; i < nactions; i++)
    {
        sprintf(b, "%s\t%s\t%s", action[i]->name, action[i]->key, action[i]->hint);
        table_add(&actions_list, b, 0, i);
    }
    if (chosen_ >= 0 && chosen_ < nactions)
    {
        ctl_set(&actions_list, chosen_);
    }
    ctl_redraw(&actions_list);
}

static int changed;
static void done_it(int i)
{
    changed = 1;
    fill_actions(i);
}

void edit_actions(void)
{
    changed = 0;
    fill_actions(0);
    form_modal(&frm_actions);
    if (changed)
    {
        actions_save();
        actions_changed();
    }
}

static int the_action(void)
{
    int i = ctl_value(&actions_list);
    return i >= 0 && i < nactions ? (int)table_tag(&actions_list, i) : -1;
}

void on_actions_edit(FORM *f, CONTROL *c)
{
    int i = the_action();
    (void)f;
    (void)c;
    if (i >= 0 && one_action(action[i]))
    {
        done_it(i);
    }
}

static void another(const ACTION *like)
{
    ACTION *a = nactions < ACTIONS ? calloc(1, sizeof(ACTION)) : NULL;
    if (!a)
    {
        app_say("There is no room for another action.");
        return;
    }
    a->fg = 1;
    a->bg = 8;
    if (like)
    {
        *a = *like;
        *a->key = 0;
        *a->name = 0;
    }
    a->does = copy_of(like ? like->does : "");
    if (!a->does || !one_action(a))
    {
        free(a->does);
        free(a);
        return;
    }
    action[nactions++] = a;
    done_it(nactions - 1);
}

void on_actions_new(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    another(NULL);
}

void on_actions_copy(FORM *f, CONTROL *c)
{
    int i = the_action();
    (void)f;
    (void)c;
    if (i >= 0)
    {
        another(action[i]);
    }
}

void on_actions_remove(FORM *f, CONTROL *c)
{
    int i = the_action(), k, n;
    char b[80];
    (void)f;
    (void)c;
    if (i < 0)
    {
        return;
    }
    sprintf(b, "Remove the action \"%s\"?", action[i]->name);
    if (!app_yes(b))
    {
        return;
    }
    for (k = 0; k < BARS; k++)
    {
        for (n = 0; n < nbar[k]; )
        {
            if (stricmp(bar[k][n], action[i]->name))
            {
                n++;
                continue;
            }
            nbar[k]--;
            memmove(bar[k][n], bar[k][n+1], (nbar[k] - n) * sizeof bar[k][n]);
        }
    }
    free(action[i]->does);
    free(action[i]);
    nactions--;
    memmove(action + i, action + i + 1, (nactions - i) * sizeof *action);
    done_it(i < nactions ? i : nactions - 1);
}

void on_actions_reset(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (app_yes("All actions, bars and what the mouse does as they were at first? What you have changed will be gone."))
    {
        actions_standard();
        done_it(0);
    }
}

void on_actions_bars(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    edit_bars();
}

void on_actions_when(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    edit_when();
}

/* ---- the bars ---- */

static int which;                       /* the bar that is shown */

static void fill_bar(int chosen_)
{
    char *b = malloc(ONBAR * 24 + 1), *q = b;
    int i;
    if (!b)
    {
        return;
    }
    *b = 0;
    for (i = 0; i < nbar[which]; i++)
    {
        q += sprintf(q, "%s%s", i ? "\n" : "", *bar[which][i] == '-' ? "-------" : bar[which][i]);
    }
    ctl_set_text(&bars_has, b);
    free(b);
    if (nbar[which])
    {
        ctl_set(&bars_has, chosen_ < nbar[which] ? chosen_ : nbar[which] - 1);
    }
}

void on_bars_which(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    which = ctl_value(&bars_pad) ? BAR_PAD : BAR_TOOLS;
    ctl_enable(&bars_across, which == BAR_PAD);
    fill_bar(0);
}

static void put_in_bar(const char *name)
{
    int at = ctl_value(&bars_has) + 1;
    if (nbar[which] == ONBAR)
    {
        app_say("The bar is full.");
        return;
    }
    at = at < 0 || at > nbar[which] ? nbar[which] : at;
    memmove(bar[which][at + 1], bar[which][at], (nbar[which] - at) * sizeof bar[which][at]);
    strcpy(bar[which][at], name);
    nbar[which]++;
    fill_bar(at);
}

void on_bars_add(FORM *f, CONTROL *c)
{
    int i = ctl_value(&bars_all);
    (void)f;
    (void)c;
    if (i >= 0 && i < nactions)
    {
        put_in_bar(action[i]->name);
    }
}

void on_bars_gap(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    put_in_bar("-");
}

void on_bars_remove(FORM *f, CONTROL *c)
{
    int i = ctl_value(&bars_has);
    (void)f;
    (void)c;
    if (i >= 0 && i < nbar[which])
    {
        nbar[which]--;
        memmove(bar[which][i], bar[which][i + 1], (nbar[which] - i) * sizeof bar[which][i]);
        fill_bar(i);
    }
}

static void shift_it(int by)
{
    int i = ctl_value(&bars_has);
    char b[24];
    if (i < 0 || i + by < 0 || i + by >= nbar[which])
    {
        return;
    }
    strcpy(b, bar[which][i]);
    strcpy(bar[which][i], bar[which][i + by]);
    strcpy(bar[which][i + by], b);
    fill_bar(i + by);
}

void on_bars_up(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    shift_it(-1);
}

void on_bars_down(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    shift_it(1);
}

void edit_bars(void)
{
    static char keep[BARS][ONBAR][24];
    int n[BARS];
    char *b = all_names();
    memcpy(keep, bar, sizeof keep);
    memcpy(n, nbar, sizeof n);
    ctl_set_text(&bars_all, b ? b : "");
    free(b);
    ctl_set(&bars_all, 0);
    ctl_set(which == BAR_PAD ? &bars_pad : &bars_tools, 1);
    ctl_set(&bars_across, pad_across);
    on_bars_which(NULL, NULL);
    if (!form_modal(&frm_bars))
    {
        memcpy(bar, keep, sizeof keep);
        memcpy(nbar, n, sizeof n);
        return;
    }
    pad_across = ctl_value(&bars_across);
    actions_save();
    actions_changed();
}

/* ---- the mouse, and kinds of files ---- */

static void fill_when(int chosen_)
{
    char b[260];
    int i;
    table_clear(&when_list);
    for (i = 0; i < nwhen; i++)
    {
        sprintf(b, "%s\t%.200s", when[i].what, when[i].does);
        table_add(&when_list, b, 0, i);
    }
    if (chosen_ >= 0 && chosen_ < nwhen)
    {
        ctl_set(&when_list, chosen_);
    }
    ctl_redraw(&when_list);
}

int when_ask(const char *pattern)
{
    char l[80] = "";
    int i;
    for (i = 0; i < nwhen; i++)
    {
        if (!stricmp(when[i].what, pattern))
        {
            sprintf(l, "%.62s", when[i].does);
        }
    }
    if (!ask_line(l))
    {
        return 0;
    }
    when_put(pattern, l);
    actions_save();
    return 1;
}

static int the_when(void)
{
    int i = ctl_value(&when_list);
    return i >= 0 && i < nwhen ? (int)table_tag(&when_list, i) : -1;
}

void on_when_change(FORM *f, CONTROL *c)
{
    int i = the_when();
    (void)f;
    (void)c;
    if (i >= 0 && when_ask(when[i].what))
    {
        fill_when(i);
    }
}

void on_when_add(FORM *f, CONTROL *c)
{
    char b[24] = "*.", p[24];
    (void)f;
    (void)c;
    if (!app_ask("Names of these files, such as *.TXT:", b, 20) || !*b)
    {
        return;
    }
    sprintf(p, strchr(b, '*') || strchr(b, '?') ? "%s" : *b == '.' ? "*%s" : "*.%s", b);
    if (nwhen == DROPS + KINDS)
    {
        app_say("There is no room for another kind of file.");
        return;
    }
    if (when_ask(p))
    {
        fill_when(nwhen - 1);
    }
}

void on_when_remove(FORM *f, CONTROL *c)
{
    int i = the_when();
    (void)f;
    (void)c;
    if (i < 0)
    {
        return;
    }
    if (i < DROPS)
    {
        app_say("This one stays. It can be changed.");
        return;
    }
    free(when[i].does);
    nwhen--;
    memmove(when + i, when + i + 1, (nwhen - i) * sizeof *when);
    actions_save();
    fill_when(i < nwhen ? i : nwhen - 1);
}

void edit_when(void)
{
    fill_when(0);
    form_modal(&frm_when);
}
