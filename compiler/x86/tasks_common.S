/* The memory of a program with tasks.
   Every thread has a heap of its own, and a message on its way to another task is a small heap
   too. A heap is a list of segments (av_heap_segs, the newest first); a segment starts with six
   words: (0) the next segment, (4) where its blocks end, (8) how far it is cut into blocks,
   (12) for a message: its handles, (16) its size; the blocks follow from 24 on, laid out as in
   a program without tasks. Blocks are cut from the newest segment (av_heap_top .. av_heap_end);
   what is left of a segment when the next one is made becomes a free stretch. A task's heap
   gets its segments from the system (64 KiB or more, growing with the heap) and gives them back
   when the task ends; a message gets them from the memory all threads share (av_shared_get). */

/* av_mark_range: marks every block whose address is a word from %esi up to %edi, and all it refers to.
   Blocks that are still to be looked at are a list through the second word of their headers, so nothing
   here calls itself however long a chain of objects is. Changes %eax, %ecx, %esi, %edi. */
av_mark_range:
    pushl %ebx
    xorl %ebx, %ebx
1:  cmpl %edi, %esi
    jae 3f
    movl (%esi), %eax
    addl $4, %esi
    testl $15, %eax
    jnz 1b
    call av_is_block
    testl %ecx, %ecx
    jz 1b
    testl $10, %ecx
    jnz 1b
    orl $2, -8(%eax)
    testl $4, %ecx
    jnz 1b
    movl %ebx, -4(%eax)
    movl %eax, %ebx
    jmp 1b
3:  testl %ebx, %ebx
    jz 4f
    movl %ebx, %esi
    movl -4(%esi), %ebx
    movl %esi, %ecx
    xorl $0x5AFEB10C, %ecx
    movl %ecx, -4(%esi)
    movl -8(%esi), %ecx
    andl $-16, %ecx
    leal -8(%esi,%ecx,1), %edi
    jmp 1b
4:  popl %ebx
    ret

/* av_is_block: %eax = any number -> %ecx the header word of the block in use that starts there, or 0. */
av_is_block:
    xorl %ecx, %ecx
    testl $15, %eax
    jnz 1f
    cmpl $0x10000, %eax
    jb 1f
    pushl %edx
    movl av_heap_segs, %edx
2:  testl %edx, %edx
    jz 3f
    cmpl %edx, %eax
    jbe 4f
    cmpl 4(%edx), %eax
    jb 5f
4:  movl (%edx), %edx
    jmp 2b
5:  movl %eax, %ecx
    xorl $0x5AFEB10C, %ecx
    cmpl -4(%eax), %ecx
    movl $0, %ecx
    jne 3f
    movl -8(%eax), %ecx
    testl $1, %ecx
    jnz 3f
    xorl %ecx, %ecx
3:  popl %edx
1:  ret

/* av_collect: frees what this thread's stack, its context block and the top-level variables do not reach. */
av_collect:
    pushal
    cmpl $0, av_gc_off
    jne 8f
    movl av_heap_segs, %eax
    testl %eax, %eax
    jz 8f
    movl av_heap_top, %ecx
    movl %ecx, 8(%eax)
    movl %esp, %esi
    movl av_stack_base, %edi
    call av_mark_range
    movl $av_ctx_roots, %esi
    movl $av_ctx_roots_end, %edi
    call av_mark_range
    cmpl $0, av_is_main
    je 6f
    movl $av_globals, %esi
    movl $av_globals_end, %edi
    call av_mark_range
    movl av_ml_hi, %edi
    testl %edi, %edi
    jz 6f
    movl av_ml_lo, %esi
    call av_mark_range
6:  call av_handles_sweep
    movl $av_free_lists, %edi
    movl $65, %ecx
    xorl %eax, %eax
    cld
    rep stosl
    movl %eax, av_heap_freed
    movl av_heap_segs, %ebp
7:  testl %ebp, %ebp
    jz 8f
    leal 24(%ebp), %esi
    xorl %edi, %edi
1:  cmpl 8(%ebp), %esi
    jae 9f
    movl (%esi), %eax
    movl %eax, %ebx
    andl $-16, %ebx
    testl $1, %eax
    jz 2f
    testl $8, %eax
    jnz 4f
    testl $2, %eax
    jz 2f
    andl $-3, (%esi)
4:  call av_run_done
    jmp 3f
