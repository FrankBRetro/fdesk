#!/usr/bin/env python3
"""Draws FDesk's icons: C_NAME.IMG in 16 colours, M_NAME.IMG in black and white. Needs Pillow.   tools/icons.py [sheet.png]
Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)"""
import struct, sys
from PIL import Image, ImageDraw
V = [0, 15, 1, 2, 4, 6, 3, 5, 7, 8, 9, 10, 12, 14, 11, 13]      # the VDI's colours in GEM's standard format
WHITE, BLACK, RED, GREEN, BLUE, CYAN, YELLOW, MAGENTA, GREY, DGREY, DRED, DGREEN, DBLUE, DCYAN, DYELLOW, DMAGENTA = range(16)


def new():
    im = Image.new('P', (32, 32), WHITE)
    return im, ImageDraw.Draw(im)


def pack(im, planes):
    b, wide = b'', (im.width + 7) // 8
    for y in range(im.height):
        for k in range(planes):
            r = [0] * wide
            for x in range(im.width):
                p = im.getpixel((x, y))
                if (V[p] if planes == 4 else p) >> k & 1:
                    r[x >> 3] |= 128 >> (x & 7)
            i = 0
            while i < wide:
                j = i
                if r[i] in (0, 255):
                    while j < wide and r[j] == r[i]:
                        j += 1
                    b += bytes([(128 if r[i] else 0) | (j - i)])
                else:
                    while j < wide and r[j] not in (0, 255):
                        j += 1
                    b += bytes([128, j - i] + r[i:j])
                i = j
    return struct.pack('>8H', 1, 8, planes, 2, 372, 372, im.width, im.height) + b


def mono(im, solid=False):
    o = Image.new('P', im.size, WHITE)
    for y in range(im.height):
        for x in range(im.width):
            p = im.getpixel((x, y))
            o.putpixel((x, y), 1 if (solid and p in (RED, GREEN)) or p in (BLACK, BLUE, DRED, DBLUE, DMAGENTA, DGREEN) or (p in (DGREY, RED, GREEN, DCYAN) and (x + y) & 1) else 0)
    return o


def paper(d):
    d.polygon([(5, 2), (20, 2), (26, 8), (26, 29), (5, 29)], fill=WHITE, outline=BLACK)
    d.line((6, 28, 25, 28), fill=GREY)
    d.line((25, 9, 25, 28), fill=GREY)
    d.polygon([(20, 2), (20, 8), (26, 8)], fill=GREY, outline=BLACK)


pics = {}
im, d = new()                                   # a floppy disk
d.rectangle((3, 3, 28, 28), fill=BLUE, outline=BLACK)
d.line((4, 4, 27, 4), fill=CYAN)
d.line((4, 4, 4, 27), fill=CYAN)
d.rectangle((8, 3, 22, 12), fill=GREY, outline=BLACK)
d.rectangle((17, 5, 19, 10), fill=BLUE, outline=BLACK)
d.rectangle((7, 16, 24, 28), fill=WHITE, outline=BLACK)
for y in (19, 22, 25):
    d.line((10, y, 21, y), fill=DGREY)
pics['FLOPPY'] = im
im, d = new()                                   # a hard disk
d.polygon([(6, 8), (25, 8), (29, 16), (2, 16)], fill=GREY, outline=BLACK)
d.line((7, 9, 24, 9), fill=WHITE)
d.rectangle((2, 16, 29, 25), fill=GREY, outline=BLACK)
d.line((3, 17, 28, 17), fill=WHITE)
d.line((3, 24, 28, 24), fill=DGREY)
d.rectangle((5, 20, 18, 21), fill=DGREY)
d.rectangle((23, 19, 26, 22), fill=GREEN, outline=BLACK)
pics['HARD'] = im
im, d = new()                                   # text
paper(d)
for y, e in (7, 17), (11, 22), (14, 21), (17, 22), (20, 19), (24, 14):
    d.line((8, y, e, y), fill=DBLUE)
