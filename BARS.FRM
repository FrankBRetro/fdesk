; SpIDE form
form bars "The bars" dialog 304 328 modal
radio tools 16 10 272 16 "Tool bar in the windows" click=on_bars_which
radio pad 16 30 272 16 "Window with buttons" click=on_bars_which
label l1 16 54 128 16 "Actions:"
label l2 160 54 128 16 "In this bar:"
list all 16 72 128 144 "" click=on_bars_add
list has 160 72 128 144 "" click=on_bars_remove
button add 16 226 64 16 "Add >" click=on_bars_add
button gap 88 226 56 16 "Gap >" click=on_bars_gap
button remove 160 226 128 16 "< Remove" click=on_bars_remove
button up 160 250 60 16 "Up" click=on_bars_up
button down 228 250 60 16 "Down" click=on_bars_down
label l3 16 276 200 16 "Buttons beside each other:"
spin across 232 276 56 16 "1 8 1"
button ok 48 304 96 16 "OK" default close
button cancel 160 304 96 16 "Cancel" cancel
