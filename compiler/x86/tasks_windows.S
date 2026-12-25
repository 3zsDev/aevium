/* av_write_fd(ptr, len, which): to the standard output (0) or the error output. */
av_write_fd:
    pushl %ebp
    movl %esp, %ebp
    subl $4, %esp
    movl $-11, %eax
    cmpl $0, 16(%ebp)
    je 1f
    movl $-12, %eax
1:  pushl %eax
    call *__imp_GetStdHandle
    pushl $0
    leal -4(%ebp), %ecx
    pushl %ecx
    pushl 12(%ebp)
    pushl 8(%ebp)
    pushl %eax
    call *__imp_WriteFile
    movl %ebp, %esp
    popl %ebp
    ret

/* av_exit(code): ends the whole program, every thread of it. */
av_exit:
    call av_line_flush
    pushl 4(%esp)
    call *__imp_ExitProcess

/* av_os_map(size): zeroed memory from the system (%eax: 0 when there is none). */
av_os_map:
    pushl $4
    pushl $0x3000
    pushl 12(%esp)
    pushl $0
    call *__imp_VirtualAlloc
    ret

av_os_unmap:
    pushl $0x8000
    pushl $0
    pushl 12(%esp)
    call *__imp_VirtualFree
    ret

/* av_tk_ctx_set: %eax = the thread's context block. */
av_tk_ctx_set:
    movl %eax, %fs:0x14
    ret

/* av_tk_thread: what `CreateThread` starts (its one argument: the task). */
av_tk_thread:
    movl 4(%esp), %edx
    call av_tk_enter
    xorl %eax, %eax
    ret $4

/* av_tk_fsetup: a callback from C on a thread the C library made, which has no context block: %eax = the
 * zeroed room made on its stack becomes the block, with its own heap. */
av_tk_fsetup:
    movl %eax, %edx
    movl %eax, %edi
    movl $@ctx_size@, %ecx
    shrl $2, %ecx
    xorl %eax, %eax
    cld
    rep stosl
    movl %edx, %eax
    movl %fs:0x14, %ecx
    movl %ecx, @av_ctx_prev@(%eax)
    movl $av_ctx_main, @av_ctx_tag@(%eax)
    movl %eax, %fs:0x14
    movl %eax, (%eax)
    leal @av_ctx_own_heap@(%eax), %ecx
    movl %ecx, 4(%eax)
    movl %ebp, av_stack_base
    movl %ebp, %ecx
    subl $0x40000, %ecx
    addl $@stack_spare@, %ecx
    movl %ecx, av_stack_limit
    ret

/* av_tk_fend: the end of such a callback: the heap given back, the word back to what it was (0, or a block of
 * another runtime: av_ctx_prev). */
av_tk_fend:
    pushl %eax
    pushl %edx
    cmpl $0, av_tk_me
    je 4f
    call av_tk_fdone
4:  call av_heap_free
    call av_tk_reap
    movl av_ctx_prev, %ecx
    movl %ecx, %fs:0x14
    popl %edx
    popl %eax
    ret

/* av_ml_take: waits until no thread runs as the main task, then marks this one as it. */
av_ml_take:
    pushal
    subl $4, %esp
    movl %edi, %ebp
    testl %ebp, %ebp
    jnz 1f
    cmpl $0, av_ml_wait
    je 1f
    lock incl av_ml_wait
    movl av_ml_gen, %eax
    movl %eax, (%esp)
    movl %esp, %eax
    pushl $1
    pushl $4
    pushl %eax
    pushl $av_ml_gen
    call *__imp_WaitOnAddress
    lock decl av_ml_wait
1:  movl $1, %eax
    lock cmpxchgl %ebp, av_ml_lock
    je 3f
    lock incl av_ml_wait
    movl av_ml_gen, %eax
    movl %eax, (%esp)
    cmpl $1, av_ml_lock
    je 2f
    movl %esp, %eax
    pushl $-1
    pushl $4
    pushl %eax
    pushl $av_ml_gen
    call *__imp_WaitOnAddress
2:  lock decl av_ml_wait
    jmp 1b
3:  addl $4, %esp
    popal
    ret

/* av_ml_give: no thread runs as the main task now; the ones that wait for it are woken (WakeByAddressAll). */
av_ml_give:
    pushal
    movl $1, %eax
    xchgl %eax, av_ml_lock
    lock incl av_ml_gen
    cmpl $0, av_ml_wait
    je 1f
    pushl $av_ml_gen
    call *__imp_WakeByAddressAll
1:  popal
    ret

/* av_ml_fpin: what an `extern` call's wrapper does before C: a callback on a thread C made whose word held a
 * block of another runtime (`av_ctx_prev`) puts it back while C runs, 20(%ecx) its own block (0: none). */
av_ml_fpin:
    pushl %eax
    movl $0, (%ecx)
    movl $0, 20(%ecx)
    movl av_ctx_prev, %eax
    testl %eax, %eax
    jz 2f
    pushl %edx
    movl %fs:0x14, %edx
    movl %edx, 20(%ecx)
    movl %eax, %fs:0x14
    popl %edx