pics['TEXT'] = im
im, d = new()                                   # a picture
d.rectangle((2, 5, 29, 26), fill=DYELLOW, outline=BLACK)
d.rectangle((4, 7, 27, 24), fill=CYAN, outline=BLACK)
d.ellipse((20, 9, 24, 13), fill=YELLOW, outline=YELLOW)
d.polygon([(5, 23), (12, 13), (18, 23)], fill=DGREEN)
d.polygon([(13, 23), (20, 16), (26, 23)], fill=GREEN)
d.line((5, 23, 26, 23), fill=DGREEN)
pics['PICTURE'] = im
im, d = new()                                   # an archive: a parcel
d.polygon([(3, 11), (8, 6), (28, 6), (23, 11)], fill=YELLOW, outline=BLACK)
d.polygon([(23, 11), (28, 6), (28, 22), (23, 27)], fill=DYELLOW, outline=BLACK)
d.rectangle((3, 11, 23, 27), fill=DYELLOW, outline=BLACK)
d.rectangle((11, 11, 15, 27), fill=WHITE, outline=BLACK)
d.polygon([(11, 11), (16, 6), (20, 6), (15, 11)], fill=WHITE, outline=BLACK)
pics['ARCHIVE'] = im
im, d = new()                                   # music
paper(d)
d.rectangle((12, 10, 21, 12), fill=BLACK)
d.line((12, 10, 12, 22), fill=BLACK)
d.line((21, 10, 21, 20), fill=BLACK)
d.ellipse((8, 20, 12, 24), fill=RED, outline=BLACK)
d.ellipse((17, 18, 21, 22), fill=RED, outline=BLACK)
pics['MUSIC'] = im
im, d = new()                                   # source text: brackets
paper(d)
d.line([(13, 12), (9, 17), (13, 22)], fill=DRED, width=2)
d.line([(18, 12), (22, 17), (18, 22)], fill=DRED, width=2)
pics['SOURCE'] = im

# ---- the programs in the dock ----
im, d = new()                                   # EdWord
d.rectangle((4, 2, 23, 29), fill=WHITE, outline=BLACK)
d.line([(7, 13), (11, 4), (15, 13)], fill=BLUE, width=2)
d.line((8, 10, 14, 10), fill=BLUE)
for y in (17, 20, 23, 26):
    d.line((7, y, 20, y), fill=DGREY)
d.polygon([(28, 6), (30, 9), (20, 21), (17, 22), (18, 19)], fill=YELLOW, outline=BLACK)
pics['EDWOR'] = im
im, d = new()                                   # EdCounts
d.rectangle((3, 3, 28, 28), fill=WHITE, outline=BLACK)
for x, h, c in (6, 8, RED), (12, 14, GREEN), (18, 10, BLUE), (24, 19, YELLOW):
    d.rectangle((x, 26 - h, x + 3, 26), fill=c, outline=BLACK)
d.line((3, 27, 28, 27), fill=BLACK)
pics['EDCOU'] = im
im, d = new()                                   # FArchive
d.rectangle((4, 3, 27, 29), fill=DYELLOW, outline=BLACK)
for y in (3, 12, 21):
    d.rectangle((4, y, 27, y + 8), fill=YELLOW, outline=BLACK)
    d.rectangle((12, y + 3, 19, y + 5), fill=GREY, outline=BLACK)
pics['FARCH'] = im
im, d = new()                                   # Fbench
d.ellipse((2, 4, 29, 31), fill=WHITE, outline=BLACK)
d.rectangle((0, 23, 31, 31), fill=WHITE)
d.line((3, 22, 28, 22), fill=BLACK)
d.arc((5, 7, 26, 28), 300, 360, fill=RED, width=3)
d.arc((5, 7, 26, 28), 180, 300, fill=GREEN, width=3)
d.line((15, 21, 22, 11), fill=BLACK, width=2)
d.ellipse((13, 19, 18, 24), fill=BLACK)
pics['FBENC'] = im
im, d = new()                                   # FCap
d.rectangle((2, 9, 29, 26), fill=DGREY, outline=BLACK)
d.rectangle((10, 5, 21, 9), fill=GREY, outline=BLACK)
d.ellipse((9, 10, 22, 23), fill=WHITE, outline=BLACK)
d.ellipse((12, 13, 19, 20), fill=BLUE, outline=BLACK)
d.rectangle((24, 11, 27, 13), fill=YELLOW, outline=BLACK)
pics['FCAP'] = im
im, d = new()                                   # FPaint
d.ellipse((2, 5, 27, 28), fill=DYELLOW, outline=BLACK)
d.ellipse((16, 18, 21, 23), fill=WHITE, outline=BLACK)
for x, y, c in (6, 12, RED), (11, 7, YELLOW), (18, 8, GREEN), (6, 19, BLUE):
    d.ellipse((x, y, x + 4, y + 4), fill=c, outline=BLACK)
