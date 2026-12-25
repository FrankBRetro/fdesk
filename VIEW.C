/* Shows what is in a file: text, a picture in GEM's .IMG format, or else the bytes.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDESK.H"
#include <doc.h>
#include <image.h>

#define MARGIN 8
#define LONGEST 120                     /* longer lines go on in the next one */
typedef struct
{
    char  *text;
    long   size;
    long  *line;                        /* where each begins; one more for the end */
    long   n;
    int    bytes, wide;                 /* bytes: not a text. wide: letters */
    IMAGE *picture;
} SEEN;

int view_bytes;
void view_file(const char *path)
{
    doc_open(&frm_view, path);
}

/* two readings: the first counts */
static long find_lines(SEEN *v)
{
    long i, n = 0, at = 0;
    int col = 0;
    v->wide = 1;
    for (i = 0; i < v->size; i++)
    {
        int c = v->text[i];
        if (c == '\n' || c == '\r' || col >= LONGEST)
        {
            if (v->line)
            {
                v->line[n] = at;
            }
            n++;
            if (c == '\r' && i + 1 < v->size && v->text[i+1] == '\n')
            {
                i++;
            }
            if (c != '\n' && c != '\r')
            {
                i--;                                    /* this letter is the first of the next line */
            }
            at = i + 1;
            col = 0;
            continue;
        }
        col = c == '\t' ? (col | 7) + 1 : col + 1;
        if (col > v->wide)
        {
            v->wide = col;
        }
    }
    if (v->line)
    {
        v->line[n] = at;
        v->line[n+1] = v->size;
    }
    return n + 1;
}

static void get_ready(FORM *f, SEEN *v);

/* what a program has printed */
void view_text(const char *name, const char *text, long size)
{
    FORM *f = doc_new(&frm_view);
    SEEN *v = f ? calloc(1, sizeof(SEEN)) : NULL;
    long i, n = 0;
    if (!v || (v->text = malloc(size + 1)) == NULL)
    {
        free(v);
        app_say("There is not enough memory to show what the program has printed.");
        return;
    }
    for (i = 0; i < size; i++)                          /* without the codes of a terminal */
    {
        if (text[i] == 27)
        {
            i += i + 1 < size && text[i+1] == 'Y' ? 3 : i + 1 < size && strchr("bc", text[i+1]) ? 2 : 1;
        }
        else if (text[i] && text[i] != 7)
        {
            v->text[n++] = text[i];
        }
    }
    v->text[n] = 0;
    v->size = n;
    f->data = v;
    get_ready(f, v);
    form_title(f, name);
    form_redraw(f);
}

void on_view_load(FORM *f, CONTROL *c)
{
    const char *path = doc_path(f);
    int n = strlen(path);
    SEEN *v = f->data = calloc(1, sizeof(SEEN));
    (void)c;
    if (!v)
    {
        doc_error(f, "There is not enough memory.");
        return;
    }
    if (!view_bytes && n > 4 && !stricmp(path + n - 4, ".IMG") && (v->picture = image_load(path)) != NULL)
    {
        doc_size(f, image_width(v->picture) + 2 * MARGIN, image_height(v->picture) + 2 * MARGIN);
        return;
    }
    v->text = file_read(path, &v->size);
    if (!v->text)
    {
        doc_error(f, "It cannot be read, or it is too big for the memory.");
        return;
    }
    get_ready(f, v);
}

static void get_ready(FORM *f, SEEN *v)
{
    int high;
    long i;
    v->bytes = view_bytes;
    for (i = 0; i < v->size && i < 2000 && !v->bytes; i++)
    {
        v->bytes = !v->text[i];
    }
    draw_font(FIXED_FONT);
    high = draw_text_height();
    if (v->bytes)
    {
        v->n = (v->size + 15) / 16;
        v->wide = 76;
    }
    else
    {
        v->n = find_lines(v);
        v->line = malloc((v->n + 1) * sizeof(long));
        if (!v->line)
        {
            doc_error(f, "There is not enough memory.");
            return;
        }
        find_lines(v);
    }
    doc_size(f, (long)v->wide * draw_text_width("M") + 2 * MARGIN, v->n * high + 8);
    doc_step(f, draw_text_width("M"), high);
}

static void bytes_line(const SEEN *v, long i, char *b)
{
    static const char hex[] = "0123456789ABCDEF";
    long at = i * 16, k;
    int n = sprintf(b, "%07lX  ", at);
    memset(b + n, ' ', 67);
    b[n + 67] = 0;
    for (k = 0; k < 16 && at + k < v->size; k++)
    {
        int c = v->text[at + k] & 255;
        b[n + k * 3 + (k > 7)] = hex[c >> 4];
        b[n + k * 3 + (k > 7) + 1] = hex[c & 15];
        b[n + 51 + k] = c < 32 || c == 127 ? '.' : c;
    }
}

static void text_line(const SEEN *v, long i, char *b)
{
    const char *p = v->text + v->line[i], *end = v->text + v->line[i+1];
    int n = 0;
    while (p < end && *p != '\n' && *p != '\r' && n < LONGEST + 8)
    {
        if (*p == '\t')
        {
            do
            {
                b[n++] = ' ';
            }
            while (n & 7);
        }
        else
        {
            b[n++] = *p;
        }
        p++;
    }
    b[n] = 0;
}

void on_view_draw(FORM *f, CONTROL *c)
{
    SEEN *v = f->data;
    int x, y, w, h, high;
    long i;
    char b[LONGEST + 20];
    (void)c;
    if (!v)
    {
        return;
    }
    if (v->picture)
    {
        draw_image(MARGIN, MARGIN, v->picture);
        return;
    }
    draw_area(&x, &y, &w, &h);
    draw_font(FIXED_FONT);
    high = draw_text_height();
    for (i = (y - 4) / high; i < v->n && i * high + 4 < y + h; i++)
    {
        if (i < 0)
        {
            continue;
        }
        if (v->bytes)
        {
            bytes_line(v, i, b);
        }
        else
        {
            text_line(v, i, b);
        }
        draw_text(MARGIN, i * high + 4, b);
    }
}

void on_view_close(FORM *f, CONTROL *c)
{
    SEEN *v = f->data;
    (void)c;
    if (v)
    {
        free(v->text);
        free(v->line);
        image_free(v->picture);
        free(v);
        f->data = NULL;
    }
}
