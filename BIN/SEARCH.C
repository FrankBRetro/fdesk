/* SEARCH [-c] TEXT PATH...   prints the lines in which the text is, in files and all that is in folders. -c: a and A are not the same
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "COMMON.H"
#define toup(c) ((c) >= 'a' && (c) <= 'z' ? (c) - 32 : (c))
static const char *text;
static int exact, length;
static long found, files;
static char *buf;
#define BLOCK 32768L

static int same(const char *p)
{
    int i;
    for (i = 0; i < length; i++)
    {
        if (exact ? p[i] != text[i] : toup(p[i]) != toup(text[i]))
        {
            return 0;
        }
    }
    return 1;
}

static void look(const char *path, const FILEINFO *info, int deep)
{
    long h, n, have = 0, line = 1, i, at = 0;
    int hit = 0, first = toup(*text), end = 0;
    (void)info;
    (void)deep;
    if (is_folder(path) || (h = Fopen(path, 0)) < 0)
    {
        return;
    }
    files++;
    while (!end && !stopped)
    {
        n = Fread((int)h, BLOCK - have, buf + have);    /* what is left of a line stays at the start */
        end = n <= 0;
        have += n > 0 ? n : 0;
        for (i = at = 0; i < have; i++)
        {
            int c = buf[i];
            if (c == '\n')
            {
                line++;
                at = i + 1;
                hit = 0;
            }
            else if (!hit && toup(c) == first && i + length <= have && same(buf + i))
            {
                long e = i, s = i - at > 40 ? i - 40 : at, k;
                hit = 1;
                found++;
                while (e < have && buf[e] != '\n' && buf[e] != '\r' && e - s < 100)
                {
                    e++;
                }
                printf("%s %ld: ", path, line);
                for (k = s; k < e; k++)
                {
                    putchar((buf[k] & 255) < 32 ? ' ' : buf[k]);
                }
                putchar('\n');
            }
        }
        if (at == 0 && have == BLOCK)                   /* no line at all: not a text. The end could be half of a hit */
        {
            at = have - length;
        }
        have -= at;
        memmove(buf, buf + at, have);
    }
    Fclose((int)h);
}

int main(int argc, char **argv)
{
    int i = 1;
    if (argc > 1 && !strcmp(argv[1], "-c"))
    {
        exact = 1;
        i++;
    }
    if (argc < i + 2 || !*argv[i] || (buf = malloc(BLOCK)) == NULL)
    {
        printf("SEARCH [-c] text path...\n");
        return 1;
    }
    Psignal(15, stop);
    text = argv[i++];
    length = strlen(text);
    for (; i < argc; i++)
    {
        slash_off(argv[i]);
        walk(argv[i], NULL, 0, look);
    }
    printf("\n%ld found in %ld files\n", found, files);
    return bad;
}
