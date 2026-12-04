/**********************************************************************
 * svarog_algebra_impl.h - Non-static wrappers for internal secp256k1
 * group/scalar/field operations. These thin wrappers expose the static
 * internal functions for use via Rust FFI.
 *
 * This file is #include'd at the end of secp256k1.c, where all the
 * static functions are already visible.
 **********************************************************************/

#ifndef SVAROG_ALGEBRA_IMPL_H
#define SVAROG_ALGEBRA_IMPL_H

#include <stddef.h>

/* Rust exposes these six internal types with repr(C). Check the limb widths
 * and field offsets against the Rust field declarations on this target.
 * Using C models preserves the platform's native uint64_t alignment. */
typedef uint64_t svarog_abi_fe[5];
typedef uint64_t svarog_abi_words4[4];
typedef struct { svarog_abi_fe x, y; int infinity; } svarog_abi_ge;
typedef struct { svarog_abi_fe x, y, z; int infinity; } svarog_abi_gej;
typedef struct { svarog_abi_words4 x, y; } svarog_abi_ge_storage;

#define SVAROG_ABI_LAYOUT(type, model) \
    STATIC_ASSERT(sizeof(type) == sizeof(model)); \
    STATIC_ASSERT(offsetof(struct { char pad; type value; }, value) == \
                  offsetof(struct { char pad; model value; }, value))
#define SVAROG_ABI_FIELD(type, model, field) \
    STATIC_ASSERT(offsetof(type, field) == offsetof(model, field))

static void svarog_check_ffi_layout(void) {
    SVAROG_ABI_LAYOUT(rustsecp256k1_v0_13_fe, svarog_abi_fe);
    SVAROG_ABI_LAYOUT(rustsecp256k1_v0_13_fe_storage, svarog_abi_words4);
    SVAROG_ABI_LAYOUT(rustsecp256k1_v0_13_scalar, svarog_abi_words4);
    STATIC_ASSERT(offsetof(rustsecp256k1_v0_13_fe, n) == 0 && sizeof(((rustsecp256k1_v0_13_fe*)0)->n[0]) == sizeof(uint64_t));
    STATIC_ASSERT(offsetof(rustsecp256k1_v0_13_fe_storage, n) == 0 && sizeof(((rustsecp256k1_v0_13_fe_storage*)0)->n[0]) == sizeof(uint64_t));
    STATIC_ASSERT(offsetof(rustsecp256k1_v0_13_scalar, d) == 0 && sizeof(((rustsecp256k1_v0_13_scalar*)0)->d[0]) == sizeof(uint64_t));
    SVAROG_ABI_LAYOUT(rustsecp256k1_v0_13_ge, svarog_abi_ge);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_ge, svarog_abi_ge, x);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_ge, svarog_abi_ge, y);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_ge, svarog_abi_ge, infinity);
    SVAROG_ABI_LAYOUT(rustsecp256k1_v0_13_gej, svarog_abi_gej);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_gej, svarog_abi_gej, x);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_gej, svarog_abi_gej, y);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_gej, svarog_abi_gej, z);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_gej, svarog_abi_gej, infinity);
    SVAROG_ABI_LAYOUT(rustsecp256k1_v0_13_ge_storage, svarog_abi_ge_storage);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_ge_storage, svarog_abi_ge_storage, x);
    SVAROG_ABI_FIELD(rustsecp256k1_v0_13_ge_storage, svarog_abi_ge_storage, y);
}

#undef SVAROG_ABI_LAYOUT
#undef SVAROG_ABI_FIELD

/* libsecp256k1 0.8 removed these two aliases exposed by our Rust sys ABI. */
const rustsecp256k1_v0_13_context * const rustsecp256k1_v0_13_context_no_precomp = &rustsecp256k1_v0_13_context_static_;
#ifdef ENABLE_MODULE_SCHNORRSIG
int rustsecp256k1_v0_13_schnorrsig_sign(const rustsecp256k1_v0_13_context *ctx, unsigned char *sig64,
                     const unsigned char *msg32, const rustsecp256k1_v0_13_keypair *keypair,
                     const unsigned char *aux_rand32) {
    return rustsecp256k1_v0_13_schnorrsig_sign32(ctx, sig64, msg32, keypair, aux_rand32);
}
#endif


/* ===== Group element (point) operations ===== */

void svarog_gej_set_infinity(rustsecp256k1_v0_13_gej *r) {
    rustsecp256k1_v0_13_gej_set_infinity(r);
}

