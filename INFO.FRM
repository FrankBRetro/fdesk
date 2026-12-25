; SpIDE form
form info "Information" dialog 480 184 modal
label l1 16 16 64 16 "Name:"
edit name 88 16 376 16 "" max=47
label l2 16 40 64 16 "In:"
label where 88 40 376 16 ""
label l3 16 64 64 16 "Kind:"
label kind 88 64 376 16 ""
label l4 16 88 64 16 "Size:"
label size 88 88 376 16 ""
label l5 16 112 64 16 "Changed:"
label date 88 112 176 16 ""
check locked 288 112 176 16 "Read-only"
button ok 136 152 96 16 "OK" default close
button cancel 248 152 96 16 "Cancel" cancel
