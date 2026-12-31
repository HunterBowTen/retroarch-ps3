/* Tests of GNU Lightning's PowerPC emitter as PCSX-ReARMed's recompiler uses it on the PS3, with
 * RetroRSX's patches (patches/cores/pcsx_rearmed): built for big-endian 64-bit PowerPC and run in QEMU.
 * With CELL_CHECK the generated code must also hold none of the instructions that the Cell PPU
 * runs from microcode. Prints one line for each test; the exit status is the number of failures. */
#include <lightning.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static int failures;
static jit_state_t *_jit;

typedef jit_word_t (*fn1_t)(jit_word_t);

static void check(const char *name, int ok)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", name);
    failures += !ok;
}

/* The instructions the Cell PPU runs from microcode that the recompiler used to emit:
 * lha, lhax, lwa, lwax, andi., andis. */
static int microcoded(jit_pointer_t code, jit_word_t size)
{
    const uint32_t *p = code;
    jit_word_t i, n = 0;

    for (i = 0; i < size / 4; i++) {
        uint32_t w = p[i], op = w >> 26, xo = (w >> 1) & 0x3ff;
        if (op == 42 || op == 28 || op == 29 || (op == 58 && (w & 3) == 2) ||
            (op == 31 && (xo == 341 || xo == 343)))
            n++;
    }
    return n;
}

static int cell_clean = 1;

static fn1_t finish(void)
{
    jit_word_t size;
    jit_pointer_t code = jit_emit();

    jit_get_code(&size);
#ifdef CELL_CHECK
    /* the function descriptor in front of the code holds addresses, not instructions */
    if (microcoded((char *)code + 24, size - 24))
        cell_clean = 0;
#else
    (void)microcoded;
#endif
    jit_clear_state();
    return (fn1_t)code;
}

/* f(x) = x & mask */
static void test_andi(void)
{
    static const jit_word_t masks[] = {
        0, 1, 0xff, 0xffff, 0x7fff, 0x8000, 0x8001, 0xff00, 0x1f, 0xfffc, 0x10000, 0xffff0000,
        0x00ff0000, 0x1f800000, 0x1f9fffff, 0x1fc7ffff, 0x1f800fff, 0x1fffffff, 0x7fffffff, 0x80000000,
        0xffffffff, 0xfffffffc, 0x3ffffffc, 0x0ffffff0, 0xf000000f, 0x55555555, 0x100000000,
        0xffffffff00000000, -1, -4, -0x10000, 0x7fffffffffffffff, 0x1ffffffff,
    };
    static const jit_word_t values[] = {
        0, 1, -1, 0x80000000, 0xffffffff, 0x123456789abcdef0, 0xfedcba9876543210, 0x1f801814,
        0x8001ffff, 0xa0010000,
    };
    int ok = 1;
    size_t m, v;

    for (m = 0; m < sizeof(masks) / sizeof(masks[0]); m++) {
        jit_node_t *arg;
        fn1_t f;

        _jit = jit_new_state();
        jit_prolog();
        arg = jit_arg();
        jit_getarg(JIT_R0, arg);
        jit_andi(JIT_R0, JIT_R0, masks[m]);
        jit_retr(JIT_R0);
        jit_epilog();
        f = finish();
        for (v = 0; v < sizeof(values) / sizeof(values[0]); v++) {
            if (f(values[v]) != (values[v] & masks[m])) {
                printf("      %016lx & %016lx gave %016lx\n", (long)values[v], (long)masks[m],
                       (long)f(values[v]));
                ok = 0;
            }
        }
        jit_destroy_state();
    }
    check("andi with 33 masks", ok);
}

static const int32_t  words[2]  = { (int32_t)0x80000001, 0x7ffffffe };
static const int16_t  halves[2] = { (int16_t)0x8001, 0x7ffe };
static const uint8_t  bytes[2]  = { 0x81, 0x7e };