int svarog_gej_is_infinity(const rustsecp256k1_v0_13_gej *a) {
    return rustsecp256k1_v0_13_gej_is_infinity(a);
}

int svarog_ge_is_infinity(const rustsecp256k1_v0_13_ge *a) {
    return rustsecp256k1_v0_13_ge_is_infinity(a);
}

/** Convert jacobian → affine (variable time). NOTE: mutates `a`. */
void svarog_ge_set_gej_var(rustsecp256k1_v0_13_ge *r, rustsecp256k1_v0_13_gej *a) {
    rustsecp256k1_v0_13_ge_set_gej_var(r, a);
}

void svarog_gej_set_ge(rustsecp256k1_v0_13_gej *r, const rustsecp256k1_v0_13_ge *a) {
    rustsecp256k1_v0_13_gej_set_ge(r, a);
}

void svarog_ge_set_xy(rustsecp256k1_v0_13_ge *r, const rustsecp256k1_v0_13_fe *x, const rustsecp256k1_v0_13_fe *y) {
    rustsecp256k1_v0_13_ge_set_xy(r, x, y);
}

void svarog_gej_neg(rustsecp256k1_v0_13_gej *r, const rustsecp256k1_v0_13_gej *a) {
    rustsecp256k1_v0_13_gej_neg(r, a);
}

/** Add two jacobian points. rzr may be NULL. */
void svarog_gej_add_var(rustsecp256k1_v0_13_gej *r,
                        const rustsecp256k1_v0_13_gej *a,
                        const rustsecp256k1_v0_13_gej *b,
                        rustsecp256k1_v0_13_fe *rzr) {
    rustsecp256k1_v0_13_gej_add_var(r, a, b, rzr);
}

/** Add jacobian + affine. rzr may be NULL. */
void svarog_gej_add_ge_var(rustsecp256k1_v0_13_gej *r,
                           const rustsecp256k1_v0_13_gej *a,
                           const rustsecp256k1_v0_13_ge *b,
                           rustsecp256k1_v0_13_fe *rzr) {
    rustsecp256k1_v0_13_gej_add_ge_var(r, a, b, rzr);
}

/** Double a jacobian point. rzr may be NULL. */
void svarog_gej_double_var(rustsecp256k1_v0_13_gej *r,
                           const rustsecp256k1_v0_13_gej *a,
                           rustsecp256k1_v0_13_fe *rzr) {
    rustsecp256k1_v0_13_gej_double_var(r, a, rzr);
}

/** Convert affine → compact 64-byte storage. */
void svarog_ge_to_storage(rustsecp256k1_v0_13_ge_storage *r,
                          const rustsecp256k1_v0_13_ge *a) {
    rustsecp256k1_v0_13_ge_to_storage(r, a);
}

/** Convert compact storage → affine (always sets infinity=0). */
void svarog_ge_from_storage(rustsecp256k1_v0_13_ge *r,
                            const rustsecp256k1_v0_13_ge_storage *a) {
    rustsecp256k1_v0_13_ge_from_storage(r, a);
}

/* ===== High-level convenience wrappers (operate on gej directly) ===== */

/** Compare two jacobian points for equality. Handles infinity. */
int svarog_gej_eq_var(const rustsecp256k1_v0_13_gej *a,
                      const rustsecp256k1_v0_13_gej *b) {
    int a_inf = rustsecp256k1_v0_13_gej_is_infinity(a);
    int b_inf = rustsecp256k1_v0_13_gej_is_infinity(b);
    if (a_inf && b_inf) return 1;
    if (a_inf || b_inf) return 0;
    rustsecp256k1_v0_13_ge ga, gb;
    rustsecp256k1_v0_13_gej ca = *a, cb = *b;
    rustsecp256k1_v0_13_ge_set_gej_var(&ga, &ca);
    rustsecp256k1_v0_13_ge_set_gej_var(&gb, &cb);
    return rustsecp256k1_v0_13_ge_eq_var(&ga, &gb);
}

/** Multiply a public base by a secret scalar, including q = 0. */
void svarog_ecmult_const_gej(rustsecp256k1_v0_13_gej *r,
                             const rustsecp256k1_v0_13_gej *a,
                             const rustsecp256k1_v0_13_scalar *q) {
    rustsecp256k1_v0_13_ge a_aff;
    rustsecp256k1_v0_13_gej a_copy = *a;
    rustsecp256k1_v0_13_ge_set_gej(&a_aff, &a_copy);
    rustsecp256k1_v0_13_ecmult_const(r, &a_aff, q);
}

