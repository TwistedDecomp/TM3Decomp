demoMain = 0x80043b90;
demoTextEnd = 0x80072b70;
demoGlobalPointer = 0x800a5f34;
demoBssStart = 0x800a6540;
demoLargeBssStart = 0x800a67a8;
demoBssEnd = 0x800f58a8;
demoTextSize = demoTextEnd - demoEntry;
demoDataSize = 0x800a45ec - demoTextEnd;
demoLargeBssSize = demoBssEnd - demoLargeBssStart;
SECTIONS {
    .text 0x80018400 : { *(.text) }
    .data 0x80072b70 : { *(.data) }
}