/* One load of each kind the recompiler uses, at offset 0 and at an offset */
static void test_loads(void)
{
    static const struct {
        const char *name;
        jit_code_t code;
        const void *base;
        jit_word_t offset, want;
    } t[] = {
        { "ldxi_i  offset 0", jit_code_ldxi_i,  words,  0, (int32_t)0x80000001 },
        { "ldxi_i  offset 4", jit_code_ldxi_i,  words,  4, 0x7ffffffe },
        { "ldxi_ui offset 0", jit_code_ldxi_ui, words,  0, 0x80000001L },
        { "ldxi_ui offset 4", jit_code_ldxi_ui, words,  4, 0x7ffffffe },
        { "ldxi_s  offset 0", jit_code_ldxi_s,  halves, 0, (int16_t)0x8001 },
        { "ldxi_s  offset 2", jit_code_ldxi_s,  halves, 2, 0x7ffe },
        { "ldxi_us offset 0", jit_code_ldxi_us, halves, 0, 0x8001 },
        { "ldxi_c  offset 0", jit_code_ldxi_c,  bytes,  0, (int8_t)0x81 },
        { "ldxi_uc offset 0", jit_code_ldxi_uc, bytes,  0, 0x81 },
    };
    size_t i;

    for (i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        jit_node_t *arg;
        jit_word_t got;
        fn1_t f;

        _jit = jit_new_state();
        jit_prolog();
        arg = jit_arg();
        jit_getarg(JIT_R0, arg);
        jit_new_node_www(t[i].code, JIT_R0, JIT_R0, t[i].offset);
        jit_retr(JIT_R0);
        jit_epilog();
        f = finish();
        got = f((jit_word_t)t[i].base);
        if (got != t[i].want)
            printf("      got %016lx, want %016lx\n", (long)got, (long)t[i].want);
        check(t[i].name, got == t[i].want);
        jit_destroy_state();
    }

    /* ldxr_i, ldxr_s (register offset), extr_uc, extr_us */
    {
        jit_node_t *arg;
        jit_word_t got;
        fn1_t f;

        _jit = jit_new_state();
        jit_prolog();
        arg = jit_arg();
        jit_getarg(JIT_R0, arg);
        jit_movi(JIT_R1, 0);
        jit_ldxr_i(JIT_R2, JIT_R0, JIT_R1);       /* 0xffffffff80000001 */
        jit_extr_us(JIT_R1, JIT_R2);              /* 0x0001 */
        jit_extr_uc(JIT_R2, JIT_R2);              /* 0x01 */
        jit_addr(JIT_R0, JIT_R1, JIT_R2);         /* 2 */
        jit_retr(JIT_R0);
        jit_epilog();
        f = finish();
        got = f((jit_word_t)words);
        check("ldxr_i, extr_us, extr_uc", got == 2);
        jit_destroy_state();

        _jit = jit_new_state();
        jit_prolog();
        arg = jit_arg();
        jit_getarg(JIT_R0, arg);
        jit_movi(JIT_R1, 0);
        jit_ldxr_i(JIT_R2, JIT_R0, JIT_R1);
        jit_retr(JIT_R2);
        jit_epilog();
        f = finish();
        got = f((jit_word_t)words);
        check("ldxr_i sign-extends", got == (int32_t)0x80000001);
        jit_destroy_state();
    }
}

/* A store with an offset must go to base + offset */
static void test_stores(void)
{
    static int32_t out[4];
    jit_node_t *arg;
    fn1_t f;

    _jit = jit_new_state();
    jit_prolog();
    arg = jit_arg();
    jit_getarg(JIT_R0, arg);
    jit_movi(JIT_R1, 0x11223344);
    jit_stxi_i(4, JIT_R0, JIT_R1);
    jit_stxi_s(10, JIT_R0, JIT_R1);
    jit_stxi_c(13, JIT_R0, JIT_R1);
    jit_retr(JIT_R0);
    jit_epilog();
    f = finish();
    memset(out, 0, sizeof(out));
    f((jit_word_t)out);
    check("stxi_i, stxi_s, stxi_c with an offset",
          out[0] == 0 && out[1] == 0x11223344 && out[2] == 0x00003344 && out[3] == 0x00440000);
    jit_destroy_state();
}

/* f(x): a conditional branch over `count` instructions, forwards. Returns the number of
 * instructions that ran: 0 when x is 5 (the branch is taken), count otherwise. */
static void test_forward_branch(int count, const char *name)
{
    jit_node_t *arg, *br;
    jit_word_t taken, not_taken;
    fn1_t f;
    int i;

    _jit = jit_new_state();
    jit_prolog();
    arg = jit_arg();
    jit_getarg(JIT_R0, arg);
    jit_movi(JIT_R1, 0);
    br = jit_beqi(JIT_R0, 5);
    for (i = 0; i < count; i++)
        jit_addi(JIT_R1, JIT_R1, 1);
    jit_patch(br);
    jit_retr(JIT_R1);
    jit_epilog();
    f = finish();
    taken = f(5);
    not_taken = f(4);
    if (taken != 0 || not_taken != count)
        printf("      taken %ld (want 0), not taken %ld (want %d)\n", (long)taken, (long)not_taken, count);
    check(name, taken == 0 && not_taken == count);
    jit_destroy_state();
}

