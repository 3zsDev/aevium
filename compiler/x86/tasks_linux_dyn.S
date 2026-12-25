/* The C library owns %gs in a dynamic Linux program: the context block's address is a thread-local word. */
/* av_write_fd(ptr, len, which): to the standard output (0) or the error output. */
av_write_fd:
    pushl %ebx
    movl $1, %ebx
    cmpl $0, 16(%esp)
    je 1f
    movl $2, %ebx
1:  movl 8(%esp), %ecx
    movl 12(%esp), %edx
    movl $4, %eax
    int $0x80
    popl %ebx
    ret

/* av_exit(code): `exit` of the C library when it is there, else `exit_group`. */
av_exit:
    call av_line_flush
    movl 4(%esp), %ebx
    movl __imp_exit, %eax
    testl %eax, %eax
    jz 1f
    andl $-16, %esp
    subl $12, %esp
    pushl %ebx
    call *%eax
1:  movl $252, %eax
    int $0x80

/* av_os_map(size): zeroed memory from the system (`mmap2`; %eax: 0 when there is none). */
av_os_map:
    pushl %ebx
    pushl %esi
    pushl %edi
    pushl %ebp
    xorl %ebx, %ebx
    movl 20(%esp), %ecx
    movl $3, %edx
    movl $0x22, %esi
    movl $-1, %edi
    xorl %ebp, %ebp
    movl $192, %eax
    int $0x80
    cmpl $-4096, %eax
    jbe 1f
    xorl %eax, %eax
1:  popl %ebp
    popl %edi
    popl %esi
    popl %ebx
    ret

av_os_unmap:
    pushl %ebx
    movl 8(%esp), %ebx
    movl 12(%esp), %ecx
    movl $91, %eax
    int $0x80
    popl %ebx
    ret

/* av_tk_ctx_set: %eax = the thread's context block. */
av_tk_ctx_set:
    movl %eax, %gs:-4
    ret

/* av_tk_clone(task): starts a thread for the task with `pthread_create` (%eax: 0 when that failed). */
av_tk_clone:
    pushl %ebx
    pushl %esi
    pushl %edi
    movl %esp, %esi
    subl $128, %esp
    andl $-16, %esp
    movl av_tk_create, %edi
    movl av_tk_create+4, %ebx
    testl %edi, %edi
    jnz 3f
    movl $0x72687470, 16(%esp)
    movl $0x5f646165, 20(%esp)
    movl $0x61657263, 24(%esp)
    movl $0x6574, 28(%esp)
    movl $0, (%esp)
    leal 16(%esp), %eax
    movl %eax, 4(%esp)
    call *__imp_dlsym
    movl %eax, %edi
    movl $0x72747461, 24(%esp)
    movl $0x696e695f, 28(%esp)
    movl $0x74, 32(%esp)
    movl $0, (%esp)
    leal 16(%esp), %eax
    movl %eax, 4(%esp)
    call *__imp_dlsym
    movl %eax, %ebx
    testl %edi, %edi
    jz 1f
    testl %ebx, %ebx
    jnz 2f
1:  movl __imp_pthread_create, %edi
    movl __imp_pthread_attr_init, %ebx
2:  movl %ebx, av_tk_create+4
    movl %edi, av_tk_create
3:  leal 48(%esp), %eax
    movl %eax, (%esp)
    call *%ebx
    leal 48(%esp), %eax
    movl %eax, (%esp)
    movl $@stack@, %eax
    addl $0x10000, %eax
    movl %eax, 4(%esp)
    call *__imp_pthread_attr_setstacksize
    leal 96(%esp), %eax
    movl %eax, (%esp)
    leal 48(%esp), %eax
    movl %eax, 4(%esp)
    movl $av_tk_pthread, 8(%esp)
    movl 16(%esi), %eax
    movl %eax, 12(%esp)
    call *%edi
    movl %eax, %ebx
    leal 48(%esp), %eax
    movl %eax, (%esp)
    call *__imp_pthread_attr_destroy
    testl %ebx, %ebx
    jnz 8f
    movl 96(%esp), %eax
    movl %eax, (%esp)
    call *__imp_pthread_detach
    movl $1, %eax
    jmp 9f
8:  xorl %eax, %eax
9:  movl %esi, %esp
    popl %edi
    popl %esi
    popl %ebx
    ret

/* av_tk_pthread: what `pthread_create` starts, with the task as its argument. */
av_tk_pthread:
    pushal
    movl 36(%esp), %edx
    call av_tk_enter
    popal
    xorl %eax, %eax
    ret

