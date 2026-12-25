# FDesk

A desktop for the Atari ST, STE, TT and Falcon, in the place of the one that comes with TOS or MultiTOS, in the manner of Directory Opus 5: windows with
folders, one of them the source and one the destination, and actions for them that you can change. It is made with SpIDE, from the
[spasm](https://github.com/FrankBRetro/spasm) project, and is an experiment.

**Tested in the simulator of the spasm project so far.** Try it on a disk that you have a copy of.

![FDesk](docs/desktop.png)

- As many folder windows as you like, as lists or icons. The green strip is the **source**, the red one the **destination**: a click on the strip changes them.
  Above `C:\` is the list of all disks.
- A **tool bar** in each window, and a window with **buttons**. What is in them, and what each action does, is up to you.
- A **dock** with programs at the bottom. A dot marks those that are running: a click brings them to the front. At first it has what is in `C:\APPS`.
- Copying, moving, packing and searching go on **beside** your work, under MultiTOS and MiNT: each is a program of its own, with a window and a Stop button.
- **Long file names**, where the system has them. On other disks names become 8.3.
- A background with a colour, a pattern, or a picture (`.IMG`). With 16 colours FDesk brings its own colours, only while it is in front.
- Any resolution from ST low up, and any system font. Everything is drawn through the VDI.

## Use

Start `FDESK.PRG` (any Atari) or `FDESK030.PRG` (68030 and up). The folder `BIN` belongs beside it. To have MultiTOS start it in the place of its own desktop, put
a line like this in `GEM.CNF` (not tried yet):

    shell C:\FDESK\FDESK.PRG

| | |
|---|---|
| double click | opens a disk, folder or file, starts a program |
| drag to a window, folder, disk or program | copies, or opens it with that program |
| ... with Control or Shift held | moves |
| drag to the background | puts an icon there; the file stays where it is |
| drag to the dock | a program gets a place there; other files go to the program under the mouse |
| drag to another program's window | under MultiTOS, if that program knows drag and drop |
| Alternate and a click on the dock | changes what is in it |
| a letter | goes to the next file that starts with it |

The keys are in the menus. In ST low some entries are left out, because TOS has room for only 8000 bytes of screen behind a menu: they are on the buttons.

## Actions

*Actions > Actions* lists them all; each has a name, a key, a picture, colours, and one or more lines that it does. A line is a command of FDesk's own, another
action, or a program with what it gets:

| | |
|---|---|
| `Copy`, `Move`, `Trash`, `Choose`... | FDesk's own commands: the dialog has a list |
| `Shell lha x {f}` | a line for the shell, `C:\APPS\MSHELL\MSH.TTP` unless the preferences say otherwise. What it prints comes in a window |
| `Background SEARCH ...` | a program that runs beside FDesk, from `BIN` or with its whole path |
| `C:\APPS\EDWORD\EDWORD.PRG {F}` | any program |

| | |
|---|---|
| `{f}` `{F}` | the first chosen file, or all of them, with their folder |
| `{o}` `{O}` `{n}` | only its name; the names of all; the name without its ending |
| `{s}` `{d}` | the folders of source and destination |
| `{ask Question:}` | asks for a text |

*Bars* puts actions on the tool bar and the buttons, *Mouse and files* says what a drop or a double click does, for each kind of file.

`BIN` has the tools behind some of them, which work in a shell too: `FINDFILE`, `SEARCH`, `LISTING`, `JOIN`, `SPLIT`, `PROTECT`, and `FDJOB`, which does the copying.

*Theme...* chooses the colours and the look of the buttons, for all programs that were made with SpIDE. The dock knows FSheet, FCal, FDraw, FSound, FContact, Debase, Backer, FDiff and FFract with their own icons.

## Scripts

STREX scripts reach FDesk at `FDESK.1`, under MultiTOS:

| | |
|---|---|
| `OPEN path` | a folder in a window, or a file as with a double click |
| `SOURCE [path]`, `DEST [path]` | tells the folder, or goes to another one |
| `FILES [mask]`, `SELECT mask`, `SELECTED` | what is in the source; chooses there, and tells how many; the paths of those |
| `ACTION name`, `ACTIONS`, `DO line` | does an action; all their names; does a line such as `Shell lha x {f}` |
| `COPY path TO folder`, `MOVE path TO folder`, `TRASH path` | beside FDesk where the system can |
| `JOBS` | how many of those still go on |
| `START program args`, `DOCK` | starts a program; the names in the dock |

and what every program with a port made with SpIDE knows: `GET`, `SET`, `CLICK`, `MENU`, `KEY`, `TYPE`, `FORMS`, `CONTROLS`, `ERROR`, `VERSION`, `QUIT`.

## Settings

Texts beside the program, made when they are needed: `FDESK.INF` the preferences, `FDESK.DSK` where everything is, `FDESK.ACT` the actions, bars and dock.

## Build

    make            FDESK.PRG, FDESK030.PRG and the tools in BIN
    make test       runs the tests in the simulator, on a 68000 and a 68030

This needs the spasm project in `../spasm` (or `make SPASM=folder`), its newest version. `FDESK.PRJ` opens in SpIDE too.

| file | |
|---|---|
| `DESK.C`, `FOLDERS.C`, `DOCK.C` | the background, the folder windows, the dock |
| `ACTIONS.C`, `EDIT.C` | the actions, and the dialogs that change them |
| `JOBS.C`, `BIN/FDJOB.C` | copying, moving, deleting, the trash |
| `OPEN.C`, `VIEW.C`, `INFO.C` | starting programs, looking into files, information |
| `LAYOUT.C` | the settings, the background and the colours |

## Not there yet

Formatting and copying floppy disks, and shutting down.

MIT licence, see [LICENSE](LICENSE).
