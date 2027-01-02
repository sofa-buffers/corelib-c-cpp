/*!
 * @file test_object_no_defaults.c
 * @brief SofaBuffers C - Object API without default values.
 *
 * Linked with the library sources recompiled under SOFAB_DISABLE_OBJECT_DEFAULTS.
 * The switch removes the default images from object.c; every kind of field has to
 * start at zero or empty, be omitted there, and round-trip everywhere else.
 *
 * With SOFAB_TEST_IMAGE set to 1 ... 4 the file builds one of the descriptors that
 * carry an image. It must NOT compile then (ctest test_default_refused_*), and
 * without the switch it must (test_default_accepted_*).
 *
 * SPDX-License-Identifier: MIT
 */

#include "sofab/object.h"

#include <stddef.h>

#if defined(SOFAB_TEST_IMAGE)
typedef struct { uint8_t a; } small_t;
typedef struct { uint8_t len; char s[2][8]; } list_t;
typedef struct { list_t list; } lists_t;
typedef struct { sofab_object_descr_id_t which; union { uint8_t x; uint8_t y; } u; } pick_t;
extern const sofab_object_descr_field_t some_fields[];
extern const sofab_object_descr_t list_info;
static const small_t small_image = { 5 };
static const struct { uint8_t len; char s[1][8]; } list_image = { 1, { "a" } };
static const struct { sofab_object_descr_id_t which; } pick_image = { 1 };
const void *const used[] = { &small_image, &list_image, &pick_image };
# if SOFAB_TEST_IMAGE == 1
const sofab_object_descr_t info = SOFAB_OBJECT_DESCR_WITH_DEFAULTS(some_fields, 1, NULL, 0, &small_image);
# elif SOFAB_TEST_IMAGE == 2
const sofab_object_descr_t info = SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS(some_fields, 1, NULL, 0, &small_image);
# elif SOFAB_TEST_IMAGE == 3
const sofab_object_descr_t info = SOFAB_OBJECT_DESCR_UNION(some_fields, 2, NULL, 0, &pick_image, pick_t, which);
# else
const sofab_object_descr_t *const nested[] = { &list_info, SOFAB_OBJECT_DEFAULT_IMAGE(list_image) };
const sofab_object_descr_field_t fields[] = {
    SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE(0, lists_t, list, 0, list_image) };
# endif

#else /* the suite */

#include "unity.h"

#include <string.h>

#if !defined(SOFAB_DISABLE_OBJECT_DEFAULTS)
# error "this suite is about the build without default values"
#endif

void setUp (void) {}
void tearDown (void) {}

typedef struct { uint16_t x; char name[8]; } point_t;
static const sofab_object_descr_field_t point_fields[] = {
    SOFAB_OBJECT_FIELD(0, point_t, x, SOFAB_OBJECT_FIELDTYPE_UNSIGNED),
    SOFAB_OBJECT_FIELD(1, point_t, name, SOFAB_OBJECT_FIELDTYPE_STRING),
};
static const sofab_object_descr_t point_info = SOFAB_OBJECT_DESCR(point_fields, 2, NULL, 0);

/* union { num u16 @0, point @1 } */
typedef struct { sofab_object_descr_id_t which; union { uint16_t num; point_t point; } u; } un_t;
static const sofab_object_descr_field_t un_fields[] = {
    SOFAB_OBJECT_FIELD(0, un_t, u.num, SOFAB_OBJECT_FIELDTYPE_UNSIGNED),
    SOFAB_OBJECT_FIELD_SEQUENCE(1, un_t, u.point, SOFAB_OBJECT_FIELDTYPE_SEQUENCE, 0),
};
static const sofab_object_descr_t *const un_nested[] = { &point_info };
static const sofab_object_descr_t un_info =
    SOFAB_OBJECT_DESCR_UNION(un_fields, 2, un_nested, 1, NULL, un_t, which);

typedef struct { uint8_t len; char s[3][8]; } names_t;
static const sofab_object_descr_field_t names_fields[] = {
    SOFAB_OBJECT_FIELD(0, names_t, s[0], SOFAB_OBJECT_FIELDTYPE_STRING),
    SOFAB_OBJECT_FIELD(1, names_t, s[1], SOFAB_OBJECT_FIELDTYPE_STRING),
    SOFAB_OBJECT_FIELD(2, names_t, s[2], SOFAB_OBJECT_FIELDTYPE_STRING),
};
static const sofab_object_descr_t names_info =
    SOFAB_OBJECT_DESCR_SEQ_SIZED(names_fields, 3, NULL, 0, names_t, len);

