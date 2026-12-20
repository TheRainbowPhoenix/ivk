/*
 * Headless ClassPad IVK probe: execute original self-modifying SH4 code.
 * SCIF0 TDR uses ExQlem's TE=0 diagnostic forwarding, not hardware UART.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include <stdint.h>
#include <stddef.h>
#include "ivk/ivk.h"

typedef int (*ivk_entry)(struct ivk_ctx_out *, struct ivk_ctx_req *);
extern int __add_ivk_exec(struct ivk_ctx_out *, struct ivk_ctx_req *);
extern int __sub_ivk_exec(struct ivk_ctx_out *, struct ivk_ctx_req *);
extern int __xor_ivk_exec(struct ivk_ctx_out *, struct ivk_ctx_req *);
extern int __tst_ivk_exec(struct ivk_ctx_out *, struct ivk_ctx_req *);
extern int __mull_ivk_exec(struct ivk_ctx_out *, struct ivk_ctx_req *);
extern int __addv_ivk_exec(struct ivk_ctx_out *, struct ivk_ctx_req *);
extern int __movt_ivk_exec(struct ivk_ctx_out *, struct ivk_ctx_req *);

static volatile uint8_t * const tdr = (volatile uint8_t *)0xa441000cu;
static void putc0(char c) { *tdr = (uint8_t)c; }
static void puts0(const char *s) { while (*s) putc0(*s++); }
static void hex32(uint32_t n)
{
    const char *digit = "0123456789abcdef";
    for (unsigned shift=28;;shift-=4) {
        putc0(digit[(n >> shift) & 15]);
        if (!shift) break;
    }
}
static void dec(unsigned n) { if (n>=10) dec(n/10); putc0((char)('0'+n%10)); }

struct testcase {
    const char *name;
    ivk_entry call;
    struct ivk_ctx_req req;
    uint32_t rn, rm, t, macl, mach;
};

static const struct testcase tests[] = {
    {"add", __add_ivk_exec, { .rn_data=10, .rm_data=3, .rn_who=4, .rm_who=5 }, 13, 3, 0, 0, 0},
    {"sub", __sub_ivk_exec, { .rn_data=10, .rm_data=3, .rn_who=4, .rm_who=5 }, 7, 3, 0, 0, 0},
    {"xor", __xor_ivk_exec, { .rn_data=0xdeadbeef, .rm_data=0x00ff00ff, .rn_who=4, .rm_who=5 },
       0xdeadbeefu ^ 0x00ff00ffu, 0x00ff00ff, 0, 0, 0},
    {"tst", __tst_ivk_exec, { .rn_data=0x55, .rm_data=0xaa, .rn_who=4, .rm_who=5 }, 0x55, 0xaa, 1, 0, 0},
    {"mull", __mull_ivk_exec, { .rn_data=7, .rm_data=9, .rn_who=4, .rm_who=5 }, 7, 9, 0, 63, 0},
    {"addv", __addv_ivk_exec, { .rn_data=0x7fffffff, .rm_data=1, .rn_who=4, .rm_who=5 },
       0x80000000u, 1, 1, 0, 0},
    /* Rm=r0 exercises IVK's special dynamic prologue/epilogue. */
    {"movt", __movt_ivk_exec, { .rn_data=123, .rm_data=3, .rn_who=6, .rm_who=0, .T=1 },
       1, 3, 1, 0, 0},
};

int main(void)
{
    const unsigned total = sizeof(tests)/sizeof(tests[0]);
    unsigned passed=0;
    puts0("IVK: BEGIN engine=upstream-ivk tests="); dec(total); putc0('\n');
    for (unsigned i=0;i<total;i++) {
        const struct testcase *test=&tests[i];
        struct ivk_ctx_out out={0};
        struct ivk_ctx_req req=test->req;
        puts0("IVK: RUN "); dec(i); putc0(' '); puts0(test->name); putc0('\n');

        /* The real IVK trampoline emits and executes the SH4 instruction. */
        int ret=test->call(&out, &req);
        int ok=ret==0 && out.rn==test->rn && out.rm==test->rm &&
            out.T==test->t && out.MACL==test->macl && out.MACH==test->mach;
        puts0("IVK: RESULT "); puts0(test->name); puts0(ok?" PASS":" FAIL");
        puts0(" ret="); hex32((uint32_t)ret);
        puts0(" rn="); hex32(out.rn);
        puts0(" rm="); hex32(out.rm);
        puts0(" t="); hex32(out.T);
        puts0(" macl="); hex32(out.MACL);
        puts0(" mach="); hex32(out.MACH);
        puts0(" sr_before="); hex32(out.SR_before);
        puts0(" sr_after="); hex32(out.SR_after);
        puts0(" code="); hex32((uint32_t)(uintptr_t)__ivk_area_addr);
        putc0('\n');
        if(!ok) {
            puts0("IVK: EXPECT "); puts0(test->name);
            puts0(" rn="); hex32(test->rn); puts0(" rm="); hex32(test->rm);
            puts0(" t="); hex32(test->t); puts0(" macl="); hex32(test->macl);
            puts0(" mach="); hex32(test->mach); putc0('\n');
        } else passed++;
    }
    puts0(passed==total?"IVK: PASS ":"IVK: FAIL ");
    dec(passed);putc0('/');dec(total);putc0('\n');
    return (int)(total-passed);
}