/** Convert jacobian → 64-byte ge_storage. Returns 0 for infinity. */
int svarog_gej_to_storage(rustsecp256k1_v0_13_ge_storage *r,
                          const rustsecp256k1_v0_13_gej *a) {
    if (rustsecp256k1_v0_13_gej_is_infinity(a)) return 0;
    rustsecp256k1_v0_13_ge a_aff;
    rustsecp256k1_v0_13_gej a_copy = *a;
    rustsecp256k1_v0_13_ge_set_gej_var(&a_aff, &a_copy);
    rustsecp256k1_v0_13_ge_to_storage(r, &a_aff);
    return 1;
}

/** Convert 64-byte ge_storage → jacobian. */
void svarog_gej_from_storage(rustsecp256k1_v0_13_gej *r,
                             const rustsecp256k1_v0_13_ge_storage *a) {
    rustsecp256k1_v0_13_ge tmp;
    rustsecp256k1_v0_13_ge_from_storage(&tmp, a);
    rustsecp256k1_v0_13_gej_set_ge(r, &tmp);
}

/** Write 33 or 65 bytes in constant time with respect to the point.
 *  Svarog encodes infinity as a normal prefix followed by zero coordinates. */
void svarog_gej_serialize_ct(unsigned char *out, const rustsecp256k1_v0_13_gej *a, int compressed) {
    rustsecp256k1_v0_13_ge a_aff;
    rustsecp256k1_v0_13_gej a_copy = *a;
    const rustsecp256k1_v0_13_fe zero = SECP256K1_FE_CONST(0, 0, 0, 0, 0, 0, 0, 0);
    rustsecp256k1_v0_13_ge_set_gej(&a_aff, &a_copy);
    rustsecp256k1_v0_13_fe_cmov(&a_aff.x, &zero, a_aff.infinity);
    rustsecp256k1_v0_13_fe_cmov(&a_aff.y, &zero, a_aff.infinity);
    rustsecp256k1_v0_13_fe_normalize(&a_aff.x);
    rustsecp256k1_v0_13_fe_normalize(&a_aff.y);
    rustsecp256k1_v0_13_fe_get_b32(out + 1, &a_aff.x);
    if (compressed) {
        out[0] = 0x02 | rustsecp256k1_v0_13_fe_is_odd(&a_aff.y);
    } else {
        out[0] = 0x04;
        rustsecp256k1_v0_13_fe_get_b32(out + 33, &a_aff.y);
    }
    rustsecp256k1_v0_13_ge_clear(&a_aff);
    rustsecp256k1_v0_13_gej_clear(&a_copy);
}

/** Original SEC1 interface: leave the outputs untouched and return 0 for infinity. */
int svarog_gej_serialize(unsigned char *out, int *outlen,
                         const rustsecp256k1_v0_13_gej *a, int compressed) {
    if (rustsecp256k1_v0_13_gej_is_infinity(a)) return 0;
    svarog_gej_serialize_ct(out, a, compressed);
    *outlen = compressed ? 33 : 65;
    return 1;
}

/** Deserialize compressed (33-byte) or uncompressed (65-byte) to jacobian.
 *  Returns 1 on success, 0 on failure. */
int svarog_gej_parse(rustsecp256k1_v0_13_gej *r,
                     const unsigned char *input, int inputlen) {
    rustsecp256k1_v0_13_fe x, y;
    if (inputlen == 33) {
        if (input[0] != 0x02 && input[0] != 0x03) return 0;
        if (!rustsecp256k1_v0_13_fe_set_b32_limit(&x, input + 1)) return 0;
        rustsecp256k1_v0_13_ge ge;
        if (!rustsecp256k1_v0_13_ge_set_xo_var(&ge, &x, input[0] == 0x03)) return 0;
        rustsecp256k1_v0_13_gej_set_ge(r, &ge);
        return 1;
    } else if (inputlen == 65) {
        if (input[0] != 0x04 && input[0] != 0x06 && input[0] != 0x07) return 0;
        if (!rustsecp256k1_v0_13_fe_set_b32_limit(&x, input + 1)) return 0;
        if (!rustsecp256k1_v0_13_fe_set_b32_limit(&y, input + 33)) return 0;
        rustsecp256k1_v0_13_ge ge;
        rustsecp256k1_v0_13_ge_set_xy(&ge, &x, &y);
        if (!rustsecp256k1_v0_13_ge_is_valid_var(&ge)) return 0;
        if ((input[0] == 0x06 || input[0] == 0x07) &&
            ((input[0] & 1) != rustsecp256k1_v0_13_fe_is_odd(&y))) return 0;
        rustsecp256k1_v0_13_gej_set_ge(r, &ge);
        return 1;
    }
    return 0;
}

