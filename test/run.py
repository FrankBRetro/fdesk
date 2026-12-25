#!/usr/bin/env python3
"""Tests for FDesk.   run.py SPASM-FOLDER FDESK.PRG [test names]
Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE)

FDesk runs on the simulated Atari from the spasm project (tests/emu), driven by
scripts: mouse, keys, and what has to be on the screen. Its drive C: is a
folder here. SHOTS=folder keeps the pictures that the scripts take."""
import glob, os, shutil, subprocess, sys, tempfile, unittest

SPASM, PRG = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
WORK = tempfile.mkdtemp(prefix='fdesk')
EMU = os.path.join(WORK, 'emu68')
C_DRIVE, D_DRIVE, TRASH = '44 44', '44 108', '44 306'
LETTER = 'Letters to the bank/First letter about the mortgage.txt'
LIST = 'My very long shopping list for Christmas.txt'


def build(src, prg):                            # a small program for FDesk to start
    d = tempfile.mkdtemp(dir=WORK)
    with open(os.path.join(d, 'P.C'), 'w') as f:
        f.write(src)
    subprocess.run([SPASM + '/bin/spcc', '-quiet', '-L' + SPASM + '/lib', '-o', 'P.S', 'P.C'], cwd=d, check=True)
    subprocess.run([SPASM + '/bin/spasm', '-quiet', '-nosym', '-Ftos', '-o', prg, 'P.S'], cwd=d, check=True)


