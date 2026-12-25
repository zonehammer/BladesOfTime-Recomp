// Exercises the constructs the real generated code relies on.
#include "ppc_recomp_shared.h"

__attribute__((alias("__imp__sub_82510000"))) PPC_WEAK_FUNC(sub_82510000);
PPC_FUNC_IMPL(__imp__sub_82510000) {
	PPC_FUNC_PROLOGUE();
	uint32_t ea{};
	PPCRegister temp{};
	// mftb
	ctx.r3.u64 = PPC_QUERY_TIMEBASE();
	// mulhd
	ctx.r4.s64 = int64_t((__int128(ctx.r3.s64) * __int128(ctx.r5.s64)) >> 64);
	// stwu / lwz
	ea = -16 + ctx.r1.u32;
	PPC_STORE_U32(ea, ctx.r1.u32);
	ctx.r1.u32 = ea;
	ctx.r6.u64 = PPC_LOAD_U32(ctx.r1.u32 + 0);
	// vector op through simde
	simde_mm_store_ps(ctx.v1.f32, simde_mm_add_ps(simde_mm_load_ps(ctx.v2.f32), simde_mm_load_ps(ctx.v3.f32)));
	temp.f32 = PPCHalfToFloat(0x3C00);
	ctx.f1.f64 = double(temp.f32);
	// import call
	ctx.lr = 0x82510030;
	__imp__KeQueryPerformanceFrequency(ctx, base);
	// switch
	switch (ctx.r3.u64 & 1) {
	case 0:
		goto loc_82510038;
	case 1:
		goto loc_82510038;
	default:
		__builtin_unreachable();
	}
loc_82510038:
	ctx.r1.u32 = ctx.r1.u32 + 16;
	// bctrl (checked indirect call)
	ctx.ctr.u64 = 0x82510040;
	PPC_CALL_INDIRECT_FUNC(ctx.ctr.u32);
}

__attribute__((alias("__imp__sub_82510040"))) PPC_WEAK_FUNC(sub_82510040);
PPC_FUNC_IMPL(__imp__sub_82510040) {
	PPC_FUNC_PROLOGUE();
	ctx.r3.u64 = 0;
}

// Game functions the runtime hooks or calls: they must exist for the link.
__attribute__((alias("__imp__sub_821353F8"))) PPC_WEAK_FUNC(sub_821353F8);
PPC_FUNC_IMPL(__imp__sub_821353F8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8213DE78"))) PPC_WEAK_FUNC(sub_8213DE78);
PPC_FUNC_IMPL(__imp__sub_8213DE78) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82142B90"))) PPC_WEAK_FUNC(sub_82142B90);
PPC_FUNC_IMPL(__imp__sub_82142B90) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82143350"))) PPC_WEAK_FUNC(sub_82143350);
PPC_FUNC_IMPL(__imp__sub_82143350) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82145FD8"))) PPC_WEAK_FUNC(sub_82145FD8);
PPC_FUNC_IMPL(__imp__sub_82145FD8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8214D7E8"))) PPC_WEAK_FUNC(sub_8214D7E8);
PPC_FUNC_IMPL(__imp__sub_8214D7E8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_821C8AC8"))) PPC_WEAK_FUNC(sub_821C8AC8);
PPC_FUNC_IMPL(__imp__sub_821C8AC8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8227EAE8"))) PPC_WEAK_FUNC(sub_8227EAE8);
PPC_FUNC_IMPL(__imp__sub_8227EAE8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8232C950"))) PPC_WEAK_FUNC(sub_8232C950);
PPC_FUNC_IMPL(__imp__sub_8232C950) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82356300"))) PPC_WEAK_FUNC(sub_82356300);
PPC_FUNC_IMPL(__imp__sub_82356300) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_823665D0"))) PPC_WEAK_FUNC(sub_823665D0);
PPC_FUNC_IMPL(__imp__sub_823665D0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_823681F0"))) PPC_WEAK_FUNC(sub_823681F0);
PPC_FUNC_IMPL(__imp__sub_823681F0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_823685C8"))) PPC_WEAK_FUNC(sub_823685C8);
PPC_FUNC_IMPL(__imp__sub_823685C8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_823686F0"))) PPC_WEAK_FUNC(sub_823686F0);
PPC_FUNC_IMPL(__imp__sub_823686F0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_823692A8"))) PPC_WEAK_FUNC(sub_823692A8);
PPC_FUNC_IMPL(__imp__sub_823692A8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82369FB8"))) PPC_WEAK_FUNC(sub_82369FB8);
PPC_FUNC_IMPL(__imp__sub_82369FB8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8236A048"))) PPC_WEAK_FUNC(sub_8236A048);
PPC_FUNC_IMPL(__imp__sub_8236A048) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8236A9C8"))) PPC_WEAK_FUNC(sub_8236A9C8);
PPC_FUNC_IMPL(__imp__sub_8236A9C8) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8236BCC0"))) PPC_WEAK_FUNC(sub_8236BCC0);
PPC_FUNC_IMPL(__imp__sub_8236BCC0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_823F5EB0"))) PPC_WEAK_FUNC(sub_823F5EB0);
PPC_FUNC_IMPL(__imp__sub_823F5EB0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8297F3D0"))) PPC_WEAK_FUNC(sub_8297F3D0);
PPC_FUNC_IMPL(__imp__sub_8297F3D0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8297F430"))) PPC_WEAK_FUNC(sub_8297F430);
PPC_FUNC_IMPL(__imp__sub_8297F430) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_8297F4C0"))) PPC_WEAK_FUNC(sub_8297F4C0);
PPC_FUNC_IMPL(__imp__sub_8297F4C0) {
	PPC_FUNC_PROLOGUE();
}
__attribute__((alias("__imp__sub_82514AB0"))) PPC_WEAK_FUNC(sub_82514AB0);
PPC_FUNC_IMPL(__imp__sub_82514AB0) {
	PPC_FUNC_PROLOGUE();
}
