; SpIDE form
form docked "Programs in the dock" dialog 304 312 modal
table list 16 12 272 144 "Name:9\nProgram:50" click=on_docked_name
button add 16 168 80 16 "Add..." default click=on_docked_add
button find 112 168 80 16 "Find all" click=on_docked_find
button remove 208 168 80 16 "Remove" click=on_docked_remove
button name 16 194 80 16 "Name..." click=on_docked_name
button icon 112 194 80 16 "Picture.." click=on_docked_icon
button up 208 194 36 16 "Up" click=on_docked_up
button down 252 194 36 16 "Dn" click=on_docked_down
label l1 16 222 272 16 "Programs can be dropped there too."
radio large 16 246 128 16 "Large"
radio small 160 246 128 16 "Small"
button ok 112 280 80 16 "OK" close cancel
