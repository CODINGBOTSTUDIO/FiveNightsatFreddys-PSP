#include "oslib.h"
#include "vfpu_ops.h"

#ifdef PSP

float vfpu_vars[4] __attribute__((aligned(64)));

#define DEG_TO_RAD 0.0174532925f

extern float vfpu_add(float f1, float f2);
extern float vfpu_sub(float f1, float f2);
extern float vfpu_mul(float f1, float f2);
extern float vfpu_div(float f1, float f2);
extern int vfpu_f2i(float v);
extern float vfpu_i2f(int v);
extern float vfpu_sini(int f1, int f2);
extern float vfpu_cosi(int f1, int f2);
extern int vfpu_isubf(float f1, float f2);

#define vi2f_s(vfpu_rd,vfpu_rs,scale) (0xd2800000 | ((scale) << 16) | ((vfpu_rs) << 8) | (vfpu_rd))
#define vf2in_s(vfpu_rd,vfpu_rs,scale) (0xd2000000 | ((scale) << 16) | ((vfpu_rs) << 8) | (vfpu_rd))

float oslVfpu_sinf(float f1, float f2) {
	register void *ptr __asm ("a0") = vfpu_vars;
	*(float*)ptr = f1;
	*((float*)ptr + 1) = f2;
	__asm__ volatile (
		cgen_asm(lv_s(0, 0, R_a0, 0))
		cgen_asm(lv_s(1, 1, R_a0, 0))

		cgen_asm(vcst_s(2, 5))
		cgen_asm(vmul_s(0, 0, 2))

		cgen_asm(vsin_s(124, 0))
		cgen_asm(vmul_s(124, 124, 1))
		cgen_asm(sv_q(31, 0 * 4, R_a0, 0))
		: "=r" (ptr) : "r" (ptr) : "memory");

	return vfpu_vars[0];
}

float oslVfpu_cosf(float f1, float f2) {
	register void *ptr __asm ("a0") = vfpu_vars;
	*(float*)ptr = f1;
	*((float*)ptr + 1) = f2;
	__asm__ volatile (
		cgen_asm(lv_s(0, 0, R_a0, 0))
		cgen_asm(lv_s(1, 1, R_a0, 0))

		cgen_asm(vcst_s(2, 5))
		cgen_asm(vmul_s(0, 0, 2))

		cgen_asm(vcos_s(124, 0))
		cgen_asm(vmul_s(124, 124, 1))
		cgen_asm(sv_q(31, 0 * 4, R_a0, 0))
		: "=r" (ptr) : "r" (ptr) : "memory");

	return vfpu_vars[0];
}

float oslCos(float angle, float dist) {
	register void *ptr __asm ("a0") = vfpu_vars;
	*(float*)ptr = angle;
	*((float*)ptr + 1) = dist;
	*((float*)ptr + 2) = 90.0f;

	__asm__ volatile (
		cgen_asm(lv_s(0, 0, R_a0, 0))
		cgen_asm(lv_s(1, 1, R_a0, 0))
		cgen_asm(lv_s(2, 2, R_a0, 0))

		cgen_asm(vdiv_s(0, 0, 2))

		cgen_asm(vcos_s(124, 0))
		cgen_asm(vmul_s(124, 124, 1))

		cgen_asm(sv_q(31, 0 * 4, R_a0, 0))
		: "=r" (ptr) : "r" (ptr) : "memory");

	return vfpu_vars[0];
}

float oslSin(float angle, float dist) {
	register void *ptr __asm ("a0") = vfpu_vars;
	*(float*)ptr = angle;
	*((float*)ptr + 1) = dist;
	*((float*)ptr + 2) = 90.0f;

	__asm__ volatile (
		cgen_asm(lv_s(0, 0, R_a0, 0))
		cgen_asm(lv_s(1, 1, R_a0, 0))
		cgen_asm(lv_s(2, 2, R_a0, 0))

		cgen_asm(vdiv_s(0, 0, 2))

		cgen_asm(vsin_s(124, 0))
		cgen_asm(vmul_s(124, 124, 1))

		cgen_asm(sv_q(31, 0 * 4, R_a0, 0))
		: "=r" (ptr) : "r" (ptr) : "memory");

	return vfpu_vars[0];
}

#else

#include <math.h>

float vfpu_sini(int f1, int f2) {
	return sinf(f1 * DEG_TO_RAD) * f2;
}

float vfpu_cosi(int f1, int f2) {
	return cosf(f1 * DEG_TO_RAD) * f2;
}

float vfpu_cosf(float f1, float f2) {
	return cosf(f1) * f2;
}

float vfpu_sinf(float f1, float f2) {
	return sinf(f1) * f2;
}

float oslCos(float angle, float dist) {
	return vfpu_cosf(angle * DEG_TO_RAD, dist);
}

float oslSin(float angle, float dist) {
	return vfpu_sinf(angle * DEG_TO_RAD, dist);
}

#endif