d.line((30, 2, 20, 16), fill=BLACK, width=2)
pics['FPAIN'] = im
im, d = new()                                   # FView
d.polygon([(1, 16), (9, 8), (16, 6), (23, 8), (30, 16), (23, 24), (16, 26), (9, 24)], fill=WHITE, outline=BLACK)
d.ellipse((9, 9, 22, 23), fill=CYAN, outline=BLACK)
d.ellipse((13, 13, 18, 19), fill=BLACK)
d.rectangle((14, 13, 15, 14), fill=WHITE)
pics['FVIEW'] = im
im, d = new()                                   # MShell
d.rectangle((1, 3, 30, 25), fill=GREY, outline=BLACK)
d.rectangle((4, 6, 27, 22), fill=BLACK)
d.line([(7, 9), (11, 13), (7, 17)], fill=GREEN, width=2)
d.line((13, 18, 20, 18), fill=GREEN, width=2)
d.rectangle((9, 26, 22, 28), fill=DGREY, outline=BLACK)
pics['MSHEL'] = im
im, d = new()                                   # SpIDE
for a, b in ((4, 6), (12, 14)), ((1, 14), (12, 16)), ((2, 25), (12, 19)), ((8, 30), (13, 21)):
    d.line([a, b], fill=BLACK, width=2)
    d.line([(31 - a[0], a[1]), (31 - b[0], b[1])], fill=BLACK, width=2)
d.ellipse((9, 13, 22, 28), fill=RED, outline=BLACK)
d.ellipse((11, 6, 20, 15), fill=BLACK)
d.point([(14, 10), (17, 10)], fill=WHITE)
d.line((15, 0, 15, 6), fill=DGREY)
pics['SPIDE'] = im
im, d = new()                                   # STopus
d.rectangle((1, 4, 30, 27), fill=GREY, outline=BLACK)
for x, c in (3, BLUE), (17, BLUE):
    d.rectangle((x, 6, x + 11, 19), fill=WHITE, outline=BLACK)
    d.rectangle((x, 6, x + 11, 8), fill=c, outline=BLACK)
    for y in (11, 13, 15, 17):
        d.line((x + 2, y, x + 8, y), fill=DGREY)
for x in range(3, 28, 5):
    d.rectangle((x, 21, x + 4, 25), fill=YELLOW if x % 2 else CYAN, outline=BLACK)
pics['STOPU'] = im
im, d = new()                                   # TaskMan
d.rectangle((2, 3, 29, 27), fill=BLACK, outline=BLACK)
for y in range(7, 27, 4):
    d.line((3, y, 28, y), fill=DGREEN)
d.line([(3, 22), (8, 19), (11, 21), (15, 9), (18, 14), (22, 12), (25, 18), (28, 6)], fill=GREEN, width=2)
pics['TASKM'] = im
im, d = new()                                   # YCopy
for x, y, c in (2, 2, DGREY), (11, 11, BLUE):
    d.rectangle((x, y, x + 18, y + 18), fill=c, outline=BLACK)
    d.rectangle((x + 5, y, x + 13, y + 6), fill=GREY, outline=BLACK)
    d.rectangle((x + 3, y + 10, x + 15, y + 18), fill=WHITE, outline=BLACK)
pics['YCOPY'] = im
im, d = new()                                   # TeXT
d.rectangle((4, 2, 27, 29), fill=WHITE, outline=BLACK)
d.rectangle((8, 6, 23, 9), fill=RED)
d.rectangle((14, 6, 17, 25), fill=RED)
pics['ETEXT'] = im
im, d = new(); paper(d)                         # FSheet: cells
for y in range(11, 28, 4):
    d.line((6, y, 25, y), fill=DGREY)
for x in (11, 18):
    d.line((x, 8, x, 28), fill=DGREY)
d.rectangle((12, 12, 17, 14), fill=GREEN); d.rectangle((19, 20, 24, 22), fill=YELLOW)
pics['FSHEE'] = im
im, d = new()                                   # FCal: a calendar
d.rectangle((4, 5, 27, 28), fill=WHITE, outline=BLACK); d.rectangle((4, 5, 27, 11), fill=RED, outline=BLACK)
for x in (9, 22):
    d.rectangle((x, 2, x + 1, 7), fill=BLACK)
