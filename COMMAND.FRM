; SpIDE form
form command "What to do" dialog 304 268 modal
label l1 16 10 272 16 "A command, an action, or a program"
label l0 16 28 272 16 "and what it gets:"
edit line 16 50 272 16 "" max=62
label l5 16 80 272 16 "To put in:"
label l2 16 102 80 16 "Command:"
combo verbs 100 102 188 16 "" change=on_cmd_verb click=on_cmd_verb
label l3 16 126 80 16 "Action:"
combo acts 100 126 188 16 "" change=on_cmd_act click=on_cmd_act
label l4 16 150 80 16 "Files:"
combo codes 100 150 188 16 "{f}  chosen file\n{F}  all chosen files\n{o}  its name only\n{O}  all names\n{n}  name, no ending\n{s}  source folder\n{d}  dest. folder\n{ask Question:}  a text" change=on_cmd_code click=on_cmd_code
button prog 100 176 188 16 "Program..." click=on_cmd_program
button ok 48 236 96 16 "OK" default close
button cancel 160 236 96 16 "Cancel" cancel
