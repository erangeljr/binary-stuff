	.file	"CH5-F.C"
	.intel_syntax noprefix
	.text
	.section	.text._ZN7ConsoleC2Ev,"axG",@progbits,_ZN7ConsoleC5Ev,comdat
	.align 2
	.weak	_ZN7ConsoleC2Ev
	.type	_ZN7ConsoleC2Ev, @function
_ZN7ConsoleC2Ev:
.LFB1:
	.cfi_startproc
	endbr64
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	mov	QWORD PTR -8[rbp], rdi
	mov	rax, QWORD PTR -8[rbp]
	mov	DWORD PTR [rax], 40
	nop
	pop	rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE1:
	.size	_ZN7ConsoleC2Ev, .-_ZN7ConsoleC2Ev
	.weak	_ZN7ConsoleC1Ev
	.set	_ZN7ConsoleC1Ev,_ZN7ConsoleC2Ev
	.section	.rodata
.LC0:
	.string	"\033[m"
	.section	.text._ZN7ConsoleD2Ev,"axG",@progbits,_ZN7ConsoleD5Ev,comdat
	.align 2
	.weak	_ZN7ConsoleD2Ev
	.type	_ZN7ConsoleD2Ev, @function
_ZN7ConsoleD2Ev:
.LFB4:
	.cfi_startproc
	.cfi_personality 0x9b,DW.ref.__gxx_personality_v0
	.cfi_lsda 0x1b,.LLSDA4
	endbr64
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	sub	rsp, 16
	mov	QWORD PTR -8[rbp], rdi
	lea	rax, .LC0[rip]
	mov	rdi, rax
	mov	eax, 0
	call	printf@PLT
	nop
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4:
	.globl	__gxx_personality_v0
	.section	.gcc_except_table._ZN7ConsoleD2Ev,"aG",@progbits,_ZN7ConsoleD5Ev,comdat
.LLSDA4:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE4-.LLSDACSB4
.LLSDACSB4:
.LLSDACSE4:
	.section	.text._ZN7ConsoleD2Ev,"axG",@progbits,_ZN7ConsoleD5Ev,comdat
	.size	_ZN7ConsoleD2Ev, .-_ZN7ConsoleD2Ev
	.weak	_ZN7ConsoleD1Ev
	.set	_ZN7ConsoleD1Ev,_ZN7ConsoleD2Ev
	.globl	console
	.bss
	.align 4
	.type	console, @object
	.size	console, 4
console:
	.zero	4
	.section	.rodata
.LC1:
	.string	"clear"
.LC2:
	.string	"Please enter 8 numbers: "
.LC3:
	.string	"%lf%lf%lf%lf%lf%lf%lf%lf"
	.align 8
.LC5:
	.string	"The sum of your numbers is: %.1lf\n"
	.align 8
.LC6:
	.string	"The product of your numbers is: %.1lf\n"
.LC7:
	.string	"Please enter 4 numbers: "
.LC8:
	.string	"%lf%lf%lf%lf"
	.text
	.globl	main
	.type	main, @function
