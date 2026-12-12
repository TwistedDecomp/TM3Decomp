/* SAMP.USA inherits the launcher's stack and arguments. */
.set noreorder
.set noat
.section .text
.globl demoEntry
demoEntry:
    la      $t0, demoBssStart
    la      $t1, demoBssEnd
1:
    sw      $zero, 0($t0)
    addiu   $t0, $t0, 4
    sltu    $at, $t0, $t1
    bnez    $at, 1b
     nop
    lui     $t0, %hi(demoRamSize)
    lw      $t0, %lo(demoRamSize)($t0)
    nop
    la      $t2, demoBssEnd
    sll     $t2, $t2, 3
    srl     $t2, $t2, 3
    lui     $t1, %hi(demoStackSize)
    lw      $t1, %lo(demoStackSize)($t1)
    nop
    lui     $t4, 0x8000
    subu    $t3, $t0, $t1
    subu    $t3, $t3, $t2
    lui     $at, %hi(demoHeapSize)
    sw      $t3, %lo(demoHeapSize)($at)
    or      $t2, $t2, $t4
    lui     $at, %hi(demoHeapBase)
    sw      $t2, %lo(demoHeapBase)($at)
    la      $gp, demoGlobalPointer
    j       demoMain
     nop
.globl demoCompilerInit
demoCompilerInit:
    jr      $ra
     nop

.section .data
demoStackSize: .word 0x8000
demoRamSize:   .word 0x200000
demoHeapBase:  .word 0
demoHeapSize:  .word 0
    .word demoEntry, demoTextSize
    .word demoTextEnd, demoDataSize
    .word demoLargeBssStart, demoLargeBssSize
