; SpIDE form
form prefs "Preferences" dialog 304 352 modal
label l1 16 10 128 16 "New windows show"
radio list 152 10 72 16 "a list"
radio icons 228 10 64 16 "icons"
check hidden 16 32 272 16 "Show hidden files"
check again 16 52 272 16 "Open the same windows again"
check pad 16 72 144 16 "Buttons"
check dock 168 72 120 16 "Dock"
check trash 16 92 272 16 "Keep deleted files in the trash"
check ask 16 112 272 16 "Ask before files go into the trash"
box b3 8 144 288 96 "Background"
label l2 16 160 48 16 "Fill:"
combo color 72 160 104 16 "As usual\nWhite\nBlack\nRed\nGreen\nBlue\nCyan\nYellow\nMagenta\nLight grey\nDark grey\nDark red\nDark green\nDark blue\nDark cyan\nDark yellow\nDk. magenta"
combo dots 184 160 104 16 "Solid\nPattern 6\nPattern 5\nPattern 4\nPattern 3\nPattern 2\nPattern 1"
label l3 16 186 48 16 "Image:"
combo how 72 186 104 16 "None\nRepeated\nCentred\nStretched"
button pick 184 186 104 16 "Choose..." click=on_prefs_pick
check pal 72 212 216 16 "Use the picture's colours"
button colours 16 252 272 16 "Colours while FDesk is in front..." click=on_prefs_colours
label l4 16 284 48 16 "Shell:"
edit shell 72 284 136 16 "" max=60
button find 216 284 72 16 "Choose" click=on_prefs_shell
button ok 48 320 96 16 "OK" default close
button cancel 160 320 96 16 "Cancel" cancel
