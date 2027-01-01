/*!
 * @file test_object_no_seq_array.c
 * @brief SofaBuffers C - Object API without wrapper arrays.
 *
 * Linked with the library sources recompiled under
 * SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT. The switch removes the array-of-sequence
 * bookkeeping from object.c; nested structs, unions, native arrays and every
 * kind of default have to work exactly as before.
 *
 * Compiled with SOFAB_TEST_BUILD_A_HOLDER it must NOT compile: a build that has
 * no wrapper arrays refuses their descriptor (ctest test_no_seq_array_refused).
 *
 * SPDX-License-Identifier: MIT
 */

#include "sofab/object.h"
#include "unity.h"

#include <string.h>

#if !defined(SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT)
# error "this suite is about the build without wrapper arrays"
#endif

void setUp (void) {}
void tearDown (void) {}

typedef struct { uint8_t version; char name[8]; } tls_t;
static const sofab_object_descr_field_t tls_fields[] = {
    SOFAB_OBJECT_FIELD(0, tls_t, version, SOFAB_OBJECT_FIELDTYPE_UNSIGNED),
    SOFAB_OBJECT_FIELD(1, tls_t, name, SOFAB_OBJECT_FIELDTYPE_STRING),
};
static const tls_t tls_default = { 3, "x" };
static const sofab_object_descr_t tls_info =
    SOFAB_OBJECT_DESCR_WITH_DEFAULTS(tls_fields, 2, NULL, 0, &tls_default);

/* union { num u16 @0, tls @1 }, default_id 0 */
typedef struct { sofab_object_descr_id_t which; union { uint16_t num; tls_t tls; } u; } un_t;
static const sofab_object_descr_field_t un_fields[] = {
    SOFAB_OBJECT_FIELD(0, un_t, u.num, SOFAB_OBJECT_FIELDTYPE_UNSIGNED),
    SOFAB_OBJECT_FIELD_SEQUENCE(1, un_t, u.tls, SOFAB_OBJECT_FIELDTYPE_SEQUENCE, 0),
};
static const sofab_object_descr_t *const un_nested[] = { &tls_info };
static const sofab_object_descr_t un_info =
    SOFAB_OBJECT_DESCR_UNION(un_fields, 2, un_nested, 1, NULL, un_t, which);

typedef struct {
    uint8_t ports_len;
    uint8_t ports[4];
    tls_t   tls;
    un_t    un;
} msg_t;
static const sofab_object_descr_field_t msg_fields[] = {
    SOFAB_OBJECT_FIELD_ARRAY_SIZED(0, msg_t, ports, ports_len, SOFAB_OBJECT_FIELDTYPE_ARRAY_UNSIGNED),
    SOFAB_OBJECT_FIELD_SEQUENCE(1, msg_t, tls, SOFAB_OBJECT_FIELDTYPE_SEQUENCE, 0),
    SOFAB_OBJECT_FIELD_SEQUENCE(2, msg_t, un, SOFAB_OBJECT_FIELDTYPE_SEQUENCE, 1),
};
static const struct { uint8_t len; uint8_t v[4]; } msg_default = { 2, { 80, 43 } };
static const sofab_object_descr_t *const msg_nested[] = { &tls_info, &un_info };
static const sofab_object_descr_t msg_info =
    SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS(msg_fields, 3, msg_nested, 2, &msg_default);

#if defined(SOFAB_TEST_BUILD_A_HOLDER)
typedef struct { uint8_t len; char s[1][8]; } holder_t;
static const sofab_object_descr_field_t holder_fields[] = {
    SOFAB_OBJECT_FIELD(0, holder_t, s[0], SOFAB_OBJECT_FIELDTYPE_STRING),
};
const sofab_object_descr_t holder_info =
    SOFAB_OBJECT_DESCR_SEQ_SIZED(holder_fields, 1, NULL, 0, holder_t, len);
#endif

