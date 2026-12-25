; SpIDE form
form busy "Working" window 304 104 close=on_busy_close frame=title,icon
label what 16 12 272 16 ""
label file 16 32 272 16 ""
progress bar 16 52 272 16 "0 100"
button stop 112 78 80 16 "Stop" click=on_busy_stop