/* f(x): a loop of `count` instructions that a conditional branch at its end repeats x times */
static void test_backward_branch(int count, const char *name)
{
    jit_node_t *arg, *top, *br;
    jit_word_t got;
    fn1_t f;
    int i;

    _jit = jit_new_state();
    jit_prolog();
    arg = jit_arg();
    jit_getarg(JIT_R0, arg);
    jit_movi(JIT_R1, 0);
    top = jit_label();
    for (i = 0; i < count; i++)
        jit_addi(JIT_R1, JIT_R1, 1);
    jit_subi(JIT_R0, JIT_R0, 1);
    br = jit_bgti(JIT_R0, 0);
    jit_patch_at(br, top);
    jit_retr(JIT_R1);
    jit_epilog();
    f = finish();
    got = f(3);
    if (got != 3 * (jit_word_t)count)
        printf("      got %ld, want %ld\n", (long)got, 3L * count);
    check(name, got == 3 * (jit_word_t)count);
    jit_destroy_state();
}

/* Each kind of conditional branch, taken and not taken, at a short distance */
static void test_branch_kinds(void)
{
    static const struct {
        jit_code_t code;
        jit_word_t a, b;
        int taken;
    } t[] = {
        { jit_code_bltr, -1, 1, 1 },   { jit_code_bltr, 1, -1, 0 },
        { jit_code_bltr_u, 1, -1, 1 }, { jit_code_bltr_u, -1, 1, 0 },
        { jit_code_bler, 2, 2, 1 },    { jit_code_bler, 3, 2, 0 },
        { jit_code_bler_u, 2, 2, 1 },  { jit_code_bler_u, -1, 2, 0 },
        { jit_code_beqr, 7, 7, 1 },    { jit_code_beqr, 7, 8, 0 },
        { jit_code_bger, 2, 2, 1 },    { jit_code_bger, -3, 2, 0 },
        { jit_code_bger_u, -3, 2, 1 }, { jit_code_bger_u, 1, 2, 0 },
        { jit_code_bgtr, 3, 2, 1 },    { jit_code_bgtr, 2, 2, 0 },
        { jit_code_bgtr_u, -1, 2, 1 }, { jit_code_bgtr_u, 2, 2, 0 },
        { jit_code_bner, 7, 8, 1 },    { jit_code_bner, 7, 7, 0 },
        { jit_code_bmsr, 6, 2, 1 },    { jit_code_bmsr, 4, 2, 0 },
        { jit_code_bmcr, 4, 2, 1 },    { jit_code_bmcr, 6, 2, 0 },
    };
    int ok = 1;
    size_t i;

    for (i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
        jit_node_t *arg, *br;
        jit_word_t got;
        fn1_t f;

        _jit = jit_new_state();
        jit_prolog();
        arg = jit_arg();
        jit_getarg(JIT_R0, arg);
        jit_movi(JIT_R1, t[i].b);
        jit_movi(JIT_R2, 1);
        br = jit_new_node_pww(t[i].code, NULL, JIT_R0, JIT_R1);
        jit_movi(JIT_R2, 0);
        jit_patch(br);
        jit_retr(JIT_R2);
        jit_epilog();
        f = finish();
        got = f(t[i].a);
        if (got != t[i].taken) {
            printf("      branch %d of the table: taken %ld, want %d\n", (int)i, (long)got, t[i].taken);
            ok = 0;
        }
        jit_destroy_state();
    }
    check("24 conditional branches, taken and not taken", ok);
}

int main(int argc, char **argv)
{
    /* a test that fails may also crash: keep the lines of the ones before it */
    setvbuf(stdout, NULL, _IONBF, 0);
    init_jit(argv[0]);

    test_andi();
    test_loads();
    test_stores();
    test_branch_kinds();
    test_forward_branch(100, "forward branch over 400 bytes");
    test_forward_branch(12000, "forward branch over 48 KiB");
    test_backward_branch(12000, "backward branch over 48 KiB");
#ifdef CELL_CHECK
    check("no microcoded instruction in the generated code", cell_clean);
#endif

    finish_jit();
    printf("%d failed\n", failures);
    return failures;
}