static size_t encode (const msg_t *m, uint8_t *out, size_t cap)
{
    sofab_ostream_t o;
    sofab_ostream_init(&o, out, cap, 0, NULL, NULL);
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_object_encode(&o, &msg_info, m));
    return sofab_ostream_flush(&o);
}

static sofab_ret_t decode (msg_t *m, const uint8_t *buf, size_t len)
{
    struct { sofab_istream_t ctx; sofab_object_decoder_t decoder[3]; } d;
    memset(&d, 0, sizeof(d));
    d.decoder[0].info  = &msg_info;
    d.decoder[0].dst   = (uint8_t *)m;
    d.decoder[0].depth = 2;
    sofab_istream_init(&d.ctx, sofab_object_field_cb, &d.decoder[0]);
    return sofab_istream_feed(&d.ctx, buf, len);
}

static void fresh (msg_t *m)
{
    memset(m, 0xA5, sizeof(*m));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_object_init(&msg_info, m));
}

static void test_defaults_seeded_and_omitted (void)
{
    msg_t m;
    uint8_t out[64];
    fresh(&m);
    TEST_ASSERT_EQUAL_UINT8(2, m.ports_len);
    TEST_ASSERT_EQUAL_UINT8(80, m.ports[0]);
    TEST_ASSERT_EQUAL_UINT8(3, m.tls.version);
    TEST_ASSERT_EQUAL_STRING("x", m.tls.name);
    TEST_ASSERT_EQUAL(0, m.un.which);
    TEST_ASSERT_EQUAL(0, m.un.u.num);
    TEST_ASSERT_EQUAL_size_t(0, encode(&m, out, sizeof(out)));
}

static void test_struct_and_union_roundtrip (void)
{
    msg_t m, back;
    uint8_t out[64];
    size_t n;
    fresh(&m);
    m.ports_len = 1;
    m.tls.version = 0;
    m.un.which = 1;
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_object_init(&tls_info, &m.un.u.tls));
    n = encode(&m, out, sizeof(out));

    /* ports [80]; tls { version 0 }; un { tls {} } -- the held option is framed */
    static const uint8_t expect[] = {
        0x03, 0x01, 0x50,  0x0E, 0x00, 0x00, 0x07,  0x16, 0x0E, 0x07, 0x07 };
    TEST_ASSERT_EQUAL_size_t(sizeof(expect), n);
    TEST_ASSERT_EQUAL_MEMORY(expect, out, n);

    fresh(&back);
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, decode(&back, out, n));
    TEST_ASSERT_EQUAL_UINT8(1, back.ports_len);
    TEST_ASSERT_EQUAL_UINT8(0, back.tls.version);
    TEST_ASSERT_EQUAL_STRING("x", back.tls.name);
    TEST_ASSERT_EQUAL_MESSAGE(1, back.un.which, "decode must still record the union's tag");
    TEST_ASSERT_EQUAL_UINT8_MESSAGE(3, back.un.u.tls.version, "an option switched to starts at its default");
}

static void test_struct_reopen_merges_and_unknown_id_skipped (void)
{
    /* tls { version 5 }, unknown id 9 in it, then tls { name "q" } */
    static const uint8_t wire[] = {
        0x0E, 0x00, 0x05, 0x48, 0x01, 0x07,  0x0E, 0x0A, 0x0A, 'q', 0x07 };
    msg_t m;
    fresh(&m);
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, decode(&m, wire, sizeof(wire)));
    TEST_ASSERT_EQUAL_UINT8(5, m.tls.version);
    TEST_ASSERT_EQUAL_STRING("q", m.tls.name);
}

int main (void)
{
    UNITY_BEGIN();
    RUN_TEST(test_defaults_seeded_and_omitted);
    RUN_TEST(test_struct_and_union_roundtrip);
    RUN_TEST(test_struct_reopen_merges_and_unknown_id_skipped);
    return UNITY_END();
}