2:  testl %edi, %edi
    jnz 5f
    movl %esi, %edi
    movl %ebx, (%esi)
    jmp 3f
5:  addl %ebx, (%edi)
    movl $0, 4(%esi)
3:  addl %ebx, %esi
    jmp 1b
9:  call av_run_done
    movl (%ebp), %ebp
    jmp 7b
8:  popal
    ret

/* A value of type Channel or Task is the address of a handle: the shared record, then the next handle. */
av_handle_new:
    pushl $8
    call av_alloc_bytes
    addl $4, %esp
    movl 4(%esp), %ecx
    movl %ecx, (%eax)
    movl av_heap_handles, %ecx
    movl %ecx, 4(%eax)
    movl %eax, av_heap_handles
    ret

/* av_handles_sweep: takes the handles that were not reached off the list and counts their records down. */
av_handles_sweep:
    pushl %ebx
    movl $av_heap_handles, %ebx
1:  movl (%ebx), %eax
    testl %eax, %eax
    jz 3f
    testl $2, -8(%eax)
    jz 2f
    leal 4(%eax), %ebx
    jmp 1b
2:  movl 4(%eax), %ecx
    movl %ecx, (%ebx)
    pushl (%eax)
    call av_shared_drop
    addl $4, %esp
    jmp 1b
3:  popl %ebx
    ret

/* av_shared_drop(record): one handle less. */
av_shared_drop:
    movl 4(%esp), %eax
    lock decl (%eax)
    jnz 1f
    movl av_dead, %ecx
    movl %ecx, 8(%eax)
    movl %eax, av_dead
1:  ret

/* av_shared_keep(record): one handle more. */
av_shared_keep:
    movl 4(%esp), %eax
    lock incl (%eax)
    ret

/* av_dead_take(): the next record to free (0: none). */
av_dead_take:
    movl av_dead, %eax
    testl %eax, %eax
    jz 1f
    movl 8(%eax), %ecx
    movl %ecx, av_dead
1:  ret

/* av_os_more(n): a new segment with room for n more bytes (%eax: 0 when there is no memory left). */
av_os_more:
    pushl %ebx
    pushl %esi
    movl 12(%esp), %ebx
    movl av_heap_end, %eax
    subl av_heap_top, %eax
    addl %eax, %ebx
    jc 8f
    addl $63, %ebx
    jc 8f
    andl $-16, %ebx
    cmpl $0, av_heap_kind
    jne 3f
    addl $0xFFFF, %ebx
    jc 8f
    andl $-65536, %ebx
    movl av_heap_total, %eax
    shrl $3, %eax
    cmpl $0x400000, %eax
    jbe 5f
    movl $0x400000, %eax
5:  andl $-65536, %eax
    cmpl %ebx, %eax
    jbe 6f
    pushl %ebx
    movl %eax, %ebx
    pushl %ebx
    call av_os_map
    addl $4, %esp
    testl %eax, %eax
    jnz 7f
    popl %ebx
6:  pushl %ebx
    call av_os_map
    addl $4, %esp
    jmp 4f
7:  addl $4, %esp
    jmp 4f
3:  pushl %ebx
    call av_shared_get
    addl $4, %esp
4:  testl %eax, %eax
    jz 8f
    movl av_heap_segs, %edx
    testl %edx, %edx
    jz 2f
    movl av_heap_top, %ecx
    movl av_heap_end, %esi
    subl %ecx, %esi
    jz 1f
    movl %esi, (%ecx)
    movl $0, 4(%ecx)
    pushl %edx
    leal 8(%ecx), %edx
    call av_free_put
    popl %edx
1:  movl av_heap_end, %ecx
    movl %ecx, 8(%edx)
2:  movl %edx, (%eax)
    movl %ebx, 16(%eax)
    leal -8(%eax,%ebx,1), %ecx
    movl %ecx, 4(%eax)
    movl %ecx, av_heap_end
    leal 24(%eax), %ecx
    movl %ecx, 8(%eax)
    movl %ecx, av_heap_top
    movl %eax, av_heap_segs
    addl %ebx, av_heap_total
    movl av_heap_end, %ecx
    subl av_heap_total, %ecx
    movl %ecx, av_heap_lo
    movl $1, %eax
    popl %esi
    popl %ebx
    ret
8:  xorl %eax, %eax
    popl %esi
    popl %ebx
    ret

/* av_heap_free: the end of a thread: its handles are counted off and its heap goes back to the system. */
av_heap_free:
    pushl %ebx
    movl av_heap_handles, %ebx