for y in (15, 20, 25):
    for x in (8, 13, 18, 23):
        d.rectangle((x, y, x + 1, y + 1), fill=BLUE if (x, y) == (18, 20) else DGREY)
d.rectangle((16, 18, 21, 23), outline=RED)
pics['FCAL'] = im
im, d = new(); paper(d)                         # FDraw: shapes
d.ellipse((8, 7, 17, 16), fill=YELLOW, outline=BLACK); d.rectangle((12, 14, 22, 24), fill=BLUE, outline=BLACK); d.line((8, 26, 23, 11), fill=RED, width=2)
pics['FDRAW'] = im
im, d = new()                                   # FSound: a wave
d.rectangle((2, 5, 29, 26), fill=BLACK, outline=DGREY); d.line((3, 16, 28, 16), fill=DGREEN)
for x, h in enumerate((1, 3, 6, 9, 7, 3, 5, 8, 6, 2, 4, 7, 3)):
    d.line((3 + 2 * x, 16 - h, 3 + 2 * x, 16 + h), fill=GREEN)
pics['FSOUN'] = im
im, d = new()                                   # FContact: a card with somebody
d.rectangle((2, 6, 29, 26), fill=WHITE, outline=BLACK); d.ellipse((6, 9, 13, 16), fill=YELLOW, outline=BLACK); d.pieslice((4, 16, 15, 30), 180, 360, fill=BLUE, outline=BLACK); d.rectangle((3, 24, 28, 25), fill=WHITE)
for y in (11, 15, 19):
    d.line((18, y, 26, y), fill=DGREY)
pics['FCONT'] = im
im, d = new()                                   # Debase: a drum, with a link
for y in (20, 13, 6):
    d.ellipse((3, y, 22, y + 8), fill=CYAN, outline=BLACK); d.rectangle((3, y + 4, 22, y + 6), fill=CYAN); d.line((3, y + 4, 3, y + 8), fill=BLACK); d.line((22, y + 4, 22, y + 8), fill=BLACK)
d.ellipse((3, 6, 22, 14), fill=WHITE, outline=BLACK); d.line((22, 17, 28, 17, 28, 25, 22, 25), fill=RED, width=2)
pics['DEBAS'] = im
im, d = new()                                   # Backer: a disk in a safe
d.rectangle((2, 3, 29, 27), fill=GREY, outline=BLACK); d.rectangle((5, 6, 26, 24), fill=WHITE, outline=BLACK); d.rectangle((9, 9, 20, 21), fill=BLUE, outline=BLACK); d.rectangle((12, 15, 17, 21), fill=WHITE, outline=BLACK); d.rectangle((12, 9, 17, 12), fill=GREY, outline=BLACK)
d.rectangle((23, 13, 24, 17), fill=RED); d.rectangle((5, 28, 8, 29), fill=BLACK); d.rectangle((23, 28, 26, 29), fill=BLACK)
pics['BACKE'] = im
im, d = new()                                   # FDiff: two pages
for x, c in ((2, RED), (17, GREEN)):
    d.rectangle((x, 4, x + 12, 27), fill=WHITE, outline=BLACK)
    for y in (8, 12, 20, 24):
        d.line((x + 2, y, x + 10, y), fill=DGREY)
    d.rectangle((x + 1, 14, x + 11, 17), fill=c)
pics['FDIFF'] = im
im, d = new()                                   # FFract: the set itself
d.rectangle((1, 3, 30, 28), fill=DBLUE, outline=BLACK)
for y in range(4, 28):
    for x in range(2, 30):
        z, c, n = 0j, complex((x - 20) / 11.5, (y - 15.5) / 10.0), 0
        while abs(z) < 2 and n < 24:
            z, n = z * z + c, n + 1
        im.putpixel((x, y), BLACK if n == 24 else (DBLUE, DBLUE, BLUE, BLUE, CYAN, GREEN, YELLOW, RED)[min(n, 7)])
pics['FFRAC'] = im

# ---- what the actions show: 20 x 18, for tool bars ----
small = {}


def tiny():
    im = Image.new('P', (20, 18), WHITE)
    return im, ImageDraw.Draw(im)


def page(d, x, y, w=9, h=12):
    d.rectangle((x, y, x + w, y + h), fill=WHITE, outline=BLACK)
    for k in range(y + 3, y + h - 1, 2):
        d.line((x + 2, k, x + w - 2, k), fill=GREY)


