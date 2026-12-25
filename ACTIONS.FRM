; SpIDE form
form actions "Actions" dialog 304 304 modal
label l1 16 10 272 16 "What FDesk can do. Change it all:"
table list 16 32 272 176 "Name:18\nKey:9\nWhat for:40" click=on_actions_edit
button new 16 220 80 16 "New..." click=on_actions_new
button edit 112 220 80 16 "Change..." default click=on_actions_edit
button copy 208 220 80 16 "Copy" click=on_actions_copy
button remove 16 246 80 16 "Remove" click=on_actions_remove
button bars 112 246 80 16 "Bars..." click=on_actions_bars
button when 208 246 80 16 "Mouse..." click=on_actions_when
button reset 16 272 80 16 "Standard" click=on_actions_reset
button ok 208 272 80 16 "OK" close cancel
