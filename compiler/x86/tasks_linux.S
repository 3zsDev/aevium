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

/* av_exit(code): ends the whole program, every thread of it (`exit_group`). */
av_exit:
    call av_line_flush
    movl 4(%esp), %ebx
    movl $252, %eax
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
    ret

/* av_ml_fpin, av_ml_fpout: (around a call through a `fnptr`) a program without C libraries has no main lock
 * (no. */
av_ml_fpin:
    ret

av_ml_fpout:
    ret

/* av_tk_clone(task): starts a thread for the task (%eax: 0 when that failed). */
av_tk_clone:
    pushl %ebx
    pushl %esi
    pushl %edi
    pushl $@stack@
    call av_os_map
    addl $4, %esp
    testl %eax, %eax
    jz 9f
    /* (no huge pages for the stack: touching its top would make 2 MiB resident, `madvise` */
    pushl %eax
    movl %eax, %ebx
    movl $@stack@, %ecx
    movl $15, %edx
    movl $219, %eax
    int $0x80
    popl %eax
    leal @stack@(%eax), %ecx
    /* The new stack, from its top: the task, where the stack starts; then the description of */
    movl 16(%esp), %edx
    movl %edx, -4(%ecx)
    movl %eax, -8(%ecx)
    leal -8(%ecx), %edx
    subl $@ctx_size@, %edx
    subl $16, %esp
    movl av_tls_entry, %esi
    movl %esi, (%esp)
    movl %edx, 4(%esp)
    movl $0xFFFFF, 8(%esp)
    movl $0x51, 12(%esp)
    movl %esp, %esi
    subl $8, %ecx
    movl $0x8D0F00, %ebx
    xorl %edx, %edx
    xorl %edi, %edi
    movl $120, %eax
    int $0x80
    testl %eax, %eax
    jz 1f
    addl $16, %esp
    cmpl $-4096, %eax
    jbe 8f
    xorl %eax, %eax
    jmp 9f
8:  movl $1, %eax
9:  popl %edi
    popl %esi
    popl %ebx
    ret
    /* The new thread: (%esp) where its stack starts, 4(%esp) the task */
1:  movl 4(%esp), %edx
    call av_tk_enter
    movl (%esp), %ebx
    movl $@stack@, %ecx
    movl $91, %eax
    int $0x80
    xorl %ebx, %ebx
    movl $1, %eax
    int $0x80