main:
.LFB42:
	.cfi_startproc
	endbr64
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	sub	rsp, 80
	mov	rax, QWORD PTR fs:40
	mov	QWORD PTR -8[rbp], rax
	xor	eax, eax
	lea	rax, .LC1[rip]
	mov	rdi, rax
	call	system@PLT
	lea	rax, .LC2[rip]
	mov	rdi, rax
	mov	eax, 0
	call	printf@PLT
	lea	r8, -40[rbp]
	lea	rdi, -48[rbp]
	lea	rcx, -56[rbp]
	lea	rdx, -64[rbp]
	lea	rax, -72[rbp]
	sub	rsp, 8
	lea	rsi, -16[rbp]
	push	rsi
	lea	rsi, -24[rbp]
	push	rsi
	lea	rsi, -32[rbp]
	push	rsi
	mov	r9, r8
	mov	r8, rdi
	mov	rsi, rax
	lea	rax, .LC3[rip]
	mov	rdi, rax
	mov	eax, 0
	call	__isoc23_scanf@PLT
	add	rsp, 32
	movsd	xmm0, QWORD PTR -16[rbp]
	movsd	xmm7, QWORD PTR -24[rbp]
	movsd	xmm6, QWORD PTR -32[rbp]
	movsd	xmm5, QWORD PTR -40[rbp]
	movsd	xmm4, QWORD PTR -48[rbp]
	movsd	xmm3, QWORD PTR -56[rbp]
	movsd	xmm2, QWORD PTR -64[rbp]
	movsd	xmm1, QWORD PTR -72[rbp]
	mov	rax, QWORD PTR .LC4[rip]
	sub	rsp, 8
	lea	rsp, -8[rsp]
	movsd	QWORD PTR [rsp], xmm0
	movq	xmm0, rax
	mov	eax, 8
	call	_Z11sum_doublesdz
	add	rsp, 16
	movq	rax, xmm0
	movq	xmm0, rax
	lea	rax, .LC5[rip]
	mov	rdi, rax
	mov	eax, 1
	call	printf@PLT
	movsd	xmm0, QWORD PTR -16[rbp]
	movsd	xmm7, QWORD PTR -24[rbp]
	movsd	xmm6, QWORD PTR -32[rbp]
	movsd	xmm5, QWORD PTR -40[rbp]
	movsd	xmm4, QWORD PTR -48[rbp]
	movsd	xmm3, QWORD PTR -56[rbp]
	movsd	xmm2, QWORD PTR -64[rbp]
	movsd	xmm1, QWORD PTR -72[rbp]
	mov	rax, QWORD PTR .LC4[rip]
	sub	rsp, 8
	lea	rsp, -8[rsp]
	movsd	QWORD PTR [rsp], xmm0
	movq	xmm0, rax
	mov	eax, 8
	call	_Z12mult_doublesdz
	add	rsp, 16
	movq	rax, xmm0
	movq	xmm0, rax
	lea	rax, .LC6[rip]
	mov	rdi, rax
	mov	eax, 1
	call	printf@PLT
	lea	rax, .LC7[rip]
	mov	rdi, rax
	mov	eax, 0
	call	printf@PLT
	lea	rsi, -48[rbp]
	lea	rcx, -56[rbp]
	lea	rdx, -64[rbp]
	lea	rax, -72[rbp]
	mov	r8, rsi
	mov	rsi, rax
	lea	rax, .LC8[rip]
	mov	rdi, rax
	mov	eax, 0
	call	__isoc23_scanf@PLT
	movsd	xmm3, QWORD PTR -48[rbp]
	movsd	xmm2, QWORD PTR -56[rbp]
	movsd	xmm1, QWORD PTR -64[rbp]
	movsd	xmm0, QWORD PTR -72[rbp]
	mov	rax, QWORD PTR .LC9[rip]
	movapd	xmm4, xmm3
	movapd	xmm3, xmm2
	movapd	xmm2, xmm1
	movapd	xmm1, xmm0
	movq	xmm0, rax
	mov	eax, 5
	call	_Z11sum_doublesdz
	movq	rax, xmm0
	movq	xmm0, rax
	lea	rax, .LC5[rip]
	mov	rdi, rax
	mov	eax, 1
	call	printf@PLT
	movsd	xmm3, QWORD PTR -48[rbp]
	movsd	xmm2, QWORD PTR -56[rbp]
	movsd	xmm1, QWORD PTR -64[rbp]
	movsd	xmm0, QWORD PTR -72[rbp]
	mov	rax, QWORD PTR .LC9[rip]
	movapd	xmm4, xmm3
	movapd	xmm3, xmm2
	movapd	xmm2, xmm1
	movapd	xmm1, xmm0
	movq	xmm0, rax
	mov	eax, 5
	call	_Z12mult_doublesdz
	movq	rax, xmm0
	movq	xmm0, rax
	lea	rax, .LC6[rip]
	mov	rdi, rax
	mov	eax, 1
	call	printf@PLT
	mov	eax, 0
	mov	rdx, QWORD PTR -8[rbp]
	sub	rdx, QWORD PTR fs:40
	je	.L5
	call	__stack_chk_fail@PLT
.L5:
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE42:
	.size	main, .-main
	.globl	_Z11sum_doublesdz
	.type	_Z11sum_doublesdz, @function
_Z11sum_doublesdz:
.LFB43:
	.cfi_startproc
	endbr64
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	sub	rsp, 240
	movsd	QWORD PTR -232[rbp], xmm0
	mov	QWORD PTR -176[rbp], rdi
	mov	QWORD PTR -168[rbp], rsi
	mov	QWORD PTR -160[rbp], rdx
	mov	QWORD PTR -152[rbp], rcx
	mov	QWORD PTR -144[rbp], r8
	mov	QWORD PTR -136[rbp], r9
	test	al, al
	je	.L7
	movaps	XMMWORD PTR -112[rbp], xmm1
	movaps	XMMWORD PTR -96[rbp], xmm2
	movaps	XMMWORD PTR -80[rbp], xmm3
	movaps	XMMWORD PTR -64[rbp], xmm4
	movaps	XMMWORD PTR -48[rbp], xmm5
	movaps	XMMWORD PTR -32[rbp], xmm6
	movaps	XMMWORD PTR -16[rbp], xmm7
.L7:
	mov	rax, QWORD PTR fs:40
	mov	QWORD PTR -184[rbp], rax
	xor	eax, eax
	mov	DWORD PTR -208[rbp], 0
	mov	DWORD PTR -204[rbp], 64
	lea	rax, 16[rbp]
	mov	QWORD PTR -200[rbp], rax
	lea	rax, -176[rbp]
	mov	QWORD PTR -192[rbp], rax
	mov	DWORD PTR -220[rbp], 1
	jmp	.L8
.L11:
	mov	eax, DWORD PTR -204[rbp]
	cmp	eax, 175
	ja	.L9
	mov	rax, QWORD PTR -192[rbp]
	mov	edx, DWORD PTR -204[rbp]
	mov	edx, edx
	add	rax, rdx
	mov	edx, DWORD PTR -204[rbp]
	add	edx, 16
	mov	DWORD PTR -204[rbp], edx
	jmp	.L10
.L9:
	mov	rax, QWORD PTR -200[rbp]
	lea	rdx, 8[rax]
	mov	QWORD PTR -200[rbp], rdx
.L10:
	movsd	xmm0, QWORD PTR [rax]
	movsd	xmm1, QWORD PTR -216[rbp]
	addsd	xmm0, xmm1
	movsd	QWORD PTR -216[rbp], xmm0
	add	DWORD PTR -220[rbp], 1
.L8:
	pxor	xmm1, xmm1
	cvtsi2sd	xmm1, DWORD PTR -220[rbp]
	movsd	xmm0, QWORD PTR -232[rbp]
	comisd	xmm0, xmm1
	jnb	.L11
	movsd	xmm0, QWORD PTR -216[rbp]
	mov	rax, QWORD PTR -184[rbp]
	sub	rax, QWORD PTR fs:40
	je	.L13
	call	__stack_chk_fail@PLT
.L13:
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE43:
	.size	_Z11sum_doublesdz, .-_Z11sum_doublesdz
	.globl	_Z12mult_doublesdz
	.type	_Z12mult_doublesdz, @function
_Z12mult_doublesdz:
.LFB44:
	.cfi_startproc
	endbr64
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	sub	rsp, 240
	movsd	QWORD PTR -232[rbp], xmm0
	mov	QWORD PTR -176[rbp], rdi
	mov	QWORD PTR -168[rbp], rsi
	mov	QWORD PTR -160[rbp], rdx
	mov	QWORD PTR -152[rbp], rcx
	mov	QWORD PTR -144[rbp], r8
	mov	QWORD PTR -136[rbp], r9
	test	al, al
	je	.L15
	movaps	XMMWORD PTR -112[rbp], xmm1
	movaps	XMMWORD PTR -96[rbp], xmm2
	movaps	XMMWORD PTR -80[rbp], xmm3
	movaps	XMMWORD PTR -64[rbp], xmm4
	movaps	XMMWORD PTR -48[rbp], xmm5
	movaps	XMMWORD PTR -32[rbp], xmm6
	movaps	XMMWORD PTR -16[rbp], xmm7
