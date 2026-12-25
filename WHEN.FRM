; SpIDE form
form when "Mouse and kinds of files" dialog 304 284 modal
label l1 16 10 272 16 "When this happens or is opened:"
table list 16 32 272 176 "When:19\nDo this:60" click=on_when_change
button add 16 220 128 16 "Kind of file..." click=on_when_add
button change 160 220 128 16 "Change..." default click=on_when_change
button remove 16 252 128 16 "Remove" click=on_when_remove
button ok 160 252 128 16 "OK" close cancel