/* av_tk_fenter: a callback from C on a thread the C library made, which has no context block of its own: a
 * fresh block is mapped, with its own heap. */
av_tk_fenter:
    movl %gs:-4, %eax
    testl %eax, %eax
    jz 6f
    movl av_stack_base, %ecx
    cmpl %ecx, %ebp
    ja 6f
    movl av_stack_limit, %ecx
    cmpl %ecx, %ebp
    jae 8f
6:  subl $24, %esp
    movl $0, (%esp)
    movl $@ctx_size@, %eax
    addl $4095, %eax
    andl $-4096, %eax
    movl %eax, 4(%esp)
    movl $3, 8(%esp)
    movl $0x22, 12(%esp)
    movl $-1, 16(%esp)
    movl $0, 20(%esp)
    movl %esp, %ebx
    movl $90, %eax
    int $0x80
    addl $24, %esp
    cmpl $-4096, %eax
    jbe 7f
    ud2
7:  movl %eax, (%eax)
    leal @av_ctx_own_heap@(%eax), %ecx
    movl %ecx, 4(%eax)
    call av_tk_ctx_set
    movl %ebp, av_stack_base
    movl %ebp, %ecx
    subl $0x40000, %ecx
    addl $@stack_spare@, %ecx
    movl %ecx, av_stack_limit
    ret
8:  xorl %eax, %eax
    ret

/* av_tk_fleave: the end of such a callback: the heap freed, the block unmapped, the word what it was. */
av_tk_fleave:
    testl %ecx, %ecx
    jnz 1f
    ret
1:  pushl %eax
    pushl %edx
    pushl %ecx
    cmpl $0, av_tk_me
    je 4f
    call av_tk_fdone
4:  call av_heap_free
    call av_tk_reap
    movl av_ctx_prev, %eax
    call av_tk_ctx_set
    popl %ebx
    movl $@ctx_size@, %ecx
    addl $4095, %ecx
    andl $-4096, %ecx
    movl $91, %eax
    int $0x80
    popl %edx
    popl %eax
    ret

/* av_ml_take: waits until no thread runs as the main task, then marks this one as it. */
av_ml_take:
    pushal
    movl %edi, %ebp
    testl %ebp, %ebp
    jnz 1f
    cmpl $0, av_ml_wait
    je 1f
    lock incl av_ml_wait
    movl av_ml_gen, %edx
    pushl $1000000
    pushl $0
    movl $av_ml_gen, %ebx
    movl $128, %ecx
    movl %esp, %esi
    movl $240, %eax
    int $0x80
    addl $8, %esp
    lock decl av_ml_wait
1:  movl $1, %eax
    lock cmpxchgl %ebp, av_ml_lock
    je 3f
    lock incl av_ml_wait
    movl av_ml_gen, %edx
    cmpl $1, av_ml_lock
    je 2f
    movl $av_ml_gen, %ebx
    movl $128, %ecx
    xorl %esi, %esi
    movl $240, %eax
    int $0x80
2:  lock decl av_ml_wait
    jmp 1b
3:  popal
    ret

/* av_ml_give: no thread runs as the main task now; the ones that wait for it are woken. */
av_ml_give:
    pushal
    movl $1, %eax
    xchgl %eax, av_ml_lock
    lock incl av_ml_gen
    cmpl $0, av_ml_wait
    je 1f
    movl $av_ml_gen, %ebx
    movl $129, %ecx
    movl $0x7fffffff, %edx
    movl $240, %eax
    int $0x80
1:  popal
    ret

/* av_ml_fpin: what an `extern` call's wrapper does before C: the main thread, still the main task, lets go of
 * it. */
av_ml_fpin:
    pushl %eax
    movl $0, (%ecx)
    cmpl $0, av_tk_ml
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

/* av_ml_fpout: (after that call, its result in %eax:%edx, %ecx = the same six words) waits to be the main
 * task again when av_ml_fpin let go of it. */
av_ml_fpout:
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

/* av_ml_in: a callback that uses top-level variables runs as the main task (%eax = what av_tk_fenter gave: a
 * fresh block on a thread C made, 0 on a thread of this program). */
av_ml_in:
    testl %eax, %eax
    jz av_ml_own
    cmpl $0, av_tk_ml
    je av_ml_own
    pushal
    movl %eax, %ebp
    movl %gs:0x0, %edi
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
    movl %esi, @av_ctx_prev@(%ebp)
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
    cmpl %gs:0x0, %ecx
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