1:  testl %ebx, %ebx
    jz 2f
    pushl (%ebx)
    call av_shared_drop
    addl $4, %esp
    movl 4(%ebx), %ebx
    jmp 1b
2:  movl av_heap_segs, %ebx
    movl $0, av_heap_segs
    movl $0, av_heap_handles
3:  testl %ebx, %ebx
    jz 4f
    pushl 16(%ebx)
    pushl %ebx
    movl (%ebx), %ebx
    cmpl $0, av_heap_kind
    jne 5f
    call av_os_unmap
    jmp 6f
5:  call av_shared_free
6:  addl $8, %esp
    jmp 3b
    /* The heap is empty again: a request for memory after this starts a new segment */
4:  movl $0, av_heap_top
    movl $0, av_heap_end
    movl $0, av_heap_lo
    movl $0, av_free_bits
    movl $0, av_heap_total
    pushl %edi
    movl $av_free_lists, %edi
    movl $65, %ecx
    xorl %eax, %eax
    cld
    rep stosl
    popl %edi
    popl %ebx
    ret

/* The output of a program with tasks.
   av_write(ptr, len): what a thread prints is gathered up to the end of its line (every
   `print` ends with one) and written at once, so that the lines of two tasks do not mix.
   A panic's text goes out as it comes, after what was gathered. */
av_write:
    cmpl $2, av_to_stderr
    je av_write_hook_go
    cmpl $0, av_to_stderr
    jne 5f
    movl 8(%esp), %ecx
    movl av_line_len, %eax
    addl %ecx, %eax
    jc 5f
    cmpl $512, %eax
    ja 5f
    pushl %esi
    pushl %edi
    movl $av_line, %edi
    addl av_line_len, %edi
    movl 12(%esp), %esi
    cld
    rep movsb
    movl %eax, av_line_len
    popl %edi
    popl %esi
    movl 4(%esp), %edx
    movl 8(%esp), %ecx
    testl %ecx, %ecx
    jz 9f
    cmpb $10, -1(%edx,%ecx,1)
    je av_line_flush
9:  ret
5:  call av_line_flush
    pushl av_to_stderr
    pushl 12(%esp)
    pushl 12(%esp)
    call av_write_fd
    addl $12, %esp
    ret

/* av_line_flush: writes what this thread has gathered. */
av_line_flush:
    movl av_line_len, %eax
    testl %eax, %eax
    jz 1f
    movl $0, av_line_len
    pushl $0
    pushl %eax
    pushl $av_line
    call av_write_fd
    addl $12, %esp
1:  ret

/* av_tk_heap_bytes(): the size of the state of a heap; av_tk_stack_bytes(): of a task's stack. */
av_tk_heap_bytes:
    movl $@heap_size@, %eax
    ret

av_tk_stack_bytes:
    movl $@stack@, %eax
    ret

/* av_tk_call(code, args, words): calls the code of a task's lambda with the `words` words at `args`. */
av_tk_call:
    pushl %ebp
    movl %esp, %ebp
    pushl $0
    movl 16(%ebp), %ecx
    movl 12(%ebp), %edx
1:  testl %ecx, %ecx
    jz 2f
    decl %ecx
    pushl (%edx,%ecx,4)
    jmp 1b
2:  call *8(%ebp)
    movl %ebp, %esp
    popl %ebp
    ret

/* av_tk_enter: the start of a task's thread. */
av_tk_enter:
    popl %ecx
    subl $@ctx_size@, %esp
    movl %esp, %eax
    pushl %ecx
    pushl %edx
    pushl %edi
    movl %eax, %edi
    movl $@ctx_size@, %ecx
    shrl $2, %ecx
    pushl %eax
    xorl %eax, %eax
    cld
    rep stosl
    popl %eax
    popl %edi
    call av_tk_ctx_set
    movl %eax, (%eax)
    movl $av_ctx_main, @av_ctx_tag@(%eax)
    leal @av_ctx_own_heap@(%eax), %ecx
    movl %ecx, 4(%eax)
    movl %esp, av_stack_base
    movl %esp, %ecx
    subl $@stack@, %ecx
    addl $@stack_spare@, %ecx
    movl %ecx, av_stack_limit
    call av_tk_body
    addl $4, %esp
    call av_heap_free
    call av_tk_reap
    popl %ecx
    addl $@ctx_size@, %esp
    jmp *%ecx
