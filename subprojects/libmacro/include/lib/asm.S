/*
 * Copyright (c) 2014, STMicroelectronics International N.V.
 * Copyright (c) 2020, Linaro Limited
 *
 * SPDX-License-Identifier: BSD-2-Clause
 */

#pragma once

#if defined(CFG_UNWIND) && defined(__arm__)
#define UNWIND(...) __VA_ARGS__
#else
#define UNWIND(...)
#endif

	.macro FUNC name section=default align=4
	.ifc	\section\(),default
	.section .text.\name
	.else
	.section \section , "ax" , %progbits
	.endif
	.global \name
	.type \name , %function
	.balign \align
	\name:
UNWIND(	.fnstart)
	.endm

	.macro LOCAL_FUNC name section=default align=4
	.ifc	\section\(),default
	.section .text.\name
	.else
	.section \section , "ax" , %progbits
	.endif
	.type \name , %function
	.balign \align
	\name:
UNWIND(	.fnstart)
	.endm

	.macro WEAK_FUNC name section=default align=4
	.ifc	\section\(),default
	.section .text.\name
	.else
	.section \section , "ax" , %progbits
	.endif
	.weak \name
	.type \name , %function
	.balign \align
	\name:
UNWIND(	.fnstart)
	.endm

	.macro END_FUNC name
UNWIND(	.fnend)
	.size \name , .-\name
	.endm

	.macro DATA name section=default align=1
	.global \name
	.type \name , %object
	.balign \align
	\name:
	.endm

	.macro LOCAL_DATA name section=default align=1
	.ifc	\section\(),default
	.section .data.\name
	.else
	.section \section
	.endif
	.type \name , %object
	.balign \align
	\name:
	.endm

	.macro END_DATA name
	.size \name , .-\name
	.endm
