/* The head's data (tools/gnm/convert.py), built into the program. */
    .section .rdata,"dr"
    .balign 16
    .globl lanyHeadData
    .globl lanyHeadEnd
lanyHeadData:
    .incbin "gnmhead.bin"
lanyHeadEnd:
