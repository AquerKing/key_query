.section .text.boot, "ax"
.global _start
.extern main
.extern do_irq
.extern __bss_start__
.extern __bss_end__
.extern __svc_stack_top
.extern __irq_stack_top

_start:
	b reset
	b undefined_handler
	b swi_handler
	b prefetch_abort_handler
	b data_abort_handler
	b reserved_handler
	b irq_entry
	b fiq_handler

reset:
	/* 准备底层运行环境时，先屏蔽 IRQ/FIQ 中断。 */
	mrs r0, cpsr
	orr r0, r0, #0xc0
	msr cpsr_c, r0

	/* 告诉 S3C6410 CPU 外设地址窗口的起始位置。 */
	ldr r0, =0x70000000
	orr r0, r0, #0x13
	mcr p15, 0, r0, c15, c2, 4

	/* 将异常向量基地址指向当前程序镜像。 */
	ldr r0, =_start
	mcr p15, 0, r0, c12, c0, 0

	/* 关闭看门狗，防止程序运行过程中被自动复位。 */
	ldr r0, =0x7E004000
	mov r1, #0
	str r1, [r0]

	/* 为 IRQ 模式和 SVC 模式分别设置独立栈。 */
	ldr r0, =__irq_stack_top
	msr cpsr_c, #0xd2
	mov sp, r0

	ldr r0, =__svc_stack_top
	msr cpsr_c, #0xd3
	mov sp, r0

	/* 进入 C 程序前清零 .bss 段，保证未初始化全局变量为 0。 */
	ldr r0, =__bss_start__
	ldr r1, =__bss_end__
	mov r2, #0
clear_bss:
	cmp r0, r1
	bhs call_main
	str r2, [r0], #4
	b clear_bss

call_main:
	bl main

hang:
	b hang

irq_entry:
	sub lr, lr, #4
	stmdb sp!, {r0-r12, lr}
	bl do_irq
	ldmia sp!, {r0-r12, pc}^

undefined_handler:
swi_handler:
prefetch_abort_handler:
data_abort_handler:
reserved_handler:
fiq_handler:
	b .