class FDesk(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(dir=WORK)
        shutil.copy(PRG, os.path.join(self.d, 'FDESK.PRG'))
        shutil.copytree(os.path.join(os.path.dirname(PRG), 'BIN'), os.path.join(self.d, 'BIN'), ignore=shutil.ignore_patterns('*.C', '*.H'))
        self.put('FDESK.INF', 'shell=C:\\MSH.TTP\r\n')
        for n, s in {LETTER: 'Dear Sir,\r\n\tthis is a letter.\r\n', LIST: 'Milk\r\nBread\r\n', 'README.TXT': 'Read me\r\n', 'DATA.BIN': bytes(range(256)) * 4,
                     'GAME.PRG': b'\0' * 900, 'DOCS/A.TXT': 'first', 'DOCS/B.TXT': 'second', '.hidden': 'x', 'CLIPBRD/SCRAP.TXT': 'x'}.items():
            self.put(n, s)

    def path(self, n):
        return os.path.join(self.d, n)

    def put(self, n, s):
        os.makedirs(os.path.dirname(self.path(n)), exist_ok=True)
        with open(self.path(n), 'wb') as f:
            f.write(s if isinstance(s, bytes) else s.encode())

    def get(self, n):
        with open(self.path(n), 'rb') as f:
            return f.read()

    def there(self, *names):
        for n in names:
            self.assertTrue(os.path.exists(self.path(n)), n + ' is missing. There is: ' + ', '.join(sorted(os.listdir(self.d))))

    def gone(self, *names):
        for n in names:
            self.assertFalse(os.path.exists(self.path(n)), n + ' is still there')

    def run_(self, script, multi=True, long_names=True, limit=4000, **env):
        self.put('../s', script)
        e = dict(os.environ, **{k: str(v) for k, v in env.items()})
        if multi:
            e.update(EMU_MULTI='1', EMU_MINT='1')
        if long_names:
            e.update(EMU_LONG='1')
        r = subprocess.run([EMU, '-max', str(limit), '-gem', '../s', 'FDESK.PRG'], cwd=self.d, env=e, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        out = r.stdout.decode('latin-1')
        for p in glob.glob(self.path('*.ppm')):
            if os.environ.get('SHOTS'):
                shutil.copy(p, os.path.join(os.environ['SHOTS'], self._testMethodName + '-' + os.path.basename(p)))
            os.remove(p)
        self.assertEqual(r.returncode, 0, out)
        self.assertNotIn('left open', out)
        return out

    MODES = {}, {'EMU_MONO': 1}, {'EMU_FONT': '8x8', 'EMU_STRIP': 1}, {'EMU_FONT': '10x20'}, {'EMU_LOW': 1}
    OPEN = 'click %s 2\nexpect SOURCE\nclicktext Name\n' % C_DRIVE
    TWO = 'window 0 80 212 430 180 C:\\DOCS\\\r\nwindow 0 80 22 430 188 C:\\\r\n'      # C:\ is in front, so it is the source
    ROW = 114                                   # in that window: the middle of the first line. BIN CLIPBRD DOCS Letters DATA.BIN FDESK.DSK ...

    def two(self, script, **env):
        self.put('FDESK.DSK', self.TWO)
        return self.run_('expect SOURCE\nexpect DEST\n' + script + 'key ^Q\n', **env)

    def test_screens(self):                     # every kind of screen, and every dialog
        for env in self.MODES:
            self.put('FDESK.DSK', 'window 0 %s C:\\\r\n' % ('4 14 300 150' if 'EMU_LOW' in env else '90 40 460 260'))
            self.run_(('expect SOURCE\nexpect Letters to the bank\nabsent .hidden\nshot a.ppm\nkey ^K\nshot b.ppm\nkey ^L\ntype M\nexpect 1/\nkey ^I\nexpect 2026-12-23\nshot c.ppm\nkey Undo\n'
                      'menu %s|Preferences\nexpect Show hidden\nshot d.ppm\nkey Undo\nmenu %s|Actions\nexpect ^O\nshot e.ppm\nclicktext Change...\nexpect one line after\nshot f.ppm\nclicktext Add\nexpect To put in\nshot g.ppm\nkey Undo\nkey Undo\n'
                      'clicktext Bars...\nexpect In this bar\nshot h.ppm\nkey Undo\nclicktext Mouse...\nexpect Drop with Control\nshot i.ppm\nkey Undo\nkey Undo\nmenu FDESK|FDesk...\nexpect MIT licence\nkey Return\nkey ^Q\n').replace('%s', 'Do' if 'EMU_LOW' in env else 'Actions'), **env)

    def test_look_into_files(self):
        self.run_(self.OPEN + 'type M\nkey Return\nexpect Milk\nexpect Bread\nshot a.ppm\nkey ^U\ntype D\ntype D\nkey Return\nexpect files that end in .BIN\nkey Return\nexpect 0000010\nexpect !"#$%\nshot b.ppm\nkey ^U\nkey ^Q\n')

    def test_folders(self):                     # in and out, a new one with a long name, one of the same name
        self.run_(self.OPEN + 'type L\nkey Return\nexpect C:\\Letters to the bank\\\nexpect First letter\nkey Backspace\nexpect FDESK.INF\nkey ^N\ntype Things for the summer\nkey Return\nexpect Things for the summer\n'
                  'key ^N\ntype DOCS\nkey Return\nexpect already\nkey Return\nkey ^N\ntype a\\b\nkey Return\nexpect can\'t have\nkey Return\nkey ^Q\n')
        self.there('Things for the summer')

    def test_disks(self):                       # they are above C:\, and one can go into them
        self.run_(self.OPEN + 'expect 19.5 MB free\nkey Backspace\nexpect 2 disks\nexpect Disks\nabsent README\nshot a.ppm\ntype D\nkey Return\nexpect D:\\\nexpect FDESK.INF\nkey F1\nexpect 2 disks\nkey ^N\nexpect Open a folder first\nkey Return\n'
                  'key ^G\ntype C:\\DOCS\nkey Return\nexpect C:\\DOCS\\\nexpect B.TXT\nkey F7\nexpect 2 disks\nexpect DEST\nkey ^Q\n')
        self.assertRegex(self.get('FDESK.DSK').decode(), r'window 0 \d+ \d+ \d+ \d+ \r\n')          # the list of the disks comes back too
        self.run_('expect 2 disks\nexpect DEST\nkey ^Q\n')

    def test_rename(self):
        self.run_(self.OPEN + 'type R\nkey F2\nexpect README.TXT\nkey Esc\ntype Please read this first.text\nkey Return\nexpect Please read this\ntype D\nkey ^I\nexpect 2 files and 0 folders\nkey Esc\ntype My documents\nkey Return\nexpect My documents\n'
                  'type P\nkey ^I\nkey Esc\ntype DATA.BIN\nkey Return\nexpect There is something of\nkey Return\nkey Undo\nkey ^Q\n')
        self.there('Please read this first.text', 'My documents/A.TXT', 'DATA.BIN', LIST)
        self.gone('README.TXT', 'DOCS')

    def test_eight_and_three(self):             # plain TOS has no long names: they are cut, and we are told what the file is called
        for n in LETTER, LIST, '.hidden':
            os.remove(self.path(n))
        os.rmdir(self.path('Letters to the bank'))
        self.run_(self.OPEN + 'type R\nkey ^I\nkey Esc\ntype Long name here.text\nkey Return\nexpect LONGNAME.TEX\nkey ^Q\n', long_names=False)
        self.assertIn('longname.tex', [n.lower() for n in os.listdir(self.d)])

    def test_cut_clip_paste(self):
        for multi in True, False:
            self.setUp()
            self.run_(self.OPEN + 'type M\nkey ^C\ntype D\nkey Return\nexpect C:\\DOCS\nkey ^V\nidle 4\nexpect My very long\nkey Backspace\ntype R\nkey ^X\ntype D\nkey Return\nkey ^V\nidle 4\nexpect README.TXT\nkey ^V\nexpect Nothing has been cut\nkey Return\nkey ^Q\n', multi=multi)
            self.assertEqual(self.get('DOCS/' + LIST), self.get(LIST))
            self.there('DOCS/README.TXT')
            self.gone('README.TXT')

    def test_source_and_destination(self):      # F3 copies, F4 moves; the sides change when another window comes to the front, with Swap, and with a click on the strip
        self.two('clicktext DATA.BIN\nkey F3\nidle 4\nabsent has ended\nclicktext Letters\nkey F4\nidle 4\nabsent has ended\nabsent Letters to the bank\\\nkey F5\nshot a.ppm\nkey ^A\nexpect D 1/1\nkey F9\nexpect Folders 1  Files 3\nclicktext SOURCE\nkey F6\nshot b.ppm\nexpect Folders 1  Files 3\n')
        self.assertEqual(self.get('DOCS/DATA.BIN'), self.get('DATA.BIN'))
        self.there('DOCS/' + LETTER)
        self.gone('Letters to the bank')
        self.run_('menu Window|Close\nmenu Window|Close\nclick %s 2\nclicktext DATA.BIN\nkey F3\nexpect no destination\nkey Return\nkey ^Q\n' % C_DRIVE)

    def test_both_at_once(self):                # two jobs, and FDesk still answers. The first is stopped
        for i in range(12):
            self.put('MANY/File number %02d.txt' % i, 'x' * 100)
        out = self.two('clicktext MANY\nkey F3\nidle 6\nexpect File number\nexpect Copying to C:\\DOCS\nclicktext SOURCE\ntype D\nkey F3\nidle 6\nexpect DATA.BIN\nshot a.ppm\nkey ^G\nexpect which folder\nkey Undo\nclicktext Stop\nclicktext Stop\nidle 9\nexpect SOURCE\nshot b.ppm\n', EMU_PIPE=1)
        self.assertIn('PKILL', out)
        self.there('DOCS/DATA.BIN')

    def test_quit_while_working(self):
        for i in range(12):
            self.put('MANY/File number %02d.txt' % i, 'x' * 100)
        self.two('clicktext MANY\nkey F3\nidle 6\nexpect File number\nkey ^Q\nexpect still being done\nclicktext No\nidle 400\nabsent File number\n', EMU_PIPE=2)
        self.assertEqual(len(os.listdir(self.path('DOCS/MANY'))), 12)

    def test_replace(self):
        self.put('A.TXT', 'new')
        s = 'clicktext A.TXT\nkey F3\nexpect is there already\n%s\nidle 4\n'
        self.two(s % 'clicktext Skip')
        self.assertEqual(self.get('DOCS/A.TXT'), b'first')
        self.two(s % 'clicktext Replace')
        self.assertEqual(self.get('DOCS/A.TXT'), b'new')

    def test_new_names(self):                   # Copy as, Move as, Duplicate
        self.two('clicktext DATA.BIN\nmenu Folder|Copy as\nkey Esc\ntype Other data.bin\nkey Return\nidle 4\nexpect Other data\nmenu Folder|Duplicate\nkey Esc\ntype DATA2.BIN\nkey Return\nidle 4\nexpect DATA2.BIN\ntype D\nmenu Folder|Move as\nkey Esc\ntype DATA3.BIN\nkey Return\nidle 4\nidle 9\nabsent DATA2.BIN\n')
        self.there('DATA.BIN', 'DOCS/Other data.bin', 'DOCS/DATA3.BIN')
        self.gone('DATA2.BIN')

    def test_into_itself(self):
        self.put('FDESK.DSK', 'window 0 80 212 430 180 C:\\DOCS\\\r\nwindow 0 80 22 430 188 C:\\\r\n')
        self.run_('expect DEST\nclicktext DOCS\nkey F3\nexpect go into itself\nkey Return\nkey ^Q\n')

    def test_trash(self):                       # in, two of one name, a look into it, out again, and empty
        self.run_(self.OPEN + 'type R\nkey Delete\nabsent README\nkey ^N\ntype README.TXT\nkey Return\ntype R\nkey ^T\nshot a.ppm\nclick %s 2\nexpect C:\\TRASH\nexpect README (2).TXT\nshot b.ppm\n'
                  'type R\nkey ^X\nkey Backspace\nexpect DATA.BIN\nkey ^V\nidle 4\nexpect README.TXT\nmenu Edit|Empty\nexpect what is in the trash\nkey Return\nidle 4\nkey ^U\nkey ^U\nclick %s 2\nexpect trash is empty\nkey Return\nkey ^Q\n' % (TRASH, TRASH))
        self.there('README(2.TXT')              # D: has 8.3 names
        self.gone('TRASH')

    def test_delete_for_good(self):
        for multi in True, False:
            self.setUp()
            self.run_(self.OPEN + 'menu Actions|Preferences\nclicktext Keep deleted\nkey Return\ntype D\nkey Delete\nexpect Delete DOCS for good?\n%skey Return\nidle 4\nabsent DOCS\nkey ^Q\n' % ('clicktext No\nexpect DOCS\nkey Delete\n' if multi else ''), multi=multi)
            self.gone('DOCS', 'TRASH')
            self.there('README.TXT', LIST)

    def test_drop(self):                        # onto a folder in the same window, the other window, the background, an icon there, the trash, and buttons
        x, y = 150, self.ROW
        read = y + 7 * 16 + 16                  # README.TXT, in a window that is high enough
        self.put('FDESK.DSK', 'window 0 80 24 430 300 C:\\\r\n')
        read = [i for i in range(20)]
        names = ['BIN', 'CLIPBRD', 'DOCS', 'Letters to the bank', 'DATA.BIN', 'FDESK.DSK', 'FDESK.INF', 'FDESK.PRG', 'GAME.PRG', LIST, 'README.TXT']
        at = lambda n: '%d %d' % (x, y + 16 * names.index(n))
        self.run_('expect SOURCE\ndrag %s %s\nidle 4\nabsent has ended\ndrag %s 40 250\nshot a.ppm\nkey ^Q\n' % (at('README.TXT'), at('DOCS'), at('README.TXT')))
        self.assertEqual(self.get('DOCS/README.TXT'), self.get('README.TXT'))
        self.assertIn(b' C:\\README.TXT\r\n', self.get('FDESK.DSK'))
        self.run_('expect SOURCE\ndrag 40 250 %s\nshot b.ppm\nkey ^Q\n' % TRASH)         # an icon in the trash: the file stays
        self.assertNotIn(b'README', self.get('FDESK.DSK'))
        self.there('README.TXT')
        self.run_('expect SOURCE\ndrag %s %s\nkey ^Q\n' % (at('README.TXT'), TRASH))
        self.gone('README.TXT')
        self.there('TRASH/README.TXT')
        self.run_('expect SOURCE\ndrag %s 580 146\nkey ^Q\n' % at('DATA.BIN'))               # the button "Trash"
        self.there('TRASH/DATA.BIN')

    def test_desktop_icons(self):               # they stay for the next time, follow a new name, and go with the file
        self.run_(self.OPEN + 'type D\nkey ^D\nshot a.ppm\nmenu Window|Close\nabsent SOURCE\nclick 44 172\nkey ^O\nexpect C:\\DOCS\nkey ^U\nkey ^Q\n')
        self.assertIn(b' C:\\DOCS\\\r\n', self.get('FDESK.DSK'))
        self.put('FDESK.DSK', self.get('FDESK.DSK') + b'window 0 80 24 430 300 C:\\\r\n')
        self.run_('expect SOURCE\ntype D\nkey ^I\nkey Esc\ntype Papers\nkey Return\nexpect Papers\nkey ^Q\n')
        self.assertIn(b'icon ', self.get('FDESK.DSK'))
        self.assertIn(b' C:\\Papers\\\r\n', self.get('FDESK.DSK'))
        self.run_('expect SOURCE\ntype P\nkey Delete\nkey ^Q\n')
        self.assertNotIn(b'Papers', self.get('FDESK.DSK'))

    def test_layout_comes_back(self):
        self.put('FDESK.DSK', 'trash 8 312\r\ndrive 200 100 D:\\\r\nicon 300 200 C:\\README.TXT\r\nicon 300 300 C:\\NOT.THERE\r\nwindow 1 40 60 420 240 C:\\DOCS\\\r\nwindow 0 90 120 500 220 C:\\\r\nwindow 0 90 120 500 220 C:\\GONE\\\r\n')
        self.run_('expect C:\\DOCS\nexpect SOURCE\nshot a.ppm\nkey ^Q\n')
        s = self.get('FDESK.DSK').decode()
        for l in 'trash 8 312', 'drive 200 100 D:\\', 'icon 300 200 C:\\README.TXT', 'window 1 40 60 420 240 C:\\DOCS\\', 'window 0 90 120 500 220 C:\\\r':
            self.assertIn(l, s)
        self.assertNotIn('NOT.THERE', s)
        self.assertNotIn('GONE', s)

    def test_big_job_without_processes(self):   # a plain TOS: FDesk does it itself, with its window, and Stop
        for i in range(40):
            self.put('MANY/File number %02d.txt' % i, 'x' * 100)
        self.two('clicktext MANY\nkey F3\nduring expect File number\nduring expect Copying\nduring shot a.ppm\nduring clicktext Stop\n', multi=False)
        self.assertLess(len(os.listdir(self.path('DOCS/MANY'))), 40)
        self.run_('expect DEST\nclicktext MANY\nkey F3\nkey ^Q\n', multi=False)
        self.assertEqual(len(os.listdir(self.path('DOCS/MANY'))), 40)

    def test_programs(self):                    # started with files that have spaces in their names, by the kind of file
        build('#include <stdio.h>\nint main(int c, char **v) { FILE *f = fopen("ARGS.TXT", "w"); int i; for (i = 1; i < c; i++) fprintf(f, "[%s]", v[i]); fclose(f); return 0; }\n', self.path('EDIT.TTP'))
        s = 'menu Actions|Mouse\nclicktext Kind of file\ntype txt\nkey Return\nexpect or a program\ntype C:\\EDIT.TTP {f}\nkey Return\nexpect C:\\EDIT\nkey Undo\n'
        self.run_(self.OPEN + s + 'type M\nkey Return\nexpect SOURCE\nkey ^Q\n', multi=False)
        self.assertEqual(self.get('ARGS.TXT').strip(), b'[C:\\%s]' % LIST.encode())
        self.run_('expect SOURCE\ntype E\nkey Return\nexpect be given\ntype one two\nkey Return\nexpect SOURCE\nkey ^Q\n', multi=False)
        self.assertEqual(self.get('ARGS.TXT').strip(), b'[one][two]')
        out = self.run_('expect SOURCE\ntype G\nkey Return\nkey ^Q\n')
        self.assertIn('SHEL_WRITE 1 1 100 C:\\GAME.PRG', out)

    SHELL = '#include <stdio.h>\nint main(int c, char **v) { int i; for (i = 1; i < c; i++) printf("[%s]\\n", v[i]); return 0; }\n'

    def test_shell(self):                       # its command is one word, however long, with all its quotes; what it prints is shown
        build(self.SHELL, self.path('MSH.TTP'))
        self.put('Two words.zip', 'x')
        self.two('clicktext DATA.BIN\nclicktext Pack\nexpect archive\ntype NEW\nkey Return\nidle 4\nexpect [-c]\nexpect [zip -r C:\\DOCS\\\\"NEW" DATA.BIN]\nshot a.ppm\nkey ^U\ntype T\nkey Return\nidle 4\nexpect [unzip -d C:\\DOCS\\\\ "C:\\Two words.zip"]\nkey ^U\n'
                 'key F10\ntype ls -l\nkey Return\nidle 4\nexpect [ls -l]\nkey ^U\n')
        self.two('key ^A\nclicktext Pack\ntype ALL\nkey Return\nidle 4\nexpect zip -r\nkey ^U\n')

    def test_no_shell(self):
        self.put('FDESK.INF', '')
        self.two('key F10\ntype ls\nkey Return\nexpect Choose a shell first\nkey Return\n')

    def test_own_action(self):                  # a new one with a key, a picture, two lines, in both bars; it is there the next time
        self.two('menu Actions|Actions\nclicktext New...\ntype Greet\nclicktext Press\nexpect Control or Alternate\nkey F5\nexpect Take it from there\nclicktext Yes\nexpect F5\nclicktext Add\ntype Ask Really?\nkey Return\nclicktext Add\nexpect To put in\ntype Say Hello {o}\nkey Return\nexpect Say Hello\nshot a.ppm\nclicktext OK\n'
                 'clicktext Bars...\nclicktext Window with\nshot b.ppm\nclicktext Cancel\nkey Undo\nclicktext DATA.BIN\nkey F5\nexpect Really?\nclicktext Yes\nexpect Hello DATA.BIN\nkey Return\nkey F5\nclicktext No\nabsent Hello\n')
        t = self.get('FDESK.ACT').decode()
        self.assertIn('action Greet\r\n key F5\r\n do Ask Really?\r\n do Say Hello {o}\r\n', t)
        self.assertRegex(t, r'action Swap\r\n icon SWAP\r\n hint')
        self.put('FDESK.ACT', t.replace('buttons Choose all\r\n', 'buttons Greet\r\n').replace('toolbar Disks\r\n', '').replace('action Greet\r\n', 'action Greet\r\n icon C:\\STAR.IMG\r\n').replace('toolbar -\r\n', 'toolbar Greet\r\n', 1))
        shutil.copy(os.path.join(os.path.dirname(PRG), 'CA_STAR.IMG'), self.path('STAR.IMG'))
        self.two('clicktext Greet\nexpect Really?\nclicktext No\nshot c.ppm\nmenu Actions|Greet\nexpect Really?\nclicktext No\n')

    def test_change_an_action(self):            # one of FDesk's own: another key, and it is gone from the menu if it is removed
        self.two('menu Actions|Actions\nclicktext Information\nclicktext Change...\nclicktext Press\nkey F8\nclicktext Yes\nclicktext OK\ntype C\ntype C\ntype C\ntype C\ntype C\nclicktext Remove\nkey Return\nkey Undo\nclicktext DATA.BIN\nkey F8\nexpect 1 KB\nkey Undo\nkey ^I\nabsent Kind:\n')
        self.assertNotIn(b'action Choose like', self.get('FDESK.ACT'))
        self.two('menu Actions|Actions\nclicktext Standard\nkey Return\nkey Undo\nclicktext DATA.BIN\nkey ^I\nexpect Kind:\nkey Undo\n')
        self.assertIn(b'action Choose like', self.get('FDESK.ACT'))

    def test_actions_go_round(self):            # an action that uses itself, and an unknown program
        self.put('FDESK.ACT', 'action A\n key ^A\n do B\naction B\n do A\naction C\n key ^C\n do NOTHERE x\naction Quit\n key ^Q\n do Quit\n')
        self.run_('key ^A\nexpect uses itself\nkey Return\nkey ^C\nexpect not an action\nkey Return\nkey ^Q\n')

    def test_find_and_search(self):             # programs of our own, in the background
        self.two('key ^F\ntype *.TXT\nkey Return\nidle 9\nexpect 6 found\nexpect First letter about\nshot a.ppm\nkey ^U\nclicktext Letters\nclicktext Search\ntype THIS IS\nkey Return\nidle 9\nexpect  2:  this i\nexpect 1 found in 1 files\nkey ^U\n')

    def test_other_programs(self):              # as anybody can run them
        def tool(n, *a, env=None):
            r = subprocess.run([EMU, 'BIN\\%s.TTP' % n] + list(a), cwd=self.d, env=dict(os.environ, EMU_MINT='1', EMU_LONG='1'), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL, timeout=60)
            return r.returncode, r.stdout.decode('latin-1')
        self.put('BIG.BIN', bytes(range(256)) * 10)
        self.assertEqual(tool('SPLIT', '1', 'C:\\DOCS', 'C:\\BIG.BIN')[0], 0)
        self.assertEqual([len(self.get('DOCS/BIG.%03d' % i)) for i in (1, 2, 3)], [1024, 1024, 512])
        self.assertEqual(tool('JOIN', 'C:\\NEW.BIN', 'C:\\DOCS\\BIG.001', 'C:\\DOCS\\BIG.002', 'C:\\DOCS\\BIG.003')[0], 0)
        self.assertEqual(self.get('NEW.BIN'), self.get('BIG.BIN'))
        self.assertIn('there already', tool('JOIN', 'C:\\NEW.BIN', 'C:\\BIG.BIN')[1])
        r, out = tool('LISTING', 'C:\\DOCS')
        self.assertIn('A.TXT', out)
        self.assertIn('5 files, 0 folders', out)
        self.put('TEXT', 'x' * 70000 + 'Needle\n' + 'y\n' * 5 + 'a needle\n')
        self.assertIn('C:\\TEXT 7: a needle', tool('SEARCH', '-c', 'needle', 'C:\\TEXT')[1])
        self.assertIn('2 found', tool('SEARCH', 'needle', 'C:\\TEXT')[1])
        self.assertEqual(tool('PROTECT', '+r', 'C:\\DOCS')[0], 0)
        self.assertIn('belongs to FDesk', tool('FDJOB')[1])

    def test_sizes(self):
        self.two('clicktext Get sizes\nexpect 31\nshot a.ppm\nclicktext DATA.BIN\nmenu Window|Next\nmenu Window|Next\n')
        self.put('FDESK.ACT', 'action Check fit\n key ^F\n do CheckFit\naction Q\n key ^Q\n do Quit\naction Hex\n key ^H\n do HexRead\naction Others\n key ^O\n do Toggle\naction Top\n key ^T\n do Root\n')
        self.two('clicktext DATA.BIN\nkey ^F\nexpect It fits\nkey Return\nkey ^O\nexpect D 4/4\nkey ^O\nexpect F 1/\nkey ^H\nexpect 0000010\nkey ^U\n')

    def test_background(self):                  # a pattern of a picture, a picture, and what is no picture
        shutil.copy(os.path.join(os.path.dirname(PRG), 'C_PICTURE.IMG'), self.path('PIC.IMG'))
        for how in 1, 2, 3:
            self.put('FDESK.INF', 'how=%d\r\nimage=C:\\PIC.IMG\r\npal=1\r\n' % how)
            self.run_('shot %d.ppm\nkey ^Q\n' % how)
        self.put('FDESK.INF', 'how=1\r\nimage=C:\\README.TXT\r\n')
        self.run_('expect can\'t be read\nkey Return\nkey ^Q\n')
        self.run_('key Return\nmenu Actions|Preferences\nclicktext Choose...\nkey Esc\ntype PIC.IMG\nkey Return\nkey Return\nabsent be read\nkey ^Q\n')
        self.assertIn(b'image=C:\\PIC.IMG', self.get('FDESK.INF'))

    def test_hidden_and_sorted(self):
        self.run_(self.OPEN + 'menu View|Hidden\nexpect .hidden\nmenu View|By size\nshot a.ppm\nmenu View|By date\nmenu View|Hidden\nabsent .hidden\nkey F8\ntype *.TXT\nkey Return\nexpect F 2/\nkey ^Q\n')

    def test_disk(self):
        self.run_('click %s\nkey ^I\nexpect Used:  39.1 MB\nexpect Size:  58.6 MB\nshot a.ppm\nkey Return\nkey ^Q\n' % D_DRIVE)

    def test_nothing_chosen(self):              # what does not fit gets an answer, and nothing happens
        self.run_(''.join('%s\nkey Return\n' % s for s in ('key ^O', 'key ^E', 'key ^I', 'key ^N', 'key ^D', 'key ^X', 'key ^C', 'key ^V', 'key ^A', 'key ^T', 'key ^L', 'key ^P', 'menu Edit|Empty')) + 'click %s\nkey ^T\nexpect only be copied\nkey Return\nkey ^Q\n' % C_DRIVE)

    def test_files_change_elsewhere(self):      # another program says so
        self.put('FDESK.DSK', 'window 0 20 60 420 260 C:\\DOCS\\\r\n')
        self.run_('expect A.TXT\nmessage 72 2 0 0 0\nexpect A.TXT\nkey ^R\nkey ^Q\n')

    def test_little_memory(self):
        self.run_(self.OPEN + 'type M\nkey ^E\nexpect Milk\nkey ^U\nkey ^Q\n', EMU_KB=800)

    def test_dock(self):                        # finds the programs in C:\\APPS, shows which are running, starts them, brings them to the front, and takes others
        for n in 'EDWORD', 'FPAINT', 'MSHELL', 'YCOPY':
            self.put('APPS/%s/%s.PRG' % (n, n), 'x')
        self.put('APPS/GFX/OTHER.PRG', 'x')
        x = lambda i: 320 + (i - 1.5) * 43      # four of them, in the middle
        out = self.run_('shot a.ppm\nclick %d 366\n' % x(1) + 'click %d 366\nkey ^Q\n' % x(0), EMU_RUNS='EDWORD,YCOPY')
        self.assertIn('SHEL_WRITE 1 1 100 C:\\APPS\\FPAINT\\FPAINT.PRG', out)
        self.assertIn('TO 50: 21 40', out)       # WM_TOPPED for its window
        self.assertNotIn('EDWORD.PRG', out)
        self.run_(self.OPEN + 'type G\nmenu Actions|Programs in\nexpect MShell\nabsent OTHER\nclicktext Small\nclicktext YCOPY\nclicktext Remove\nabsent YCOPY\nkey Undo\nshot b.ppm\nkey ^Q\n')
        t = self.get('FDESK.ACT').decode()
        self.assertIn('dock C:\\APPS\\EDWORD\\EDWORD.PRG|EdWord|EDWOR\r\n', t)
        self.assertNotIn('YCOPY', t)
        self.put('FDESK.ACT', t + ''.join('dock C:\\APPS\\X%d.PRG|Prog %d|\r\n' % (i, i) for i in range(16)))
        out = self.run_('menu Actions|Dock\nmenu Actions|Dock\nshot c.ppm\nkey ^Q\n')
        self.put('FDESK.INF', 'docksmall=0\r\n')
        out = self.run_('shot d.ppm\nclick 632 366\nclick 632 366\nshot e.ppm\nclick 30 366\nkey Return\nkey ^Q\n')
        self.assertIn('MSHELL.PRG', out)

    def test_colours(self):                     # ours at the start, the system's at the end; one is changed
        out = self.run_('key ^Q\n')
        self.assertIn('COLOUR 2 = 933 133 133', out)
        self.assertEqual(out.count('COLOUR 2'), 2)
        self.assertIn('COLOUR 2 = 1000 0 0', out.split('COLOUR 2 = 933')[1])
        self.run_('menu Actions|Colours\nshot a.ppm\nclicktext Standard\nclicktext While\nkey Return\nkey ^Q\n')
        self.assertIn(b'ownpal=0', self.get('FDESK.INF'))
        self.assertNotIn('COLOUR', self.run_('key ^Q\n'))

    def test_low_resolution(self):
        out = self.run_('shot a.ppm\nclick 40 20 2\nexpect SOURCE\nshot b.ppm\ntype R\nkey ^E\nexpect Read me\nshot c.ppm\nkey ^U\nkey F1\nexpect 2 disks\nmenu Do|Buttons\nexpect Choose all\nshot d.ppm\nkey F2\nexpect Choose files\nshot e.ppm\nkey Return\nkey ^Q\n', EMU_LOW=1)

    def test_scripts(self):                     # what STREX can ask for
        out = self.run_('rexx 0 VERSION\nresult =FDesk\nrexx 10 SOURCE\nrexx 0 ERROR\nresult no such window\nrexx 0 OPEN C:\\\nexpect SOURCE\nrexx 0 SOURCE\nresult =C:\\\nrexx 0 FILES *.TXT\nresult README.TXT\nrexx 0 SELECT D*\nresult =2\nshot a.ppm\nrexx 0 SELECTED\nresult C:\\DATA.BIN\n'
                  'rexx 0 COPY C:\\DATA.BIN TO C:\\DOCS\nrexxuntil 0|JOBS\nrexx 10 COPY C:\\NO.TXT TO C:\\DOCS\nrexx 10 COPY C:\\DATA.BIN\nrexx 0 MOVE C:\\README.TXT TO C:\\DOCS\\\nrexxuntil 0|JOBS\n'
                  'rexx 0 ACTIONS\nresult Unpack LHA\nrexx 10 ACTION Nonsense\nrexx 0 ACTION As icons\nrexx 0 SELECT\nresult =0\nrexx 20 NONSENSE\nrexx 0 DO Choose *.PRG\nrexx 0 SELECTED\nresult GAME.PRG\nrexx 0 SOURCE C:\\DOCS\nexpect A.TXT\nrexx 0 CONTROLS\nresult files files\nrexx 0 QUIT\n', EMU_REXX=1)
        self.there('DOCS/DATA.BIN', 'DATA.BIN', 'DOCS/README.TXT')
        self.gone('README.TXT')


if __name__ == '__main__':
    r = subprocess.run(['cc', '-std=gnu99', '-O2', '-w', '-o', EMU] + glob.glob(os.path.join(SPASM, 'tests', 'emu', '*.c')) + ['-lm'])
    if r.returncode:
        sys.exit('the simulator cannot be built')
    try:
        unittest.main(argv=[sys.argv[0]] + ['FDesk.' + n if not n.startswith('-') else n for n in sys.argv[3:]])
    finally:
        shutil.rmtree(WORK, True)