2:  cmpl $0, av_tk_ml
    je 1f
    cmpl $av_ctx_main, av_ctx_self
    jne 1f
    cmpl $0, av_ml_lock
    jne 1f
    movl av_ml_lo, %eax
    movl %eax, 4(%ecx)
    movl $1, (%ecx)
    movl %ebx, 8(%ecx)
    movl %esi, 12(%ecx)
    movl %edi, 16(%ecx)
    leal 8(%esp), %eax
    movl %eax, av_ml_lo
    call av_ml_give
1:  popl %eax
    ret

/* av_ml_fpout: the thread's own block back in its word, then waits to be the main task again when av_ml_fpin
 * let go of it. */
av_ml_fpout:
    pushl %eax
    movl 20(%ecx), %eax
    testl %eax, %eax
    jz 2f
    movl %eax, %fs:0x14
2:  popl %eax
    cmpl $0, (%ecx)
    je 1f
    pushl %edi
    xorl %edi, %edi
    call av_ml_take
    popl %edi
    pushl %eax
    movl 4(%ecx), %eax
    movl %eax, av_ml_lo
    popl %eax
1:  ret

/* av_ml_in: a callback that uses top-level variables runs as the main task (%eax = the block av_tk_fsetup
 * made on a thread C made, 0 on a thread of this program). */
av_ml_in:
    testl %eax, %eax
    jz av_ml_own
    cmpl $0, av_tk_ml
    je av_ml_own
    pushal
    movl %eax, %ebp
    movl %fs:0x18, %edi
    cmpl %edi, av_ml_lock
    je 5f
    call av_ml_take
    movl $av_ctx_main, %esi
    movl @av_stack_base@(%esi), %eax
    movl @av_stack_base@(%ebp), %ecx
    movl %ecx, @av_stack_base@(%esi)
    movl %eax, @av_stack_base@(%ebp)
    movl %eax, av_ml_hi
    movl @av_stack_limit@(%esi), %eax
    movl @av_stack_limit@(%ebp), %ecx
    movl %ecx, @av_stack_limit@(%esi)
    movl %eax, @av_stack_limit@(%ebp)
    movl @av_handler@(%esi), %eax
    movl @av_handler@(%ebp), %ecx
    movl %ecx, @av_handler@(%esi)
    movl %eax, @av_handler@(%ebp)
    movl @av_ctx_prev@(%ebp), %eax
    movl %eax, @av_ctx_prev@(%esi)
    movl %esi, %eax
    call av_tk_ctx_set
    popal
    ret
5:  movl $av_ctx_main, %esi
    movl @av_stack_limit@(%esi), %eax
    movl @av_stack_limit@(%ebp), %ecx
    movl %ecx, @av_stack_limit@(%esi)
    movl %eax, @av_stack_limit@(%ebp)
    movl @av_handler@(%esi), %eax
    movl @av_handler@(%ebp), %ecx
    movl %ecx, @av_handler@(%esi)
    movl %eax, @av_handler@(%ebp)
    movl %esi, %eax
    call av_tk_ctx_set
    popal
    orl $1, %eax
    ret

/* av_ml_own: any callback on a thread of this program: on the main block while no thread runs as the main
 * task, it waits to be it again. %eax = 1 when it did (av_ml_out gives it back), else 0; keeps every other
 * register. */
av_ml_own:
    xorl %eax, %eax
    cmpl $0, av_tk_ml
    je 1f
    pushl %ecx
    cmpl $av_ctx_main, av_ctx_self
    jne 2f
    movl av_ml_lock, %ecx
    testl %ecx, %ecx
    jz 2f
    cmpl %fs:0x18, %ecx
    je 2f
    pushl %edi
    xorl %edi, %edi
    call av_ml_take
    popl %edi
    movl $1, %eax
2:  popl %ecx
1:  ret

/* av_ml_out: undoes av_ml_in / av_ml_own (%ecx = what it gave; the block + 1: nested, the main task is kept). */
av_ml_out:
    testl %ecx, %ecx
    jnz 1f
    ret
1:  cmpl $1, %ecx
    je av_ml_give
    testl $1, %ecx
    jnz 5f
    pushal
    movl $av_ctx_main, %esi
    movl @av_stack_base@(%esi), %eax
    movl @av_stack_base@(%ecx), %edx
    movl %edx, @av_stack_base@(%esi)
    movl %eax, @av_stack_base@(%ecx)
    movl @av_stack_limit@(%esi), %eax
    movl @av_stack_limit@(%ecx), %edx
    movl %edx, @av_stack_limit@(%esi)
    movl %eax, @av_stack_limit@(%ecx)
    movl @av_handler@(%esi), %eax
    movl @av_handler@(%ecx), %edx
    movl %edx, @av_handler@(%esi)
    movl %eax, @av_handler@(%ecx)
    movl $0, @av_ctx_prev@(%esi)
    movl $0, av_ml_hi
    movl %ecx, %eax
    call av_tk_ctx_set
    call av_ml_give
    popal
    ret
5:  pushal
    andl $-2, %ecx
    movl $av_ctx_main, %esi
    movl @av_stack_limit@(%esi), %eax
    movl @av_stack_limit@(%ecx), %edx
    movl %edx, @av_stack_limit@(%esi)
    movl %eax, @av_stack_limit@(%ecx)
    movl @av_handler@(%esi), %eax
    movl @av_handler@(%ecx), %edx
    movl %edx, @av_handler@(%esi)
    movl %eax, @av_handler@(%ecx)
    movl %ecx, %eax
    call av_tk_ctx_set
    popal
    ret