def folder(d, x, y, w=15, h=10):
    d.rectangle((x, y, x + 5, y + 3), fill=YELLOW, outline=BLACK)
    d.rectangle((x, y + 2, x + w, y + 2 + h), fill=YELLOW, outline=BLACK)


def arrow(d, x, y, c, way='right'):
    p = {'right': [(0, 2), (4, 2), (4, 0), (8, 4), (4, 8), (4, 6), (0, 6)], 'up': [(2, 8), (2, 4), (0, 4), (4, 0), (8, 4), (6, 4), (6, 8)], 'down': [(2, 0), (2, 4), (0, 4), (4, 8), (8, 4), (6, 4), (6, 0)], 'left': [(8, 2), (4, 2), (4, 0), (0, 4), (4, 8), (4, 6), (8, 6)]}[way]
    d.polygon([(x + a, y + b) for a, b in p], fill=c, outline=BLACK)


def box_(d, x, y, on=True):
    d.rectangle((x, y, x + 6, y + 4), fill=BLUE if on else WHITE, outline=BLACK)


im, d = tiny(); page(d, 1, 1); page(d, 9, 5); small['COPY'] = im
im, d = tiny(); page(d, 1, 3); arrow(d, 10, 5, RED); small['MOVE'] = im
im, d = tiny(); d.rectangle((5, 5, 14, 16), fill=GREY, outline=BLACK); d.rectangle((3, 3, 16, 5), fill=GREY, outline=BLACK); d.rectangle((8, 1, 11, 3), fill=WHITE, outline=BLACK)
for x in (8, 11):
    d.line((x, 7, x, 14), fill=DGREY)
small['TRASH'] = im
im, d = tiny(); d.line((3, 3, 15, 15), fill=RED, width=3); d.line((15, 3, 3, 15), fill=RED, width=3); small['DELETE'] = im
im, d = tiny(); folder(d, 1, 4); d.line((15, 1, 15, 7), fill=RED, width=2); d.line((12, 4, 18, 4), fill=RED, width=2); small['NEWDIR'] = im
im, d = tiny(); d.ellipse((3, 1, 16, 16), fill=BLUE, outline=BLACK); d.rectangle((9, 4, 10, 5), fill=WHITE); d.rectangle((9, 7, 10, 13), fill=WHITE); small['INFO'] = im
im, d = tiny(); d.rectangle((2, 5, 17, 13), fill=WHITE, outline=BLACK); d.line((5, 7, 5, 11), fill=BLACK); d.line((7, 7, 7, 11), fill=BLACK); d.line((10, 7, 14, 7), fill=RED); d.line((12, 7, 12, 11), fill=RED); d.line((9, 3, 9, 15), fill=BLUE); small['RENAME'] = im
im, d = tiny(); page(d, 2, 1, 11, 15); d.ellipse((8, 6, 15, 13), fill=CYAN, outline=BLACK); d.line((14, 12, 18, 16), fill=BLACK, width=2); small['VIEW'] = im
im, d = tiny(); folder(d, 2, 5, 15, 9); arrow(d, 5, 7, GREEN, 'up'); small['UP'] = im
im, d = tiny(); d.rectangle((1, 2, 18, 8), fill=GREY, outline=BLACK); d.rectangle((14, 4, 15, 5), fill=GREEN); d.line((4, 5, 10, 5), fill=BLACK); d.rectangle((1, 10, 18, 16), fill=GREY, outline=BLACK); d.rectangle((14, 12, 15, 13), fill=GREEN); d.line((4, 13, 10, 13), fill=BLACK); small['DISKS'] = im
im, d = tiny()
for y in (3, 7, 11, 15):
    d.rectangle((2, y - 1, 3, y), fill=BLUE); d.line((6, y, 17, y), fill=BLACK)
small['LIST'] = im
im, d = tiny()
for x in (2, 11):
    for y in (1, 10):
        d.rectangle((x, y, x + 6, y + 4), fill=YELLOW, outline=BLACK); d.line((x, y + 6, x + 6, y + 6), fill=BLACK)
small['ICONS'] = im
im, d = tiny()
for y in (1, 7, 13):
    box_(d, 2, y); d.line((11, y + 2, 17, y + 2), fill=BLACK)
small['ALL'] = im
im, d = tiny()
for y in (1, 7, 13):
    box_(d, 2, y, False); d.line((11, y + 2, 17, y + 2), fill=BLACK)
