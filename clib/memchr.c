/* Copyright 2026 Joey Qytyku */



memchr:
        push	%edi
        movl    8(%esp),%edi
        movl    12(%esp),%eax
        movl    16(%esp),%ecx

        repne	scasb
        lea	-1(%edi),%edi
        lea	0,eax
        setz	%al
        imull	%edi
        popl	%edi
        ret



char* _NAME(memchr)(const char* str, unsigned n, int c)
{
    __asm__ (
        "push	%%edi \n"
        "movl    8(%%esp),%%edi \n"
        "movl    12(%%esp),%%eax \n"
        "movl    16(%%esp),%%ecx \n"

        "repne	scasb \n"
        "lea	-1(%%edi),%%edi \n"
        "lea	$0,%%eax \n"
        "setz	%%al \n"
        "imull	%%edi \n"
        "popl	%%edi \n"
        "ret \n"
    );
}
