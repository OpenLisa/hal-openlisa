/*
 * SPDX-License-Identifier: Apache-2.0
 */

#if defined(OPENLISA_BUILD_SOC_ARCS)
#define OPENLISA_IMAGE_HEADER_OFFSET 320
#define OPENLISA_IMAGE_NAME "ARCS", "_APP", "\0\0\0\0"
#elif defined(OPENLISA_BUILD_SOC_VENUSA)
#define OPENLISA_IMAGE_HEADER_OFFSET 272
#define OPENLISA_IMAGE_NAME "VENUSA", "_APP", "\0\0"
#else
#error "Unsupported OpenLISA SoC"
#endif

#ifndef OPENLISA_BOOT_HART
#define OPENLISA_BOOT_HART 0
#endif

#define OPENLISA_IMAGE_TARGET_CORE_MAGIC 0x5443
#define OPENLISA_CSR_MCACHE_CTL 0x7ca
#define OPENLISA_CSR_CCM_MCOMMAND 0x7cc
#define OPENLISA_CSR_CCM_FPIPE 0x4cf
#define OPENLISA_MCACHE_CTL_IC_EN 0x00000001
#define OPENLISA_MCACHE_CTL_DC_EN 0x00010000
#define OPENLISA_CCM_DC_INVAL_ALL 0x17
#define OPENLISA_CCM_IC_INVAL_ALL 0x0d

	.global openlisa_vector_base
	.type openlisa_vector_base, @function
	.extern _start

	.section .openlisa_boot_header, "ax", @progbits

openlisa_vector_base:
	.option push
	.option norvc
#if defined(OPENLISA_BUILD_SOC_ARCS)
	j openlisa_entry
	.align 2
	.rept (OPENLISA_IMAGE_HEADER_OFFSET / 4) - 3
	.word openlisa_default_handler
	.endr
	.word 0
	.word 0
#else
	j openlisa_entry
	.option pop

	.fill OPENLISA_IMAGE_HEADER_OFFSET - (. - openlisa_vector_base), 1, 0
#endif

	.ascii "Hr"
	.byte 0x01, 0x04
	.word 0
	.word openlisa_vector_base
	.byte 0x01, 0x00, 0x03
	.byte 0x00
	.ascii OPENLISA_IMAGE_NAME
	.short 0
	.short 0
	.byte OPENLISA_BOOT_HART, 0
	.short OPENLISA_IMAGE_TARGET_CORE_MAGIC
	.word 0
	.word 0
	.word 0
	.word 0
	.word 0
	.word 0
	.short 0
	.short 0

#if defined(OPENLISA_BUILD_SOC_ARCS)
openlisa_default_handler:
	wfi
	j openlisa_default_handler
#endif

openlisa_entry:
#if defined(OPENLISA_BUILD_SOC_ARCS)
	li t0, OPENLISA_MCACHE_CTL_IC_EN | OPENLISA_MCACHE_CTL_DC_EN
	csrc OPENLISA_CSR_MCACHE_CTL, t0
	li t0, OPENLISA_CCM_DC_INVAL_ALL
	csrw OPENLISA_CSR_CCM_MCOMMAND, t0
	li t0, OPENLISA_CCM_IC_INVAL_ALL
	csrw OPENLISA_CSR_CCM_MCOMMAND, t0
	li t0, 1
	csrw OPENLISA_CSR_CCM_FPIPE, t0
	fence rw, rw
	fence.i
	.option pop
#endif
	j _start
