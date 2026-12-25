/* FDesk - a desktop for the Atari ST and its relatives
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#ifndef FDESK_H
#define FDESK_H
#include "FORMS.H"
#include <easy.h>
#include <task.h>
#include <table.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ROOM 140                        /* a path: 126 letters at most, as everywhere in GEMDOS */

/* ---- DESK.C: the background, and what everybody needs ---- */
extern char home[];                     /* the folder that FDesk is in, with a \ at the end */
extern int  from_desk;                  /* what was chosen last is on the background, not in a window */
char *chosen(void);                     /* the paths of what is chosen, a line for each. free() it. NULL: nothing */
char *one_line(const char **paths, char *path);         /* takes the next path out of such a text; NULL: no more */
int   is_drive(const char *path);       /* C:\ or C: */
int   is_floppy(const char *path);
void  slash_off(char *path);            /* C:\TEXTS\ becomes C:\TEXTS */
int   low_screen(void);                 /* 320 pixels wide */
void  drives(void);                     /* an icon for each drive that is there */
CONTROL *put_out(const char *path, int x, int y);       /* an icon for a file or folder; x < 0: anywhere */
void  gone(const char *path, const char *now);          /* icons of a file that has another name now, or NULL: none */
const char *leaf(const char *path);     /* the last part of a path, without the \ of a folder */

/* ---- ACTIONS.C: what can be done, the keys and bars for it, and doing it ---- */
typedef struct ACTION
{
    char  name[24], icon[64], hint[56], key[24];        /* icon: COPY, one of ours, or a file. key: "^C", "F3 Delete" */
    char *does;                         /* a line for each step */
    short fg, bg, quiet;                /* colours on the button; quiet: what programs print is not shown */
} ACTION;
#define ACTIONS 100
#define ONBAR   40
#define KINDS   40
#define DROPS   4
typedef struct { char what[24], *does; } WHEN;          /* the first DROPS are "Drop", "Drop with Control"...; then *.TXT and the like */
enum { BAR_TOOLS, BAR_PAD, BARS };
extern ACTION *action[ACTIONS];
extern int     nactions;
extern char    bar[BARS][ONBAR][24];    /* names of actions; "-": a gap */
extern int     nbar[BARS], pad_across;
extern WHEN    when[DROPS + KINDS];
extern int     nwhen;
extern const char *const verb[];        /* the commands, up to NULL */
typedef struct RUN                      /* an action that is being done. It goes on when a program that it started has ended */
{
    char *does, *next, *files;          /* files: the paths that were chosen when it began */
    char  from[ROOM], to[ROOM];
    int   quiet;
} RUN;
char   *copy_of(const char *s);
void    actions_load(void);
void    actions_save(void);
void    actions_standard(void);         /* everything as it was delivered */
void    actions_changed(void);          /* menu and bars follow */
ACTION *action_find(const char *name);
void    action_do(ACTION *a);
void    line_do(const char *does, const char *files, const char *from, const char *to, int quiet);        /* files NULL: what is chosen */
void    what_do(const char *does, const char *files, const char *from, const char *to);        /* the same, but it can be the name of an action first of all */
void    run_on(RUN *r, int ok);         /* a job of it has ended */
void    tick(const char *name, int on); /* in the menu */
const PICTURE *icon_in(FORM *f, const char *prefix, const char *name);          /* a hidden icon of a form */
const PICTURE *action_icon(const ACTION *a);            /* NULL: it is a file, or there is none */
void    bar_fill(CONTROL *c);           /* a window's tool bar */
void    pad_show(int on);
int     pad_shown(void);
int     key_pressed(int key, int ks);   /* 1: there was an action for it */
void    key_name(int key, int ks, char *b);
void    m_action(FORM *f, CONTROL *c);
extern char  hint[];                    /* what the button under the mouse is for */
extern FORM *hint_form;                 /* the window that says so, or NULL */
void    hints(void);
int     hover(void);

/* ---- DOCK.C: programs at the bottom of the screen, with a dot for those that are running ---- */
typedef struct { char path[72], name[12], icon[48]; } DOCKED;
#define DOCKS 24
extern DOCKED docked[DOCKS];
extern int    ndocked;
void dock_add(char *line);              /* "PATH|NAME|ICON", as in FDESK.ACT */
int  dock_find(void);                   /* those in C:\APPS that are not there yet. How many */
void dock_show(int on);
int  dock_shown(void);
int  dock_high(void);                   /* pixels, 0 if it is not there */
void dock_look(void);                   /* what is running? */
const char *dock_hint(int x, int y);    /* what is there, or NULL */
void edit_dock(void);

/* ---- EDIT.C: the dialogs for all that ---- */
void edit_actions(void);
void edit_bars(void);
void edit_when(void);
int  when_ask(const char *pattern);     /* what shall be done with such files? 0: Cancel */
void when_put(const char *what, const char *does);

/* ---- FOLDERS.C: the windows ---- */
CONTROL *files_of(FORM *f);             /* the list in a window, or NULL if it is another kind of window */
FORM *front_folder(void);               /* the folder window in front, or NULL */
FORM *source(void);                     /* the window that actions take files from, or NULL... */
FORM *dest(void);                       /* ...and where they put them */
void  sides(FORM *from, FORM *to);      /* these are it now */
FORM *open_folder(const char *path);    /* "": the disks */
FORM *new_window(const char *path);     /* also if there is one already */
void  go_to(FORM *f, const char *path); /* another folder in the same window */
void  look_again(int drive);            /* every window; or those of one drive, 0 is A: */
void  look_there(const char *folder);   /* only those that show it */
void  status(FORM *f);
void  folder_view(FORM *f, int icons);
void  bars_again(void);
int   look_at(const char *folder, const FILEINFO *f, const PICTURE **icon);
const PICTURE *picture_of(const char *name);            /* the icon for a kind of file, or NULL */
extern int show_hidden, show_icons;

/* ---- JOBS.C: copying, moving and deleting, and programs in the background ---- */
enum { J_COPY, J_MOVE, J_TRASH, J_DELETE, J_AS = 8 };          /* + J_AS: to is not a folder but the new path */
extern int use_trash, ask_first;
int   job(int what, const char *paths, const char *to, RUN *r);         /* 0: it was not done; 1: done; 2: it goes on in the background, and then calls run_on(r) */
int   job_as(int move, const char *from, const char *to, RUN *r);
int   job_program(const char *program, const char *args, const char *title, RUN *r);    /* 0: it could not be started; 2 */
void  clock_look(void);                 /* something has begun or ended that has to be looked at now and then */
int   jobs(void);                       /* how many there are */
void  size_of(const char *path, long *files, long *folders, double *bytes);      /* adds to them */
void  trash_look(void);                 /* is it full or empty? */
void  trash_empty(RUN *r);
char *in_words(double bytes, char *buf);                /* "12.3 MB"; buf: 24 letters */

/* ---- OPEN.C: starting programs ---- */
void  open_path(const char *path);
void  start_with(const char *program, const char *paths);       /* paths: a line for each */
int   start(const char *program, const char *args, const char *folder);          /* folder: where it begins, or NULL */
void  view_paths(const char *paths);

/* ---- INFO.C, VIEW.C, LAYOUT.C, DESK.C ---- */
void  information(const char *path);
void  view_file(const char *path);
extern int view_bytes;                  /* 1: as bytes, whatever it is */
void  view_text(const char *title, const char *text, long size);
void  prefs_read(void);
void  prefs_edit(void);
void  edit_colours(void);
const char *shell(void);                /* the program for "Shell ...", or "" */
void  layout_load(void);
void  layout_save(void);
void  put_out_all(const char *paths);
void  port_open(void);                  /* PORT.C: for scripts */
#endif