small['NONE'] = im
im, d = tiny(); arrow(d, 8, 0, GREEN); arrow(d, 2, 9, RED, 'left'); small['SWAP'] = im
im, d = tiny(); d.arc((3, 2, 16, 15), 30, 330, fill=BLUE, width=2); d.polygon([(12, 5), (18, 5), (18, 0)], fill=BLUE); small['AGAIN'] = im
im, d = tiny(); d.rectangle((2, 6, 17, 16), fill=DYELLOW, outline=BLACK); d.rectangle((8, 6, 11, 16), fill=WHITE, outline=BLACK); arrow(d, 5, 0, GREEN, 'down'); small['PACK'] = im
im, d = tiny(); d.rectangle((2, 6, 17, 16), fill=DYELLOW, outline=BLACK); d.rectangle((8, 6, 11, 16), fill=WHITE, outline=BLACK); arrow(d, 5, 0, RED, 'up'); small['UNPACK'] = im
im, d = tiny(); d.rectangle((1, 2, 18, 15), fill=BLACK, outline=BLACK); d.line([(4, 5), (7, 8), (4, 11)], fill=WHITE); d.line((9, 11, 14, 11), fill=WHITE); small['SHELL'] = im
im, d = tiny(); d.rectangle((2, 2, 17, 15), fill=WHITE, outline=BLACK); d.rectangle((2, 2, 17, 5), fill=BLUE, outline=BLACK); d.line((5, 9, 14, 9), fill=BLACK); d.line((5, 12, 11, 12), fill=BLACK); small['RUN'] = im
im, d = tiny(); d.ellipse((4, 3, 15, 14), fill=GREY, outline=BLACK)
for q in ((9, 0, 10, 17), (1, 8, 18, 9)):
    d.rectangle(q, fill=GREY, outline=BLACK)
d.ellipse((5, 4, 14, 13), fill=GREY); d.ellipse((7, 6, 12, 11), fill=WHITE, outline=BLACK); small['PREFS'] = im
im, d = tiny(); page(d, 5, 0, 9, 7); d.rectangle((2, 7, 17, 13), fill=GREY, outline=BLACK); d.rectangle((5, 11, 14, 16), fill=WHITE, outline=BLACK); d.rectangle((14, 9, 15, 10), fill=GREEN); small['PRINT'] = im
im, d = tiny(); d.ellipse((2, 1, 12, 11), fill=CYAN, outline=BLACK); d.line((11, 10, 17, 16), fill=BLACK, width=3); small['FIND'] = im
im, d = tiny(); d.rectangle((1, 2, 12, 11), fill=WHITE, outline=BLACK); d.rectangle((1, 2, 12, 4), fill=GREY, outline=BLACK); d.rectangle((7, 7, 18, 16), fill=WHITE, outline=BLACK); d.rectangle((7, 7, 18, 9), fill=GREEN, outline=BLACK); small['WINDOW'] = im
im, d = tiny(); d.polygon([(10, 0), (12, 6), (19, 6), (13, 10), (16, 17), (10, 13), (4, 17), (7, 10), (1, 6), (8, 6)], fill=YELLOW, outline=BLACK); small['STAR'] = im

for n, im in small.items():
    open('CA_%s.IMG' % n[:5], 'wb').write(pack(im, 4))
    open('MA_%s.IMG' % n[:5], 'wb').write(pack(mono(im, True), 1))
for n, im in pics.items():
    open('C_%s.IMG' % n, 'wb').write(pack(im, 4))
    open('M_%s.IMG' % n, 'wb').write(pack(mono(im), 1))
if len(sys.argv) > 1:
    pics.update(small)
    P = [(255, 255, 255), (0, 0, 0), (255, 0, 0), (0, 255, 0), (0, 0, 255), (0, 255, 255), (255, 255, 0), (255, 0, 255), (200, 200, 200), (128, 128, 128), (150, 0, 0), (0, 140, 0), (0, 0, 150), (0, 140, 140), (170, 150, 0), (150, 0, 150)]
    s = Image.new('RGB', (36 * len(pics), 72), (120, 170, 170))
    for i, im in enumerate(pics.values()):
        for k, q in enumerate((im, mono(im))):
            c = q.copy(); c.putpalette(sum(map(list, P), [])); s.paste(c.convert('RGB'), (36 * i + 2, 36 * k + 2))
    s.resize((s.width * 4, s.height * 4), 0).save(sys.argv[1])