.L15:
	mov	rax, QWORD PTR fs:40
	mov	QWORD PTR -184[rbp], rax
	xor	eax, eax
	movsd	xmm0, QWORD PTR .LC10[rip]
	movsd	QWORD PTR -216[rbp], xmm0
	mov	DWORD PTR -208[rbp], 0
	mov	DWORD PTR -204[rbp], 64
	lea	rax, 16[rbp]
	mov	QWORD PTR -200[rbp], rax
	lea	rax, -176[rbp]
	mov	QWORD PTR -192[rbp], rax
	mov	DWORD PTR -220[rbp], 1
	jmp	.L16
.L19:
	mov	eax, DWORD PTR -204[rbp]
	cmp	eax, 175
	ja	.L17
	mov	rax, QWORD PTR -192[rbp]
	mov	edx, DWORD PTR -204[rbp]
	mov	edx, edx
	add	rax, rdx
	mov	edx, DWORD PTR -204[rbp]
	add	edx, 16
	mov	DWORD PTR -204[rbp], edx
	jmp	.L18
.L17:
	mov	rax, QWORD PTR -200[rbp]
	lea	rdx, 8[rax]
	mov	QWORD PTR -200[rbp], rdx
.L18:
	movsd	xmm0, QWORD PTR [rax]
	movsd	xmm1, QWORD PTR -216[rbp]
	mulsd	xmm0, xmm1
	movsd	QWORD PTR -216[rbp], xmm0
	add	DWORD PTR -220[rbp], 1
.L16:
	pxor	xmm1, xmm1
	cvtsi2sd	xmm1, DWORD PTR -220[rbp]
	movsd	xmm0, QWORD PTR -232[rbp]
	comisd	xmm0, xmm1
	jnb	.L19
	movsd	xmm0, QWORD PTR -216[rbp]
	mov	rax, QWORD PTR -184[rbp]
	sub	rax, QWORD PTR fs:40
	je	.L21
	call	__stack_chk_fail@PLT
.L21:
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE44:
	.size	_Z12mult_doublesdz, .-_Z12mult_doublesdz
	.type	_Z41__static_initialization_and_destruction_0v, @function
_Z41__static_initialization_and_destruction_0v:
.LFB45:
	.cfi_startproc
	endbr64
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	lea	rax, console[rip]
	mov	rdi, rax
	call	_ZN7ConsoleC1Ev
	lea	rax, __dso_handle[rip]
	mov	rdx, rax
	lea	rax, console[rip]
	mov	rsi, rax
	lea	rax, _ZN7ConsoleD1Ev[rip]
	mov	rdi, rax
	call	__cxa_atexit@PLT
	nop
	pop	rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE45:
	.size	_Z41__static_initialization_and_destruction_0v, .-_Z41__static_initialization_and_destruction_0v
	.type	_GLOBAL__sub_I_console, @function
_GLOBAL__sub_I_console:
.LFB46:
	.cfi_startproc
	endbr64
	push	rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	mov	rbp, rsp
	.cfi_def_cfa_register 6
	call	_Z41__static_initialization_and_destruction_0v
	pop	rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE46:
	.size	_GLOBAL__sub_I_console, .-_GLOBAL__sub_I_console
	.section	.init_array,"aw"
	.align 8
	.quad	_GLOBAL__sub_I_console
	.section	.rodata
	.align 8
.LC4:
	.long	0
	.long	1075838976
	.align 8
.LC9:
	.long	0
	.long	1074790400
	.align 8
.LC10:
	.long	0
	.long	1072693248
	.hidden	DW.ref.__gxx_personality_v0
	.weak	DW.ref.__gxx_personality_v0
	.section	.data.rel.local.DW.ref.__gxx_personality_v0,"awG",@progbits,DW.ref.__gxx_personality_v0,comdat
	.align 8
	.type	DW.ref.__gxx_personality_v0, @object
	.size	DW.ref.__gxx_personality_v0, 8
DW.ref.__gxx_personality_v0:
	.quad	__gxx_personality_v0
	.hidden	__dso_handle
	.ident	"GCC: (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0"
	.section	.note.GNU-stack,"",@progbits
	.section	.note.gnu.property,"a"
	.align 8
	.long	1f - 0f
	.long	4f - 1f
	.long	5
0:
	.string	"GNU"
1:
	.align 8
	.long	0xc0000002
	.long	3f - 2f
2:
	.long	0x3
3:
	.align 8
4:
