; SpIDE form
form action "An action" dialog 304 340 modal
label l1 16 10 48 16 "Name:"
edit name 72 10 168 16 "" max=20
label l3 16 32 48 16 "For:"
edit hint 72 32 216 16 "" max=52
label l2 16 54 48 16 "Key:"
label key 72 54 120 16 ""
button press 200 54 88 16 "Press..." click=on_action_press
label b1 16 80 272 16 "It does this, one line after another:"
list does 16 98 272 80 "" click=on_does_change
button add 16 188 60 16 "Add" click=on_does_add
button change 84 188 68 16 "Change" click=on_does_change
button remove 160 188 68 16 "Remove" click=on_does_remove
button up 236 188 52 16 "Up" click=on_does_up
label l4 16 220 64 16 "Picture:"
combo pic 80 220 96 16 "" change=on_action_icon click=on_action_icon
toolbar show 184 212 40 28 ""
button file 228 220 60 16 "File..." click=on_action_file
label l5 16 246 64 16 "Colours:"
combo fg 80 246 96 16 "White\nBlack\nRed\nGreen\nBlue\nCyan\nYellow\nMagenta\nLight grey\nDark grey\nDark red\nDark green\nDark blue\nDark cyan\nDark yellow\nDk. magenta"
label l6 180 246 16 16 "on"
combo bg 200 246 88 16 "White\nBlack\nRed\nGreen\nBlue\nCyan\nYellow\nMagenta\nLight grey\nDark grey\nDark red\nDark green\nDark blue\nDark cyan\nDark yellow\nDk. magenta"
check quiet 16 274 272 16 "Hide what the commands print"
button ok 48 310 96 16 "OK" default close
button cancel 160 310 96 16 "Cancel" cancel
