; SpIDE form
form folder "Folder" window 248 112 sizable key=on_folder_key close=on_folder_close front=on_folder_front
canvas strip 0 0 248 18 "" across=stretch draw=strip_draw click=strip_click
toolbar bar 0 18 248 28 "" across=stretch click=on_bar over=on_bar_over drop=on_bar_drop
files files 0 46 248 48 "" bar across=stretch down=stretch click=on_file_open change=on_folder_change drop=on_folder_drop
canvas path 0 94 248 18 "" across=stretch down=bottom draw=path_draw click=path_click
