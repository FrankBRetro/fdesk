/* JOIN NEW FILE...   makes one file of several, in that order
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "COMMON.H"

int main(int argc, char **argv)
{
    static char buf[32000];
    long out, in, n = 0, all = 0;
    int i;
    if (argc < 3)
    {
        printf("JOIN new file...\n");
        return 1;
    }
    if (Fattrib(argv[1], 0, 0) >= 0)
    {
        wrong("is there already", argv[1]);
        return 1;
    }
    Psignal(15, stop);
    out = Fcreate(argv[1], 0);
    if (out < 0)
    {
        wrong("can't be written", argv[1]);
        return 1;
    }
    for (i = 2; i < argc && !bad && !stopped; i++)
    {
        in = Fopen(argv[i], 0);
        if (in < 0)
        {
            wrong("can't be read", argv[i]);
            break;
        }
        while (!stopped && (n = Fread((int)in, sizeof buf, buf)) > 0)
        {
            if (Fwrite((int)out, n, buf) != n)
            {
                wrong("the disk is full", argv[1]);
                break;
            }
            all += n;
        }
        if (n < 0)
        {
            wrong("can't be read", argv[i]);
        }
        Fclose((int)in);
    }
    Fclose((int)out);
    if (bad || stopped)
    {
        Fdelete(argv[1]);
        return 1;
    }
    printf("%s: %ld bytes from %d files\n", argv[1], all, argc - 2);
    return 0;
}
