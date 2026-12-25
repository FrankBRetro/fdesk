; SpIDE form
form colours "FDesk's colours" dialog 304 232 modal
canvas all 16 12 272 64 "" draw=colours_draw click=colours_click
label l1 16 88 48 16 "Red:"
slider r 72 88 176 16 "0 15" change=on_colours_slide
label vr 256 88 32 16 ""
label l2 16 112 48 16 "Green:"
slider g 72 112 176 16 "0 15" change=on_colours_slide
label vg 256 112 32 16 ""
label l3 16 136 48 16 "Blue:"
slider b 72 136 176 16 "0 15" change=on_colours_slide
label vb 256 136 32 16 ""
check use 16 168 272 16 "While FDesk is in front" click=on_colours_use
button ok 16 200 80 16 "OK" default close
button usual 112 200 80 16 "Standard" click=on_colours_usual
button cancel 208 200 80 16 "Cancel" cancel
