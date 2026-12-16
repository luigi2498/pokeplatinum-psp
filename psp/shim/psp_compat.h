/* psp_compat.h - force-included before all decomp code when building with psp-gcc.
   Papers over CodeWarrior/ARM-specific constructs without editing the SDK. */
#ifndef PSP_COMPAT_H
#define PSP_COMPAT_H

/* ARM "clz" instruction replacement (ARM clz(0) == 32, __builtin_clz(0) is undefined). */
#define PLATFORM_INTRINSIC_FUNCTION_BIT_CLZ32(x) ((x) ? (unsigned)__builtin_clz((unsigned)(x)) : 32u)

/* CodeWarrior-only declspec attributes (force_export, weak). Ignored for now.
   TODO(Step 5): map weak symbols to __attribute__((weak)) if linking needs them. */
#ifndef __declspec
#define __declspec(x)
#endif

#endif