typedef struct {
    int32_t  i;
    char     text[8];
    uint8_t  data_len;
    uint8_t  data[4];
    uint8_t  ports_len;
    uint8_t  ports[4];
    point_t  point;
    un_t     un;
    names_t  names;
} msg_t;
static const sofab_object_descr_field_t msg_fields[] = {
    SOFAB_OBJECT_FIELD(0, msg_t, i, SOFAB_OBJECT_FIELDTYPE_SIGNED),
    SOFAB_OBJECT_FIELD(1, msg_t, text, SOFAB_OBJECT_FIELDTYPE_STRING),
    SOFAB_OBJECT_FIELD_BLOB_SIZED(2, msg_t, data, data_len),
    SOFAB_OBJECT_FIELD_ARRAY_SIZED(3, msg_t, ports, ports_len, SOFAB_OBJECT_FIELDTYPE_ARRAY_UNSIGNED),
    SOFAB_OBJECT_FIELD_SEQUENCE(4, msg_t, point, SOFAB_OBJECT_FIELDTYPE_SEQUENCE, 0),
    SOFAB_OBJECT_FIELD_SEQUENCE(5, msg_t, un, SOFAB_OBJECT_FIELDTYPE_SEQUENCE, 1),
    SOFAB_OBJECT_FIELD_SEQUENCE(6, msg_t, names, SOFAB_OBJECT_FIELDTYPE_SEQUENCE, 2),
};
static const sofab_object_descr_t *const msg_nested[] = { &point_info, &un_info, &names_info };
static const sofab_object_descr_t msg_info = SOFAB_OBJECT_DESCR(msg_fields, 7, msg_nested, 3);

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

static void test_everything_starts_empty_and_is_omitted (void)
{
    msg_t m;
    uint8_t out[64];
    fresh(&m);
    TEST_ASSERT_EQUAL_INT32(0, m.i);
    TEST_ASSERT_EQUAL_STRING("", m.text);
    TEST_ASSERT_EQUAL_UINT8(0, m.data_len);
    TEST_ASSERT_EQUAL_UINT8(0, m.ports_len);
    TEST_ASSERT_EQUAL_UINT16(0, m.point.x);
    TEST_ASSERT_EQUAL(0, m.un.which);
    TEST_ASSERT_EQUAL_UINT16(0, m.un.u.num);
    TEST_ASSERT_EQUAL_UINT8(0, m.names.len);
    TEST_ASSERT_EQUAL_size_t(0, encode(&m, out, sizeof(out)));
}

static void test_every_kind_roundtrips (void)
{
    msg_t m, back;
    uint8_t out[64];
    size_t n;
    fresh(&m);
    m.i = -1;
    strcpy(m.text, "t");
    m.data_len = 2;              /* two zero bytes: not the empty blob */
    m.ports_len = 1;             /* [0]: not the empty array */
    m.point.x = 3;
    m.un.which = 1;              /* held, and at its default: framed */
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_object_init(&point_info, &m.un.u.point));
    m.names.len = 2;             /* ["", "b"] */
    strcpy(m.names.s[1], "b");
    n = encode(&m, out, sizeof(out));

    static const uint8_t expect[] = {
        0x01, 0x01,  0x0A, 0x0A, 't',  0x12, 0x13, 0x00, 0x00,  0x1B, 0x01, 0x00,
        0x26, 0x00, 0x03, 0x07,  0x2E, 0x0E, 0x07, 0x07,  0x36, 0x0A, 0x0A, 'b', 0x07 };
    TEST_ASSERT_EQUAL_size_t(sizeof(expect), n);
    TEST_ASSERT_EQUAL_MEMORY(expect, out, n);

    fresh(&back);
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, decode(&back, out, n));
    TEST_ASSERT_EQUAL_INT32(-1, back.i);
    TEST_ASSERT_EQUAL_STRING("t", back.text);
    TEST_ASSERT_EQUAL_UINT8(2, back.data_len);
    TEST_ASSERT_EQUAL_UINT8(1, back.ports_len);
    TEST_ASSERT_EQUAL_UINT16(3, back.point.x);
    TEST_ASSERT_EQUAL(1, back.un.which);
    TEST_ASSERT_EQUAL_UINT8(2, back.names.len);
    TEST_ASSERT_EQUAL_STRING("", back.names.s[0]);
    TEST_ASSERT_EQUAL_STRING("b", back.names.s[1]);
    TEST_ASSERT_EQUAL_size_t(n, encode(&back, out, sizeof(out)));
    TEST_ASSERT_EQUAL_MEMORY(expect, out, n);
}

int main (void)
{
    UNITY_BEGIN();
    RUN_TEST(test_everything_starts_empty_and_is_omitted);
    RUN_TEST(test_every_kind_roundtrips);
    return UNITY_END();
}
#endif /* defined(SOFAB_TEST_IMAGE) */
