/* What there is to know about a file, a folder or a disk, and another name for it.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <formlow.h>
#include <tos.h>

static void disk(const char *path)
{
    long v[4];
    char b[80], s[24];
    double unit, all, free_;
    CONTROL *c = icon_find(&frm_desk, path);
    int r;
    graf_mouse(BUSYBEE, NULL);
    r = Dfree(v, (*path & 0xdf) - 'A' + 1);
    graf_mouse(ARROW, NULL);
    if (r < 0 || v[1] <= 0)
    {
        app_say("The disk cannot be read.");
        return;
    }
    unit = (double)v[2] * v[3];
    all = v[1] * unit;
    free_ = v[0] * unit;
    sprintf(b, "Disk %.40s", c ? ctl_text(c) : path);
    ctl_set_text(&disk_name, b);
    ctl_set(&disk_bar, (int)((all - free_) * 100 / all));
    sprintf(b, "Used:  %s", in_words(all - free_, s));
    ctl_set_text(&disk_used, b);
    sprintf(b, "Free:  %s", in_words(free_, s));
    ctl_set_text(&disk_free, b);
    sprintf(b, "Size:  %s", in_words(all, s));
    ctl_set_text(&disk_all, b);
    form_modal(&frm_disk);
}

static const char *kind_of(const char *name)
{
    const PICTURE *p = picture_of(name);
    if (file_is_program(name))
    {
        return "Program";
    }
    if (p && p == picture_of("A.TXT"))
    {
        return "Text";
    }
    if (p && p == picture_of("A.IMG"))
    {
        return "Picture";
    }
    if (p && p == picture_of("A.ZIP"))
    {
        return "Archive";
    }
    if (p && p == picture_of("A.MOD"))
    {
        return "Music or sound";
    }
    if (p)
    {
        return "Source text";
    }
    return "File";
}

/* another name. 0: it has not got it, and we have been told why */
static int rename_it(char *path, const char *name)
{
    char p[ROOM];
    int n = file_name(path) - path;
    if (!*name || strcspn(name, "\\/:*?") < strlen(name) || n + strlen(name) > 125)
    {
        app_say("A name can't have \\ / : * or ? in it, and the whole path at most 125 letters.");
        return 0;
    }
    sprintf(p, "%.*s%s", n, path, name);
    file_name_fit(p);
    if (stricmp(p, path) && _file_kind(p))
    {
        app_say("There is something of that name already.");
        return 0;
    }
    if (Frename(0, path, p) < 0)
    {
        app_say("The name could not be changed.");
        return 0;
    }
    gone(path, p);
    strcpy(path, p);
    return 1;
}

void information(const char *path)
{
    char p[ROOM], dir[ROOM], b[80], t[14], s[24];
    FILEINFO *v, *q = NULL;
    int i, n, folder, changed = 0, fits;
    if (is_drive(path))
    {
        disk(path);
        return;
    }
    sprintf(p, "%.139s", path);
    slash_off(p);
    n = file_name(p) - p;
    sprintf(dir, "%.*s*.*", n, p);
    n = folder_read(dir, &v);
    for (i = 0; i < n; i++)
    {
        if (!stricmp(v[i].name, file_name(p)))
        {
            q = &v[i];
        }
    }
    if (!q)
    {
        app_say("It is not there any more.");
        free(v);
        return;
    }
    dir[strlen(dir) - 3] = 0;
    folder = q->folder;
    fits = strlen(q->name) <= 47;
    ctl_set_text(&info_name, q->name);
    ctl_enable(&info_name, fits);
    ctl_set_text(&info_where, dir);
    ctl_set_text(&info_kind, folder ? "Folder" : kind_of(q->name));
    if (folder)
    {
        long files = 0, folders = 0;
        double bytes = 0;
        graf_mouse(BUSYBEE, NULL);
        size_of(p, &files, &folders, &bytes);
        graf_mouse(ARROW, NULL);
        sprintf(b, "%s in %ld file%s and %ld folder%s", in_words(bytes, s), files, files == 1 ? "" : "s", folders, folders == 1 ? "" : "s");
    }
    else
    {
        sprintf(b, q->size < 1000 ? "%ld bytes" : "%ld bytes, %s", q->size, in_words(q->size, s));
    }
    ctl_set_text(&info_size, b);
    sprintf(b, "%s ", file_date(q, t));
    strcat(b, file_time(q, t));
    ctl_set_text(&info_date, b);
    ctl_set(&info_locked, q->attr & 1);
    ctl_enable(&info_locked, !folder);
    while (form_modal(&frm_info))
    {
        if (fits && strcmp(ctl_text(&info_name), q->name))
        {
            if (!rename_it(p, ctl_text(&info_name)))
            {
                continue;
            }
            changed = 1;
        }
        if (!folder && (q->attr & 1) != ctl_value(&info_locked))
        {
            Fattrib(p, 1, (q->attr & 0x26) | ctl_value(&info_locked));
            changed = 1;
        }
        break;
    }
    free(v);
    if (changed)
    {
        look_again((*p & 0xdf) - 'A');
    }
}