/* ===== Scalar multiplication (low-level) ===== */

/** Constant-time: r = q * a (affine point). */
void svarog_ecmult_const(rustsecp256k1_v0_13_gej *r,
                         const rustsecp256k1_v0_13_ge *a,
                         const rustsecp256k1_v0_13_scalar *q) {
    rustsecp256k1_v0_13_ecmult_const(r, a, q);
}

/** r = a * G (generator). Requires a built context. */
void svarog_ecmult_gen(const rustsecp256k1_v0_13_context *ctx,
                       rustsecp256k1_v0_13_gej *r,
                       const rustsecp256k1_v0_13_scalar *a) {
    rustsecp256k1_v0_13_ecmult_gen_gej(&ctx->ecmult_gen_ctx, r, a);
}

/* ===== Field element operations ===== */

int svarog_fe_set_b32_limit(rustsecp256k1_v0_13_fe *r,
                            const unsigned char *a) {
    return rustsecp256k1_v0_13_fe_set_b32_limit(r, a);
}

void svarog_fe_get_b32(unsigned char *r,
                       const rustsecp256k1_v0_13_fe *a) {
    rustsecp256k1_v0_13_fe_get_b32(r, a);
}

void svarog_fe_normalize_var(rustsecp256k1_v0_13_fe *r) {
    rustsecp256k1_v0_13_fe_normalize_var(r);
}

/* ===== Scalar operations ===== */

void svarog_scalar_set_b32(rustsecp256k1_v0_13_scalar *r,
                           const unsigned char *bin,
                           int *overflow) {
    rustsecp256k1_v0_13_scalar_set_b32(r, bin, overflow);
}

void svarog_scalar_get_b32(unsigned char *bin,
                           const rustsecp256k1_v0_13_scalar *a) {
    rustsecp256k1_v0_13_scalar_get_b32(bin, a);
}

void svarog_scalar_negate(rustsecp256k1_v0_13_scalar *r,
                          const rustsecp256k1_v0_13_scalar *a) {
    rustsecp256k1_v0_13_scalar_negate(r, a);
}

int svarog_scalar_add(rustsecp256k1_v0_13_scalar *r,
                      const rustsecp256k1_v0_13_scalar *a,
                      const rustsecp256k1_v0_13_scalar *b) {
    return rustsecp256k1_v0_13_scalar_add(r, a, b);
}

void svarog_scalar_mul(rustsecp256k1_v0_13_scalar *r,
                       const rustsecp256k1_v0_13_scalar *a,
                       const rustsecp256k1_v0_13_scalar *b) {
    rustsecp256k1_v0_13_scalar_mul(r, a, b);
}

void svarog_scalar_inverse_var(rustsecp256k1_v0_13_scalar *r,
                               const rustsecp256k1_v0_13_scalar *a) {
    rustsecp256k1_v0_13_scalar_inverse_var(r, a);
}

int svarog_scalar_is_zero(const rustsecp256k1_v0_13_scalar *a) {
    return rustsecp256k1_v0_13_scalar_is_zero(a);
}

int svarog_scalar_eq(const rustsecp256k1_v0_13_scalar *a,
                     const rustsecp256k1_v0_13_scalar *b) {
    return rustsecp256k1_v0_13_scalar_eq(a, b);
}

/** High-level: invert a 32-byte big-endian secret key in-place (variable-time). */
int svarog_seckey_inverse(unsigned char *seckey) {
    rustsecp256k1_v0_13_scalar s, inv;
    int overflow;
    rustsecp256k1_v0_13_scalar_set_b32(&s, seckey, &overflow);
    if (rustsecp256k1_v0_13_scalar_is_zero(&s)) return 0;
    rustsecp256k1_v0_13_scalar_inverse_var(&inv, &s);
    rustsecp256k1_v0_13_scalar_get_b32(seckey, &inv);
    return 1;
}

/** Invert a 32-byte big-endian scalar in constant time, mapping zero to zero. */
void svarog_scalar_inverse_b32(unsigned char *bytes) {
    rustsecp256k1_v0_13_scalar s;
    rustsecp256k1_v0_13_scalar_set_b32(&s, bytes, NULL);
    rustsecp256k1_v0_13_scalar_inverse(&s, &s);
    rustsecp256k1_v0_13_scalar_get_b32(bytes, &s);
    rustsecp256k1_v0_13_scalar_clear(&s);
}

#endif /* SVAROG_ALGEBRA_IMPL_H */
