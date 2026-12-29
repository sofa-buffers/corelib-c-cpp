/*!
 * @file test_istream.h
 * @brief SofaBuffers test for input stream C API
 *
 * SPDX-License-Identifier: MIT
 */

#include "sofab/istream.h"
#include "sofab/ostream.h"

#include "unity.h"

#include <string.h>
#include <stdio.h>
#include <float.h>
#include <math.h>


/*****************************************************************************/
/* tests */
/*****************************************************************************/

typedef enum
{
    FIELD_TYPE_INT8,
    FIELD_TYPE_INT8U,
    FIELD_TYPE_INT16,
    FIELD_TYPE_INT16U,
    FIELD_TYPE_INT32,
    FIELD_TYPE_INT32U,
    FIELD_TYPE_INT64,
    FIELD_TYPE_INT64U,
    FIELD_TYPE_FP32,
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    FIELD_TYPE_FP64,
#endif
    FIELD_TYPE_STRING,
    FIELD_TYPE_BLOB,
    FIELD_TYPE_BOOLEAN,
    FIELD_TYPE_ARRAY_INT8,
    FIELD_TYPE_ARRAY_INT8U,
    FIELD_TYPE_ARRAY_INT16,
    FIELD_TYPE_ARRAY_INT16U,
    FIELD_TYPE_ARRAY_INT32,
    FIELD_TYPE_ARRAY_INT32U,
    FIELD_TYPE_ARRAY_INT64,
    FIELD_TYPE_ARRAY_INT64U,
    FIELD_TYPE_ARRAY_BOOLEAN,
    FIELD_TYPE_ARRAY_FP32,
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    FIELD_TYPE_ARRAY_FP64,
#endif
    FIELD_TYPE_UNSIGNED_ERROR,
    FIELD_TYPE_SIGNED_ERROR,
    FIELD_TYPE_FP32_ERROR,
} field_type_t;

typedef struct
{
    sofab_id_t expected_id;
    field_type_t target_type;
    void *target_ptr;
    size_t target_size;
    size_t field_size;
    size_t field_count;
    int calls;
} test_single_field_t;

static void _single_field_callback(sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    test_single_field_t *test = (test_single_field_t *)usrptr;
    if (test == NULL)
    {
        return;
    }

    test->field_size = size;
    test->field_count = count;
    test->calls++;

    if (id != test->expected_id)
    {
        return;
    }

    switch (test->target_type)
    {
        case FIELD_TYPE_INT8:
            sofab_istream_read_i8(ctx, (int8_t *)test->target_ptr);
            break;
        case FIELD_TYPE_INT8U:
            sofab_istream_read_u8(ctx, (uint8_t *)test->target_ptr);
            break;
        case FIELD_TYPE_INT16:
            sofab_istream_read_i16(ctx, (int16_t *)test->target_ptr);
            break;
        case FIELD_TYPE_INT16U:
            sofab_istream_read_u16(ctx, (uint16_t *)test->target_ptr);
            break;
        case FIELD_TYPE_INT32:
            sofab_istream_read_i32(ctx, (int32_t *)test->target_ptr);
            break;
        case FIELD_TYPE_INT32U:
            sofab_istream_read_u32(ctx, (uint32_t *)test->target_ptr);
            break;
        case FIELD_TYPE_INT64:
            sofab_istream_read_i64(ctx, (int64_t *)test->target_ptr);
            break;
        case FIELD_TYPE_INT64U:
            sofab_istream_read_u64(ctx, (uint64_t *)test->target_ptr);
            break;
        case FIELD_TYPE_FP32:
            sofab_istream_read_fp32(ctx, (float *)test->target_ptr);
            break;
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
        case FIELD_TYPE_FP64:
            sofab_istream_read_fp64(ctx, (double *)test->target_ptr);
            break;
#endif
        case FIELD_TYPE_STRING:
            sofab_istream_read_string(ctx, (char *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_BLOB:
            sofab_istream_read_blob(ctx, (uint8_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_BOOLEAN:
            sofab_istream_read_bool(ctx, (bool *)test->target_ptr);
            break;
        case FIELD_TYPE_ARRAY_BOOLEAN:
            sofab_istream_read_array_of_bool(ctx, (bool *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_INT8:
            sofab_istream_read_array_of_i8(ctx, (int8_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_INT8U:
            sofab_istream_read_array_of_u8(ctx, (uint8_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_INT16:
            sofab_istream_read_array_of_i16(ctx, (int16_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_INT16U:
            sofab_istream_read_array_of_u16(ctx, (uint16_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_INT32:
            sofab_istream_read_array_of_i32(ctx, (int32_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_INT32U:
            sofab_istream_read_array_of_u32(ctx, (uint32_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_INT64:
            sofab_istream_read_array_of_i64(ctx, (int64_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_INT64U:
            sofab_istream_read_array_of_u64(ctx, (uint64_t *)test->target_ptr, test->target_size);
            break;
        case FIELD_TYPE_ARRAY_FP32:
            sofab_istream_read_array_of_fp32(ctx, (float *)test->target_ptr, test->target_size);
            break;
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
        case FIELD_TYPE_ARRAY_FP64:
            sofab_istream_read_array_of_fp64(ctx, (double *)test->target_ptr, test->target_size);
            break;
#endif
        case FIELD_TYPE_UNSIGNED_ERROR:
            sofab_istream_read_field(ctx, test->target_ptr, 5 /* invalid size */,
                SOFAB_ISTREAM_OPT_FIELDTYPE(SOFAB_TYPE_VARINT_UNSIGNED));
            break;
        case FIELD_TYPE_SIGNED_ERROR:
            sofab_istream_read_field(ctx, test->target_ptr, 5 /* invalid size */,
                SOFAB_ISTREAM_OPT_FIELDTYPE(SOFAB_TYPE_VARINT_SIGNED));
            break;
        case FIELD_TYPE_FP32_ERROR:
            sofab_istream_read_field(ctx, test->target_ptr, 3 /* invalid size */,
                SOFAB_ISTREAM_OPT_FIELDTYPE(SOFAB_TYPE_FIXLEN) |
                SOFAB_ISTREAM_OPT_FIXLENTYPE(SOFAB_FIXLENTYPE_FP32));
            break;
    }
}

static void test_init (void)
{
    int usrdata = 0;

    sofab_istream_t ctx;

    sofab_istream_init(&ctx, _single_field_callback, &usrdata);
    TEST_ASSERT_EQUAL_PTR_MESSAGE(_single_field_callback, ctx.decoder->field_callback, "decoder->field_callback != _single_field_callback");
    TEST_ASSERT_EQUAL_PTR_MESSAGE(&usrdata, ctx.decoder->usrptr, "decoder->usrptr != &usrdata");
}

static void test_feed_buffer (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0x7F};

    uint8_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT8U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(127, value);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_feed_buffer_stream (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x62, 0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x43, 0x6F, 0x75, 0x63, 0x68, 0x21};

    char value[16] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_STRING,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);

    // Fed one byte at a time, every byte before the last ends mid-field, so the
    // decoder reports INCOMPLETE (a valid partial decode, not an error). The
    // final byte lands on the field boundary and returns OK.
    for (size_t i = 0; i < sizeof(buffer); i++)
    {
        ret = sofab_istream_feed(&ctx, &buffer[i], 1);
        if (i + 1 < sizeof(buffer))
            TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
        else
            TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    }
    TEST_ASSERT_EQUAL_STRING("Hello Couch!", value);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

/* MESSAGE_SPEC §7.3: a field whose wire type contradicts the type the callback
 * bound carries no value for that target, so it is skipped like an unknown id.
 * The decode succeeds, the destination keeps the value it had, and the skip is
 * counted so a reader can tell that the two sides disagree about the id. */

static void test_wiretype_varint_for_fp32_skipped (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_FP32, // wire carries a varint, the read binds fp32
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL_UINT64(0x55, value);
#if SOFAB_SKIP_COUNTER
    TEST_ASSERT_EQUAL_UINT8(1, sofab_istream_skipped(&ctx));
#endif
}

static void test_wiretype_array_for_string_skipped (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x04, 0x05, 0x01, 0x03, 0x05, 0xFF, 0x01, 0xFE, 0x01};

    uint8_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_STRING, // wire carries an i8 array, the read binds string
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL_UINT8(0x55, value);
#if SOFAB_SKIP_COUNTER
    TEST_ASSERT_EQUAL_UINT8(1, sofab_istream_skipped(&ctx));
#endif
}

static void test_wiretype_string_for_u8_skipped (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x62, 0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x43, 0x6F, 0x75, 0x63, 0x68, 0x21};

    uint8_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT8U, // wire carries a string, the read binds u8
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL_UINT8(0x55, value);
#if SOFAB_SKIP_COUNTER
    TEST_ASSERT_EQUAL_UINT8(1, sofab_istream_skipped(&ctx));
#endif
}

typedef struct
{
    uint8_t a;
    uint8_t b;
} test_two_fields_t;

static void _two_fields_callback (
    sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    test_two_fields_t *out = (test_two_fields_t *)usrptr;

    switch (id)
    {
        case 0:
            sofab_istream_read_u8(ctx, &out->a);
            break;
        case 1:
            sofab_istream_read_u8(ctx, &out->b);
            break;
        default:
            break;
    }
}

static void test_wiretype_skip_resyncs (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /* id 0: string "Hi" (the read binds u8 -> skipped)
     * id 1: unsigned varint 42 (must still decode: the skip consumed exactly
     *       the contradicting field and not a byte more) */
    const uint8_t buffer[] = {0x02, 0x12, 0x48, 0x69, 0x08, 0x2A};

    test_two_fields_t out = {0, 0};

    sofab_istream_init(&ctx, _two_fields_callback, &out);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(0, out.a);
    TEST_ASSERT_EQUAL_UINT8(42, out.b);
#if SOFAB_SKIP_COUNTER
    TEST_ASSERT_EQUAL_UINT8(1, sofab_istream_skipped(&ctx));
#endif
}

static sofab_istream_decoder_t _wiretype_child_decoder;
static int _wiretype_child_calls;

static void _wiretype_child_callback (
    sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)ctx;
    (void)id;
    (void)size;
    (void)count;
    (void)usrptr;

    _wiretype_child_calls++;
}

static void _sequence_for_scalar_callback (
    sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    test_two_fields_t *out = (test_two_fields_t *)usrptr;

    switch (id)
    {
        case 0:
            sofab_istream_read_sequence(
                ctx, &_wiretype_child_decoder, _wiretype_child_callback, NULL);
            break;
        case 1:
            sofab_istream_read_u8(ctx, &out->b);
            break;
        default:
            break;
    }
}

static void test_wiretype_sequence_for_scalar_pops_decoder (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /* id 0: unsigned varint 5, but the callback opens a sequence for it. Reading
     * a sequence is the one read that pushes a decoder onto the chain, so the
     * skip has to pop it again -- otherwise every later field would be delivered
     * to the child callback, whose decoder the caller considers finished (and
     * which is typically a local). id 1 must arrive at the top-level callback. */
    const uint8_t buffer[] = {0x00, 0x05, 0x08, 0x2A};

    test_two_fields_t out = {0, 0};
    _wiretype_child_calls = 0;

    sofab_istream_init(&ctx, _sequence_for_scalar_callback, &out);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_INT(0, _wiretype_child_calls);
    TEST_ASSERT_EQUAL_UINT8(42, out.b);
#if SOFAB_SKIP_COUNTER
    TEST_ASSERT_EQUAL_UINT8(1, sofab_istream_skipped(&ctx));
#endif
}

static void test_usage_invalid_target_len_varint_unsigned (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_UNSIGNED_ERROR, // invalid size test
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_ARGUMENT, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_usage_invalid_target_len_varint_signed (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x01, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};

    int64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_SIGNED_ERROR, // invalid size test
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_ARGUMENT, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_read_nothing (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x62, 0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x43, 0x6F, 0x75, 0x63, 0x68, 0x21};

    sofab_istream_init(&ctx, _single_field_callback, NULL);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
}

static void test_id_max (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0xF8, 0xFF, 0xFF, 0xFF, 0x3F, 0x00};

    uint8_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = SOFAB_ID_MAX,
        .target_type = FIELD_TYPE_INT8U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(0, value);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_invalid_id_overflow (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0xF8, 0xFF, 0xFF, 0xFF, 0x7F, 0x00};

    uint8_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = SOFAB_ID_MAX,
        .target_type = FIELD_TYPE_INT8U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(0, test.calls); // due to id overflow, callback is not called
}

static void test_msg_invalid_varint_unsigned_varint_overflow (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF /* error */, 0x01};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_invalid_varint_signed_varint_overflow (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x01, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF /* error */, 0x01};

    int64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_invalid_fixlen_length_varint_overflow (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x02,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF /* error */, 0x01,
        0x56, 0x0E, 0x49, 0x40};

    float value = 0.0f;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_FP32,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(0, test.calls); // due to fixlen lenght overflow, callback is not called
}

static void test_msg_invalid_fixlen_length_limit_overflow (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x02,
        0xF8, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x03,
        0x56, 0x0E, 0x49, 0x40};

    float value = 0.0f;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_FP32,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(0, test.calls); // due to fixlen length > SOFAB_FIXLEN_MAX, callback is not called
}

static void test_msg_invalid_array_count_varint_overflow (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x04,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF /* error */, 0x01,
        0x53};

    int8_t value[128] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(0, test.calls); // due to array count overflow, callback is not called
}

static void test_msg_invalid_array_count_limit_overflow (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x04,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01,
        0x53};

    int8_t value[128] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(0, test.calls); // due to array count > SOFAB_ARRAY_MAX, callback is not called
}

static void test_msg_array_count_zero_signed (void)
{
    // §4.7: a zero-count signed-int array is well-formed: [hdr][count=0].
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x04, 0x00};

    int8_t value[1] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8,
        .target_ptr = &value,
        .target_size = 0, // bind a zero-length destination to match the wire count
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL(0, test.field_count);
}

static void test_msg_array_count_zero_unsigned (void)
{
    // §4.7: a zero-count unsigned-int array is well-formed: [hdr][count=0].
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x03, 0x00};

    uint8_t value[1] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8U,
        .target_ptr = &value,
        .target_size = 0,
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL(0, test.field_count);
}

static void test_msg_array_count_zero_fixlen (void)
{
    // §4.8: a zero-count fixlen array carries its fixlen_word (element subtype)
    // but no payload: [hdr][count=0][fixlen_word]. The callback fires with the
    // fp32 subtype, count 0.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x05, 0x00, 0x20}; // fixlen_word 0x20 = (4<<3)|fp32

    float value[1] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP32,
        .target_ptr = &value,
        .target_size = 0,
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL(0, test.field_count);
}

static void test_msg_array_count_zero_resumes_next_field (void)
{
    // A zero-count array must not desync the decoder: a following field
    // decodes normally.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    // field 0: zero-count signed array [0x04][0x00]
    // field 1: unsigned varint id=1, value=42 [0x08][0x2A]
    const uint8_t buffer[] = {0x04, 0x00, 0x08, 0x2A};

    uint32_t value = 0;
    test_single_field_t test =
    {
        .expected_id = 1,
        .target_type = FIELD_TYPE_INT32U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(2, test.calls); // both fields delivered
    TEST_ASSERT_EQUAL_UINT32(42, value);
}

static void test_msg_invalid_array_fixlen_type (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x05, 0x05, 0x27 /* invalid fixlen type 0x7 */, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x40, 0x00,
        0x00, 0x40, 0x40, 0xFF, 0xFF, 0x7F, 0xFF, 0xFF, 0xFF, 0x7F, 0x7F};

    float value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP32,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(0, test.calls); // due to invalid fixlen type, callback is not called
}

static void test_msg_invalid_array_fixlen_string_blob_subtype (void)
{
    // MESSAGE_SPEC §4.8: a fixlen ARRAY may only carry fp32/fp64 elements. A
    // string(2)/blob(3) element subtype is malformed and must be rejected on the
    // element word - INVALID, never INCOMPLETE (§5.2), even when the payload is
    // truncated (issue #89 / F-0014; the array analogue of #82's scalar fix).
    // Header 0x05 = FIXLENARRAY id 0; count 5; element word (4 << 3) | subtype.
    const uint8_t subtypes[] = {0x02 /* string */, 0x03 /* blob */};

    for (size_t i = 0; i < sizeof(subtypes); i++)
    {
        sofab_istream_t ctx;
        sofab_ret_t ret;
        const uint8_t buffer[] = {0x05, 0x05, (uint8_t)((4 << 3) | subtypes[i]) /* truncated */};

        float value[5] = {0};
        test_single_field_t test =
        {
            .expected_id = 0,
            .target_type = FIELD_TYPE_ARRAY_FP32,
            .target_ptr = &value,
            .target_size = sizeof(value) / sizeof(value[0]),
            .calls = 0
        };

        sofab_istream_init(&ctx, _single_field_callback, &test);
        ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
        TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
        // subtype is rejected on the element word, before the callback fires
        TEST_ASSERT_EQUAL_UINT8(0, test.calls);
    }
}

static void test_msg_invalid_target_len_fixlen (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x20, 0x56, 0x0E, 0x49, 0x40};

    float value = 0.0f;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_FP32_ERROR, // invalid size test
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_invalid_target_len_fixlen_string (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x62, 0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x43, 0x6F, 0x75, 0x63, 0x68, 0x21};

    char value[12] = {0}; // "Hello Couch!\0" needs 13 bytes
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_STRING,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_invalid_target_array_count_too_small (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x04, 0x05, 0x01, 0x03, 0x05, 0xFF, 0x01, 0xFE, 0x01};

    int8_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8,
        .target_ptr = &value,
        .target_size = 2, // smaller than the 5 elements in the message
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_target_array_partial_fill (void)
{
    // §3 / §4.7: the wire carries the ACTUAL element count (0..N); a bound
    // destination declares its capacity N. A wire count below capacity is a
    // valid partial array: it decodes into the leading slots and the trailing
    // slots are the element default (zero) per §3 - the decoder clears them even
    // over a pre-set sentinel (here 0xAA), so no stale image leaks past the wire.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x04, 0x05, 0x01, 0x03, 0x05, 0xFF, 0x01, 0xFE, 0x01};

    int8_t value[10];
    memset(value, (int)0xAA, sizeof(value));
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8,
        .target_ptr = &value,
        .target_size = 10, // capacity larger than the 5 elements on the wire
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL(5, test.field_count); // the wire count, not the capacity

    // leading 5 slots hold the decoded values ...
    const int8_t expected[] = {-1, -2, -3, INT8_MIN, INT8_MAX};
    TEST_ASSERT_EQUAL_INT8_ARRAY(expected, value, 5);
    // ... the remaining 5 are cleared to the element default (zero), not the
    // sentinel (MESSAGE_SPEC §3: materialize exactly N elements).
    for (size_t i = 5; i < 10; i++)
    {
        TEST_ASSERT_EQUAL_INT8(0, value[i]);
    }
}

static void test_msg_target_array_empty_into_sized_buffer (void)
{
    // An explicit empty integer array (wire count 0) is valid against a
    // non-empty destination: it is present with count 0, so every slot is the
    // element default (zero) per §3 - distinct from an absent field, which would
    // keep the destination's init/default image.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x03, 0x00}; // unsigned array id=0, count=0

    uint8_t value[4];
    memset(value, 0xAA, sizeof(value));
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8U,
        .target_ptr = &value,
        .target_size = sizeof(value), // capacity 4, wire count 0
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL(0, test.field_count);
    for (size_t i = 0; i < sizeof(value); i++)
    {
        TEST_ASSERT_EQUAL_UINT8(0, value[i]);
    }
}

static void test_msg_target_array_fixlen_empty_into_sized_buffer (void)
{
    // §4.8: an explicit empty fixlen array (wire count 0) still carries its
    // fixlen_word, then no payload. It is present with count 0 against a
    // non-empty fp32 destination, so every slot is cleared to the element
    // default (zero) per §3.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x05, 0x00, 0x20}; // fp32 array id=0, count=0, fixlen_word

    float value[3] = {1.0f, 2.0f, 3.0f};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP32,
        .target_ptr = &value,
        .target_size = 3, // capacity 3, wire count 0
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, value[0]);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, value[1]);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, value[2]);
}

static void test_msg_target_array_fixlen_partial_fill (void)
{
    // A partially filled fixlen array (wire count 2 < capacity 4) decodes into
    // the leading slots; the trailing slots are cleared to the element default
    // (zero) per §3, even over a pre-set sentinel.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    // fp32 array id=0, count=2, fixlen_word 0x20, then 1.0f and 2.0f (little-endian)
    const uint8_t buffer[] = {
        0x05, 0x02, 0x20,
        0x00, 0x00, 0x80, 0x3F,  // 1.0f
        0x00, 0x00, 0x00, 0x40}; // 2.0f

    float value[4] = {9.0f, 9.0f, 9.0f, 9.0f};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP32,
        .target_ptr = &value,
        .target_size = 4, // capacity 4, wire count 2
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL(2, test.field_count);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, value[0]);
    TEST_ASSERT_EQUAL_FLOAT(2.0f, value[1]);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, value[2]); // cleared to element default
    TEST_ASSERT_EQUAL_FLOAT(0.0f, value[3]); // cleared to element default
}

static void test_msg_invalid_target_array_fixlen_count_too_small (void)
{
    // Over-count is still rejected on the fixlen path: a wire count larger than
    // the destination capacity would overflow the buffer (generator#100 direction).
    sofab_istream_t ctx;
    sofab_ret_t ret;
    // fp32 array id=0, count=3, fixlen_word 0x20, then three fp32 values
    const uint8_t buffer[] = {
        0x05, 0x03, 0x20,
        0x00, 0x00, 0x80, 0x3F,
        0x00, 0x00, 0x00, 0x40,
        0x00, 0x00, 0x40, 0x40};

    float value[2] = {0}; // capacity 2, smaller than the 3 elements on the wire
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP32,
        .target_ptr = &value,
        .target_size = 2,
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

/*****************************************************************************/
/* three-valued decode outcome (MESSAGE_SPEC §7)                             */
/*                                                                           */
/* Truncated input ends INCOMPLETE - a valid but partial decode, distinct    */
/* from a complete message (OK) and from a malformed one (INVALID_MSG). The  */
/* decoder never silently accepts a partial tail, and never rejects it.      */
/*****************************************************************************/

static void test_msg_incomplete_dangling_varint (void)
{
    // A lone 0x80: the field-header varint has its continuation bit set but no
    // terminating byte follows. The header is still open -> INCOMPLETE (neither
    // a complete boundary nor a malformed message).
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x80};

    sofab_istream_init(&ctx, _single_field_callback, NULL);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
}

static void test_msg_incomplete_partial_value_varint (void)
{
    // header 0x00 (id 0, unsigned varint) completes, then a value byte 0x80
    // whose continuation bit is set with no terminator -> mid-value INCOMPLETE.
    // The field callback has already fired for the completed header.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0x80};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_incomplete_truncated_fixlen (void)
{
    // A string field declares 12 payload bytes (fixlen_word 0x62 = (12<<3)|string)
    // but only 3 are provided: the fixlen payload is shorter than declared, so
    // the decode ends inside the field -> INCOMPLETE.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x62, 0x48, 0x65, 0x6C}; // hdr, len|string, "Hel"

    char value[16] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_STRING,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_invalid_varint_over_64bit (void)
{
    // A varint wider than the 64-bit value type is malformed regardless of what
    // follows: it must be INVALID, never INCOMPLETE. Ten 0x80 groups carry 70
    // bits with the continuation bit still set, so the value overflows the type
    // width. (Contrast test_msg_incomplete_dangling_varint: same open-continuation
    // shape, but there the accumulated width still fits.)
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x00,
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, /* 70 bits */
        0x01};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

/*****************************************************************************/
/* CORELIB_PLAN §4.1 / §5.2: the overlong-varint verdict is due on the tenth  */
/* byte (issue #116, Crucible F-0040).                                       */
/*                                                                           */
/* §4.1 makes both overlong tests properties of the ENCODING: a varint is     */
/* INVALID iff it is longer than ten bytes, or a payload bit lands at bit     */
/* position >= 64. A continuation flag on the tenth byte already demands an   */
/* eleventh, so the encoding is overlong at that point — and §5.2 gives       */
/* INVALID precedence over INCOMPLETE for input that is malformed             */
/* independently of any bytes that might follow. Waiting for the eleventh     */
/* byte (which may never arrive) and answering INCOMPLETE — "feed me more" —  */
/* is the one outcome ruled out.                                             */
/*                                                                           */
/* Every varint-decoding state funnels through the same preamble, so the      */
/* cases below walk the field-header, value, fixlen_word and array-count      */
/* positions, plus the controls that pin the boundary from both sides.        */
/*****************************************************************************/

static void test_msg_invalid_varint_ten_continuation_bytes (void)
{
    // THE regression vector: ten varint bytes at the field-header position, every
    // one with the continuation flag set. No eleventh byte follows, and none may:
    // the encoding is already longer than the ten bytes §4.1 allows -> INVALID.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80};

    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = NULL,
        .target_size = 0,
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    // the header never completed, so no field was ever announced
    TEST_ASSERT_EQUAL_UINT8(0, test.calls);
}

static void test_msg_invalid_varint_ten_continuation_bytes_bytewise (void)
{
    // Chunked equivalence (CORELIB_PLAN §7.2): fed one byte at a time the verdict
    // must be identical AND arrive on the same byte. The first nine bytes still
    // leave a varint that a tenth byte could legally terminate -> INCOMPLETE; the
    // tenth settles it -> INVALID. This is the assertion the one-shot feed cannot
    // make, and the one that fails when the width guard is evaluated only on entry.
    sofab_istream_t ctx;
    const uint8_t buffer[] = {
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80};

    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = NULL,
        .target_size = 0,
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    for (size_t i = 0; i < sizeof(buffer); i++)
    {
        sofab_ret_t ret = sofab_istream_feed(&ctx, &buffer[i], 1);
        if (i + 1 < sizeof(buffer))
            TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
        else
            TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    }
    TEST_ASSERT_EQUAL_UINT8(0, test.calls);
}

static void test_msg_incomplete_nine_continuation_bytes (void)
{
    // The near-boundary control that proves the guard is not one byte too early:
    // nine continuation bytes carry 63 bits, and a tenth byte of 0x00 or 0x01
    // would still complete a legal varint. More input can save this -> INCOMPLETE.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80};

    sofab_istream_init(&ctx, _single_field_callback, NULL);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
}

static void test_msg_invalid_varint_eleven_bytes (void)
{
    // Control: eleven varint bytes at the header position. Already rejected
    // before this fix (by the on-entry width guard) and still rejected after it,
    // only one byte earlier. Guards against a "fix" that moves the check instead
    // of adding one.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00};

    sofab_istream_init(&ctx, _single_field_callback, NULL);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
}

static void test_msg_valid_nonminimal_ten_byte_header_varint (void)
{
    // Control for §4.1's accept-and-normalize of non-minimal encodings: nine
    // continuation bytes then a terminating 0x00 is a legal ten-byte encoding of
    // 0 - i.e. field id 0, unsigned varint - followed by the value 1. Length
    // alone must never be a rejection; only the continuation flag ON the tenth
    // byte is.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00, 0x01};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT64(1, value);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_valid_ten_byte_varint_max_value (void)
{
    // Control: the largest valid ten-byte varint, 2^63, at a VALUE position. The
    // tenth byte terminates the encoding, so the accumulated shift reaching the
    // type width must NOT be rejected - the new guard has to sit after the
    // terminator branch, not before it.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x00,
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x01};

    uint64_t value = 0;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT64((uint64_t)1 << 63, value);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_invalid_varint_payload_bit_past_width (void)
{
    // Control for §4.1 condition (b), which is a separate test from the length:
    // the tenth byte terminates, but its payload 0x02 would place a bit at
    // position >= 64. The pre-accumulate spill check must still be the one that
    // fires; the new exit guard must not shadow or replace it.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x00,
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x02};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

static void test_msg_invalid_varint_ten_continuation_at_value (void)
{
    // Same defect at a VALUE position: header 0x00 (id 0, unsigned varint), then
    // ten continuation bytes and nothing more.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x00,
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
    TEST_ASSERT_EQUAL_UINT64(0x55, value);
}

static void test_msg_invalid_varint_ten_continuation_at_fixlen_word (void)
{
    // Same defect at a FIXLEN_WORD position (header 0x02 = id 0, fixlen). §5.2's
    // early-validation rule requires the verdict here, before any payload is
    // awaited - the decoder must not ask for the length's continuation.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x02,
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80};

    char value[16] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_STRING,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    // the fixlen_word never completed, so the size is unknown and nothing binds
    TEST_ASSERT_EQUAL_UINT8(0, test.calls);
}

static void test_msg_invalid_varint_ten_continuation_at_array_count (void)
{
    // Same defect at an ARRAY COUNT position (header 0x03 = id 0, array of
    // unsigned). Together with the header/value/fixlen cases this shows the fix
    // lands in the shared varint preamble and covers every decoder state.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x03,
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80};

    uint64_t value[4] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
    // the count never completed, so the array was never announced
    TEST_ASSERT_EQUAL_UINT8(0, test.calls);
}

static void test_msg_invalid_fixlen_fp32_wrong_width_truncated (void)
{
    // A fp32 field is always exactly 4 bytes on the wire. A declared width that is
    // not 4 can never become valid no matter what bytes follow, so it must be
    // INVALID - never INCOMPLETE - even when the payload is truncated (issue #82).
    // Header 0x02 = FIXLEN, id 0; fixlen_word = (declared_len << 3) | fp32(0).
    const uint8_t wrong_lengths[] = {1, 2, 3, 5, 6, 7};

    for (size_t i = 0; i < sizeof(wrong_lengths); i++)
    {
        sofab_istream_t ctx;
        sofab_ret_t ret;
        const uint8_t buffer[] = {0x02, (uint8_t)(wrong_lengths[i] << 3)};

        float value = 0.0f;
        test_single_field_t test =
        {
            .expected_id = 0,
            .target_type = FIELD_TYPE_FP32,
            .target_ptr = &value,
            .target_size = sizeof(value),
            .calls = 0
        };

        sofab_istream_init(&ctx, _single_field_callback, &test);
        ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
        TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
        // width is rejected at the field header, before the callback fires
        TEST_ASSERT_EQUAL_UINT8(0, test.calls);
    }
}

#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
static void test_msg_invalid_fixlen_fp64_wrong_width_truncated (void)
{
    // Same as above for fp64, which is always exactly 8 bytes on the wire (#82).
    // fixlen_word = (declared_len << 3) | fp64(1).
    const uint8_t wrong_lengths[] = {1, 2, 3, 4, 5, 6, 7, 9, 10, 11};

    for (size_t i = 0; i < sizeof(wrong_lengths); i++)
    {
        sofab_istream_t ctx;
        sofab_ret_t ret;
        const uint8_t buffer[] = {0x02, (uint8_t)((wrong_lengths[i] << 3) | 1)};

        double value = 0.0;
        test_single_field_t test =
        {
            .expected_id = 0,
            .target_type = FIELD_TYPE_FP64,
            .target_ptr = &value,
            .target_size = sizeof(value),
            .calls = 0
        };

        sofab_istream_init(&ctx, _single_field_callback, &test);
        ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
        TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
        TEST_ASSERT_EQUAL_UINT8(0, test.calls);
    }
}
#endif /* !defined(SOFAB_DISABLE_FP64_SUPPORT) */

static void test_msg_incomplete_fixlen_fp32_correct_width_truncated (void)
{
    // Control: a fp32 with the CORRECT declared width (4) but a truncated payload
    // is genuinely INCOMPLETE - the exact-width fix must not steal this case (#82).
    // fixlen_word 0x20 = (4 << 3) | fp32(0), then only 2 of 4 payload bytes.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x20, 0x00, 0x00};

    float value = 0.0f;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_FP32,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}

#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
static void test_msg_incomplete_fixlen_fp64_correct_width_truncated (void)
{
    // Control: a fp64 with the CORRECT declared width (8) but a truncated payload
    // stays INCOMPLETE (#82). fixlen_word 0x41 = (8 << 3) | fp64(1), then 3 of 8.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x41, 0x00, 0x00, 0x00};

    double value = 0.0;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_FP64,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
    TEST_ASSERT_EQUAL_UINT8(1, test.calls);
}
#endif /* !defined(SOFAB_DISABLE_FP64_SUPPORT) */

static void test_read_unsigned_min (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0x00};

    uint8_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT8U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(0, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_unsigned_max (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_signed_min (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};

    int64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_INT64(INT64_MIN, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_signed_max (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x01, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01};

    int64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT64(INT64_MAX, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_i8 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x01, 0xFE, 0x01};

    int8_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT8,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_INT8(0x7F, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_u8 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0x7F};

    uint8_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT8U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(0x7F, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_i16 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x01, 0xFE, 0x01};

    int16_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT16,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_INT16(0x7F, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_u16 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0x7F};

    uint16_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT16U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT16(0x7F, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_i32 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x01, 0xFE, 0x01};

    int32_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT32,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_INT32(0x7F, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_u32 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0x7F};

    uint32_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT32U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT32(0x7F, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_i64 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x01, 0xFE, 0x01};

    int64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_INT64(0x7F, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_u64 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0x7F};

    uint64_t value = 0x55;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT64(0x7F, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_boolean (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x00, 0x01};

    bool value = false;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_BOOLEAN,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(true, value);

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

/*
 * CORELIB_PLAN §4.4: a decoder reads *every* value other than 0 as true, the
 * value is normalized away, and a boolean carries no width bound -- so a value
 * that does not fit one byte is true, never INVALID.
 *
 * The destination is inspected through a character type on purpose. The point of
 * the normalization is that the bool object ends up holding a representation it
 * is allowed to have: a bool carrying the byte 2 has no value in C, and reading
 * it as a bool would be undefined -- which is exactly the state this asserts
 * against.
 */
static void test_read_boolean_tolerant (void)
{
    static const struct
    {
        const char *name;
        uint8_t buffer[12];
        size_t length;
        uint8_t expected;
    } cases[] =
    {
        { "0",      {0x00, 0x00}, 2, 0 },
        { "1",      {0x00, 0x01}, 2, 1 },
        { "2",      {0x00, 0x02}, 2, 1 },
        { "255",    {0x00, 0xFF, 0x01}, 3, 1 },
        { "256",    {0x00, 0x80, 0x02}, 3, 1 },
        { "2^64-1", {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                     0xFF, 0xFF, 0xFF, 0xFF, 0x01}, 11, 1 },
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        sofab_istream_t ctx;
        sofab_ret_t ret;
        uint8_t stored;

        bool value = !cases[i].expected;
        test_single_field_t test =
        {
            .expected_id = 0,
            .target_type = FIELD_TYPE_BOOLEAN,
            .target_ptr = &value,
            .target_size = sizeof(value),
            .calls = 0
        };

        sofab_istream_init(&ctx, _single_field_callback, &test);
        ret = sofab_istream_feed(&ctx, cases[i].buffer, cases[i].length);
        TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, ret, cases[i].name);

        memcpy(&stored, &value, 1);
        TEST_ASSERT_EQUAL_UINT8_MESSAGE(cases[i].expected, stored, cases[i].name);
        TEST_ASSERT_EQUAL(1, test.calls);
    }
}

#if !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
/* The array elements follow the same rule one level down (§4.4). */
static void test_read_array_of_boolean_tolerant (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /* id 0, VARINTARRAY_UNSIGNED, count 5: 0, 1, 2, 256, 2^64-1 */
    const uint8_t buffer[] =
    {
        0x03, 0x05,
        0x00,
        0x01,
        0x02,
        0x80, 0x02,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01
    };

    bool value[5] = { true, false, false, false, false };
    uint8_t stored[5];
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_BOOLEAN,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    memcpy(stored, value, sizeof(stored));
    const uint8_t expected[] = { 0, 1, 1, 1, 1 };
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, stored, sizeof(expected));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}
#endif /* !defined(SOFAB_DISABLE_ARRAY_SUPPORT) */

static void test_read_fp32 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x20, 0x56, 0x0E, 0x49, 0x40};

    float value = 0.0f;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_FP32,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_FLOAT(3.1415f, value);

    TEST_ASSERT_EQUAL(sizeof(value), test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_fp64 (void)
{
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x41, 0x00, 0x00, 0x00, 0x60, 0xFB, 0x21, 0x09, 0x40};

    double value = 0.0;
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_FP64,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_DOUBLE(3.141592653589793f, value);

    TEST_ASSERT_EQUAL(sizeof(value), test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
#endif
}

static void test_read_string (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x62, 0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x20, 0x43, 0x6F, 0x75, 0x63, 0x68, 0x21};

    char value[13] = {0}; // "Hello Couch!\0"
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_STRING,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_STRING("Hello Couch!", value);

    TEST_ASSERT_EQUAL(strlen(value), test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_string_empty (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x02};

    char value[] = {0x55, 0x55, 0x55, 0x55};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_STRING,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_STRING("", value);

    TEST_ASSERT_EQUAL(strlen(value), test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_blob (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x2B, 0x01, 0x02, 0x03, 0x04, 0x05};

    uint8_t value[16] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_BLOB,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const uint8_t expected[] = {0x01, 0x02, 0x03, 0x04, 0x05};
    TEST_ASSERT_EQUAL_MEMORY(expected, value, sizeof(expected));

    TEST_ASSERT_EQUAL(sizeof(expected), test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_blob_empty (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x02, 0x03};

    uint8_t value[4] = {0x55, 0x55, 0x55, 0x55};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_BLOB,
        .target_ptr = &value,
        .target_size = sizeof(value),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    // empty blob, value should remain unchanged
    const uint8_t expected[] = {0x55, 0x55, 0x55, 0x55};
    TEST_ASSERT_EQUAL_MEMORY(expected, value, sizeof(expected));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(0, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_i8 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x04, 0x05, 0x01, 0x03, 0x05, 0xFF, 0x01, 0xFE, 0x01};

    int8_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const int8_t expected[] = {-1, -2, -3, INT8_MIN, INT8_MAX};
    TEST_ASSERT_EQUAL_INT8_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_i8_varint_count (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x04, 0x80, 0x01, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53,
        0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53, 0x53};

    int8_t value[128] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    int8_t expected[128];
    memset(expected, -42, sizeof(expected));
    TEST_ASSERT_EQUAL_INT8_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_u8 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x03, 0x05, 0x01, 0x02, 0x03, 0x00, 0xFF, 0x01};

    uint8_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT8U,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const uint8_t expected[] = {1, 2, 3, 0, UINT8_MAX};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_i16 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x04, 0x05, 0x01, 0x03, 0x05, 0xFF, 0xFF, 0x03, 0xFE, 0xFF, 0x03};

    int16_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT16,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const int16_t expected[] = {-1, -2, -3, INT16_MIN, INT16_MAX};
    TEST_ASSERT_EQUAL_INT16_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_u16 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x03, 0x05, 0x01, 0x02, 0x03, 0x00, 0xFF, 0xFF, 0x03};

    uint16_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT16U,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const uint16_t expected[] = {1, 2, 3, 0, UINT16_MAX};
    TEST_ASSERT_EQUAL_UINT16_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_i32 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x04, 0x05, 0x01, 0x03, 0x05, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F, 0xFE, 0xFF, 0xFF, 0xFF, 0x0F};

    int32_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT32,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const int32_t expected[] = {-1, -2, -3, INT32_MIN, INT32_MAX};
    TEST_ASSERT_EQUAL_INT32_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_u32 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {0x03, 0x05, 0x01, 0x02, 0x03, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F};

    uint32_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT32U,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const uint32_t expected[] = {1, 2, 3, 0, UINT32_MAX};
    TEST_ASSERT_EQUAL_UINT32_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_i64 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x04, 0x05, 0x01, 0x03, 0x05, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
          0xFF, 0xFF, 0x01, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
          0x01};

    int64_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT64,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const int64_t expected[] = {-1, -2, -3, INT64_MIN, INT64_MAX};
    TEST_ASSERT_EQUAL_INT64_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_u64 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x03, 0x05, 0x01, 0x02, 0x03, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0x01};

    uint64_t value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_INT64U,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const uint64_t expected[] = {1, 2, 3, 0, UINT64_MAX};
    TEST_ASSERT_EQUAL_UINT64_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(0, test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_fp32 (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x05, 0x05, 0x20, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x40, 0x00,
        0x00, 0x40, 0x40, 0xFF, 0xFF, 0x7F, 0xFF, 0xFF, 0xFF, 0x7F, 0x7F};

    float value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP32,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const float expected[] = {1.0f, 2.0f, 3.0f, -FLT_MAX, FLT_MAX};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(sizeof(value[0]), test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_fp32_specials (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x05, 0x05, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00,
        0x00, 0x80, 0x7F, 0x00, 0x00, 0x80, 0xFF, 0x00, 0x00, 0xC0, 0x7F};

    float value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP32,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const float expected[] = {+0.0, -0.0, +INFINITY, -INFINITY, NAN};
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(sizeof(value[0]), test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
}

static void test_read_array_of_fp64 (void)
{
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x05, 0x05, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x3F, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x08, 0x40, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0x7F};

    double value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP64,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const double expected[] = {1.0, 2.0, 3.0, -DBL_MAX, DBL_MAX};
    TEST_ASSERT_EQUAL_DOUBLE_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(sizeof(value[0]), test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
#endif
}

static void test_read_array_of_fp64_specials (void)
{
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x05, 0x05, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0xF0, 0x7F, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0xFF, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0xF8, 0x7F};

    double value[5] = {0};
    test_single_field_t test =
    {
        .expected_id = 0,
        .target_type = FIELD_TYPE_ARRAY_FP64,
        .target_ptr = &value,
        .target_size = sizeof(value) / sizeof(value[0]),
        .calls = 0
    };

    sofab_istream_init(&ctx, _single_field_callback, &test);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    const double expected[] = {+0.0, -0.0, +INFINITY, -INFINITY, NAN};
    TEST_ASSERT_EQUAL_DOUBLE_ARRAY(expected, value, sizeof(expected) / sizeof(expected[0]));

    TEST_ASSERT_EQUAL(sizeof(value[0]), test.field_size);
    TEST_ASSERT_EQUAL(test.target_size, test.field_count);
    TEST_ASSERT_EQUAL(1, test.calls);
#endif
}

typedef struct
{
    uint8_t u8;
    int8_t i8;
} test_nested_t;

typedef struct
{
    uint8_t u8;
    int8_t i8;
    test_nested_t nested;
} test_sequence_t;

static sofab_istream_decoder_t _nested_sequence_decoder;

static void _fields(sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    test_nested_t *seq = (test_nested_t *)usrptr;

    switch (id)
    {
        case 0:
            sofab_istream_read_u8(ctx, &seq->u8);
            break;
        case 2:
            sofab_istream_read_i8(ctx, &seq->i8);
            break;
    }
}

static void _fields_with_nested_sequence(sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    test_sequence_t *seq = (test_sequence_t *)usrptr;

    switch (id)
    {
        case 0:
            sofab_istream_read_u8(ctx, &seq->u8);
            break;
        case 1:
            sofab_istream_read_sequence(ctx, &_nested_sequence_decoder, _fields, &seq->nested);
            break;
        case 2:
            sofab_istream_read_i8(ctx, &seq->i8);
            break;
    }
}

static void test_read_nested_sequence (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /*
     * 0: u8 = 42
     * 1: nested sequence
     *    0: u8 = 42
     *    2: i8 = -42
     * 2: i8 = -42
     */
    const uint8_t buffer[] = {0x00, 0x2A, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x07, 0x11, 0x53};

    test_sequence_t value = {0};

    sofab_istream_init(&ctx, _fields_with_nested_sequence, &value);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(42, value.u8);
    TEST_ASSERT_EQUAL_UINT8(42, value.nested.u8);
    TEST_ASSERT_EQUAL_INT8(-42, value.nested.i8);
    TEST_ASSERT_EQUAL_INT8(-42, value.i8);
}

static void test_msg_incomplete_open_sequence (void)
{
    // A sequence we descend into but never close (no matching SEQUENCE_END):
    // an open sequence at end-of-input -> INCOMPLETE, not OK and not INVALID.
    // Its sibling before the sequence still decodes.
    sofab_istream_t ctx;
    sofab_ret_t ret;
    // 0: u8 = 42 ; 1: SEQUENCE_START (left open, no end)
    const uint8_t buffer[] = {0x00, 0x2A, 0x0E};

    test_sequence_t value = {0};

    sofab_istream_init(&ctx, _fields_with_nested_sequence, &value);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, ret);
    TEST_ASSERT_EQUAL_UINT8(42, value.u8);
}

static void test_read_nested_sequence_skip (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /*
     * 0: u8 = 42
     * 1: nested sequence (1 is ignored)
     *    0: u8 = 42
     *    2: i8 = -42
     * 2: i8 = -42
     */
    const uint8_t buffer[] = {0x00, 0x2A, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x07, 0x11, 0x53};

    test_sequence_t value =
    {
        .u8 = 0x55,
        .i8 = 0x55,
        .nested = {
            .u8 = 0x55,
            .i8 = 0x55
        }
    };

    sofab_istream_init(&ctx, _fields, &value);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(42, value.u8);
    TEST_ASSERT_EQUAL_UINT8(0x55, value.nested.u8);
    TEST_ASSERT_EQUAL_INT8(0x55, value.nested.i8);
    TEST_ASSERT_EQUAL_INT8(-42, value.i8);
}

static void test_read_nested_sequence_skip_with_array (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /*
     * 0: u8 = 42
     * 3: nested sequence (3 is ignored)
     *    0: u8 = 42
     *    3: i8[] = -42, -43, -44
     * 2: i8 = -42
     */
    const uint8_t buffer[] = {0x00, 0x2A, 0x1E, 0x00, 0x2A, 0x1C, 0x03, 0x53, 0x55, 0x57, 0x07, 0x11, 0x53};

    test_sequence_t value =
    {
        .u8 = 0x55,
        .i8 = 0x55,
        .nested = {
            .u8 = 0x55,
            .i8 = 0x55
        }
    };

    sofab_istream_init(&ctx, _fields, &value);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(42, value.u8);
    TEST_ASSERT_EQUAL_UINT8(0x55, value.nested.u8);
    TEST_ASSERT_EQUAL_INT8(0x55, value.nested.i8);
    TEST_ASSERT_EQUAL_INT8(-42, value.i8);
}

static void test_read_nested_sequence_skip_multilevel (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /*
     * 0: u8 = 42
     * 1: nested sequence
     *    0: u8 = 42
     *    2: i8 = -42
     *    1: nested sequence
     * 	      0: u8 = 42
     *        2: i8 = -42
     *        1: nested sequence ...
     * 2: i8 = -42
     */
    const uint8_t buffer[] = {
        0x00, 0x2A, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x11, 0x53};

    test_sequence_t value =
    {
        .u8 = 0x55,
        .i8 = 0x55,
        .nested = {
            .u8 = 0x55,
            .i8 = 0x55
        }
    };

    sofab_istream_init(&ctx, _fields, &value);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);
    TEST_ASSERT_EQUAL_UINT8(42, value.u8);
    TEST_ASSERT_EQUAL_UINT8(0x55, value.nested.u8);
    TEST_ASSERT_EQUAL_INT8(0x55, value.nested.i8);
    TEST_ASSERT_EQUAL_INT8(-42, value.i8);
}

static void test_msg_invalid_nested_sequence_extra_end (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /*
     * 0: u8 = 42
     * 1: nested sequence
     *    0: u8 = 42
     *    2: i8 = -42
     *    1: nested sequence
     * 	      0: u8 = 42
     *        2: i8 = -42
     *        1: nested sequence ...
     * + one SEQUENCE_END extra!
     * 2: i8 = -42
     */
    const uint8_t buffer[] = {
        0x00, 0x2A, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07 /* invalid */, 0x11, 0x53};

    test_sequence_t value =
    {
        .u8 = 0x55,
        .i8 = 0x55,
        .nested = {
            .u8 = 0x55,
            .i8 = 0x55
        }
    };

    sofab_istream_init(&ctx, _fields, &value);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
}

static void test_msg_invalid_nested_sequence_depth (void)
{
    sofab_istream_t ctx;
    sofab_ret_t ret;
    /*
     * 0: u8 = 42
     * 1: nested sequence - invalid 257 levels! (depth limit is 255)
     * 2: i8 = -42
     *
     * _fields binds no sequence, so every level here is a skipped one. The
     * boundary itself (255 accept / 256 reject) is pinned below, for skipped
     * and bound levels alike.
     */
    const uint8_t buffer[] = {
        0x00, 0x2A, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11,
        0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E,
        0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A,
        0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53,
        0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00, 0x2A, 0x11, 0x53, 0x0E, 0x00,
        0x2A, 0x11, 0x53, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
        0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x11, 0x53};

    test_sequence_t value =
    {
        .u8 = 0x55,
        .i8 = 0x55,
        .nested = {
            .u8 = 0x55,
            .i8 = 0x55
        }
    };

    sofab_istream_init(&ctx, _fields, &value);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, ret);
}

/*
 * Feeds a message that opens @p depth nested sequences and, if @p closed, ends
 * every one of them again. The outermost carries @p first_id; the inner ones
 * carry id 4, which no callback here binds, so they are skipped levels.
 *
 * With first_id 1 the outermost level is BOUND: it is pushed onto the decoder
 * chain and leaves skip_depth untouched. A ceiling that reads skip_depth alone
 * therefore undercounts such a message by one level per bound sequence -- the
 * F-0050 off-by-one, which let 1 bound + 255 skipped through at depth 256.
 */
static sofab_ret_t _feed_nesting (unsigned depth, sofab_id_t first_id, int closed)
{
    uint8_t buffer[2 * (SOFAB_MAX_DEPTH + 1)];
    size_t n = 0;
    unsigned i;
    sofab_istream_t ctx;
    test_sequence_t value = {0};

    TEST_ASSERT_TRUE(2 * depth <= sizeof(buffer));

    buffer[n++] = (uint8_t)((first_id << 3) | SOFAB_TYPE_SEQUENCE_START);
    for (i = 1; i < depth; i++)
    {
        buffer[n++] = (uint8_t)((4 << 3) | SOFAB_TYPE_SEQUENCE_START);
    }
    if (closed)
    {
        for (i = 0; i < depth; i++)
        {
            buffer[n++] = (uint8_t)SOFAB_TYPE_SEQUENCE_END;
        }
    }

    sofab_istream_init(&ctx, _fields_with_nested_sequence, &value);
    return sofab_istream_feed(&ctx, buffer, n);
}

static void test_msg_nested_sequence_depth_boundary_bound (void)
{
    // id 1 is bound by _fields_with_nested_sequence: one level on the decoder
    // chain, the rest skipped.

    // MAX_DEPTH levels is the deepest a message may nest (CORELIB_PLAN 4.9).
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, _feed_nesting(SOFAB_MAX_DEPTH, 1, 1));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, _feed_nesting(SOFAB_MAX_DEPTH, 1, 0));

    // One past it is malformed regardless of what follows (MESSAGE_SPEC 5.2) --
    // including when the message is complete, which is what separates this from
    // any INVALID-vs-INCOMPLETE precedence question: nothing is truncated in the
    // first case and the depth is still rejected.
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, _feed_nesting(SOFAB_MAX_DEPTH + 1, 1, 1));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, _feed_nesting(SOFAB_MAX_DEPTH + 1, 1, 0));
}

static void test_msg_nested_sequence_depth_boundary_skipped (void)
{
    // id 4 is bound by nobody: the same boundary with every level skipped.
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, _feed_nesting(SOFAB_MAX_DEPTH, 4, 1));
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE, _feed_nesting(SOFAB_MAX_DEPTH, 4, 0));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, _feed_nesting(SOFAB_MAX_DEPTH + 1, 4, 1));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG, _feed_nesting(SOFAB_MAX_DEPTH + 1, 4, 0));
}

#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
typedef struct
{
    float f32;
    double f64;
    char str[32];
    uint8_t bytes[4];
} full_scale_seq_struct_t;

typedef struct
{
    float fp32[5];
    double fp64[5];
} full_scale_seq_struct_of_fp_arrays_t;

typedef struct
{
    uint8_t u8[5];
    int8_t i8[5];
    uint16_t u16[5];
    int16_t i16[5];
    uint32_t u32[5];
    int32_t i32[5];
    uint64_t u64[5];
    int64_t i64[5];
    full_scale_seq_struct_of_fp_arrays_t nested;
} full_scale_struct_of_arrays_t;

typedef struct
{
    uint8_t u8[5];
    int8_t i8[5];
    uint16_t u16[5];
    int16_t i16[5];
    uint32_t u32[5];
    int32_t i32[5];
    uint64_t u64[5];
    int64_t i64[5];
    full_scale_seq_struct_of_fp_arrays_t nested;
} full_scale_seq_struct_of_arrays_t;

typedef struct
{
    char strings[5][64];
} full_scale_seq_array_of_strings_t;

typedef struct
{
    uint8_t u8;
    int8_t i8;
    uint16_t u16;
    int16_t i16;
    uint32_t u32;
    int32_t i32;
    uint64_t u64;
    int64_t i64;
    full_scale_seq_struct_t nested;
    full_scale_seq_struct_of_arrays_t arrays;
    full_scale_seq_array_of_strings_t string_array;
} full_scale_example_t;

static sofab_istream_decoder_t _full_scale_decoder[2];

static void _full_scale_example_struct(sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    full_scale_seq_struct_t *seq = (full_scale_seq_struct_t *)usrptr;

    switch (id)
    {
        case 0: sofab_istream_read_fp32(ctx, &seq->f32); break;
        case 1: sofab_istream_read_fp64(ctx, &seq->f64); break;
        case 2: sofab_istream_read_string(ctx, seq->str, sizeof(seq->str)); break;
        case 3: sofab_istream_read_blob(ctx, seq->bytes, sizeof(seq->bytes)); break;
    }
}

static void _full_scale_example_struct_of_fp_arrays(sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    full_scale_seq_struct_of_fp_arrays_t *seq = (full_scale_seq_struct_of_fp_arrays_t *)usrptr;

    switch (id)
    {
        case 0: sofab_istream_read_array_of_fp32(ctx, seq->fp32, sizeof(seq->fp32) / sizeof(seq->fp32[0])); break;
        case 1: sofab_istream_read_array_of_fp64(ctx, seq->fp64, sizeof(seq->fp64) / sizeof(seq->fp64[0])); break;
    }
}

static void _full_scale_example_struct_of_arrays(sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    full_scale_seq_struct_of_arrays_t *seq = (full_scale_seq_struct_of_arrays_t *)usrptr;

    switch (id)
    {
        case 0: sofab_istream_read_array_of_u8(ctx, seq->u8, sizeof(seq->u8) / sizeof(seq->u8[0])); break;
        case 1: sofab_istream_read_array_of_i8(ctx, seq->i8, sizeof(seq->i8) / sizeof(seq->i8[0])); break;
        case 2: sofab_istream_read_array_of_u16(ctx, seq->u16, sizeof(seq->u16) / sizeof(seq->u16[0])); break;
        case 3: sofab_istream_read_array_of_i16(ctx, seq->i16, sizeof(seq->i16) / sizeof(seq->i16[0])); break;
        case 4: sofab_istream_read_array_of_u32(ctx, seq->u32, sizeof(seq->u32) / sizeof(seq->u32[0])); break;
        case 5: sofab_istream_read_array_of_i32(ctx, seq->i32, sizeof(seq->i32) / sizeof(seq->i32[0])); break;
        case 6: sofab_istream_read_array_of_u64(ctx, seq->u64, sizeof(seq->u64) / sizeof(seq->u64[0])); break;
        case 7: sofab_istream_read_array_of_i64(ctx, seq->i64, sizeof(seq->i64) / sizeof(seq->i64[0])); break;
        case 10: sofab_istream_read_sequence(ctx, &_full_scale_decoder[1], _full_scale_example_struct_of_fp_arrays, &seq->nested); break;
    }
}

static void _full_scale_example_arrays_of_strings(sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    full_scale_seq_array_of_strings_t *seq = (full_scale_seq_array_of_strings_t *)usrptr;

    if (id < (sizeof(seq->strings) / sizeof(seq->strings[0])))
    {
        sofab_istream_read_string(ctx, seq->strings[id], sizeof(seq->strings[id]));
    }
}

static void _full_scale_example(sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    full_scale_example_t *seq = (full_scale_example_t *)usrptr;

    switch (id)
    {
        case 0: sofab_istream_read_u8(ctx, &seq->u8); break;
        case 1: sofab_istream_read_i8(ctx, &seq->i8); break;
        case 2: sofab_istream_read_u16(ctx, &seq->u16); break;
        case 3: sofab_istream_read_i16(ctx, &seq->i16); break;
        case 4: sofab_istream_read_u32(ctx, &seq->u32); break;
        case 5: sofab_istream_read_i32(ctx, &seq->i32); break;
        case 6: sofab_istream_read_u64(ctx, &seq->u64); break;
        case 7: sofab_istream_read_i64(ctx, &seq->i64); break;
        case 10: sofab_istream_read_sequence(ctx, &_full_scale_decoder[0], _full_scale_example_struct, &seq->nested); break;
        case 100: sofab_istream_read_sequence(ctx, &_full_scale_decoder[0], _full_scale_example_struct_of_arrays, &seq->arrays); break;
        case 200: sofab_istream_read_sequence(ctx, &_full_scale_decoder[0], _full_scale_example_arrays_of_strings, &seq->string_array); break;
    }
}
#endif

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) && !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
/* CORELIB_PLAN §6.5, "Testing (normative)", and §7.2 item 5b: every NaN pattern is
 * accepted and delivered as a NaN, at a scalar and at an array position, and
 * decode -> re-encode writes the canonical one. Nothing else changes its bits.
 *
 * The wire bytes are built by hand, so the input does not depend on the encoder
 * under test. Which NaN the decoder delivers is up to the target, so only that it
 * is one is checked -- on the bits, because a build with -ffast-math may fold
 * isnan() to 0.
 */
typedef struct {
    uint64_t in;        /* bit pattern on the wire */
    uint64_t out;       /* bit pattern after decode -> re-encode */
} nan_wire_t;

#define NAN_WIRE_MAX 12

static const nan_wire_t _nan_wire_fp32[] = {
    { UINT32_C(0x7FC00000), UINT32_C(0x7FC00000) },   /* the canonical one */
    { UINT32_C(0x00000000), UINT32_C(0x00000000) },   /* +0 */
    { UINT32_C(0x7F800001), UINT32_C(0x7FC00000) },   /* signaling */
    { UINT32_C(0x80000000), UINT32_C(0x80000000) },   /* -0 */
    { UINT32_C(0x7FC00001), UINT32_C(0x7FC00000) },   /* quiet with a payload */
    { UINT32_C(0x7F800000), UINT32_C(0x7F800000) },   /* +inf */
    { UINT32_C(0xFFC00000), UINT32_C(0x7FC00000) },   /* negative quiet */
    { UINT32_C(0xFF800000), UINT32_C(0xFF800000) },   /* -inf */
    { UINT32_C(0xFF923456), UINT32_C(0x7FC00000) },   /* negative signaling with a payload */
    { UINT32_C(0x00000001), UINT32_C(0x00000001) },   /* smallest subnormal */
    { UINT32_C(0x7FFFFFFF), UINT32_C(0x7FC00000) },   /* every payload bit */
    { UINT32_C(0x7F7FFFFF), UINT32_C(0x7F7FFFFF) },   /* largest finite value */
};

#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
static const nan_wire_t _nan_wire_fp64[] = {
    { UINT64_C(0x7FF8000000000000), UINT64_C(0x7FF8000000000000) },
    { UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000) },
    { UINT64_C(0x7FF0000000000001), UINT64_C(0x7FF8000000000000) },   /* signaling, low word only */
    { UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000000) },
    { UINT64_C(0x7FF0000100000000), UINT64_C(0x7FF8000000000000) },   /* signaling, high word only */
    { UINT64_C(0x7FF0000000000000), UINT64_C(0x7FF0000000000000) },
    { UINT64_C(0xFFF8000000000000), UINT64_C(0x7FF8000000000000) },
    { UINT64_C(0xFFF0000000000000), UINT64_C(0xFFF0000000000000) },
    { UINT64_C(0xFFF8000000000001), UINT64_C(0x7FF8000000000000) },
    { UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000001) },
    { UINT64_C(0x7FFFFFFFFFFFFFFF), UINT64_C(0x7FF8000000000000) },
    { UINT64_C(0x7FEFFFFFFFFFFFFF), UINT64_C(0x7FEFFFFFFFFFFFFF) },
};
#endif

typedef struct {
    size_t width;
    union { float f32; double f64; uint8_t raw[8]; } scalar;
    union { float f32[NAN_WIRE_MAX]; double f64[NAN_WIRE_MAX]; uint8_t raw[8 * NAN_WIRE_MAX]; } array;
    int    scalar_calls;
    int    array_calls;
} test_nan_t;

static void _nan_callback (sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    test_nan_t *test = (test_nan_t *)usrptr;
    (void)size;
    (void)count;

    if (id == 1)
    {
        test->scalar_calls++;
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
        if (test->width == 8)
        {
            sofab_istream_read_fp64(ctx, &test->scalar.f64);
            return;
        }
#endif
        sofab_istream_read_fp32(ctx, &test->scalar.f32);
    }
    else if (id == 2)
    {
        test->array_calls++;
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
        if (test->width == 8)
        {
            sofab_istream_read_array_of_fp64(ctx, test->array.f64, NAN_WIRE_MAX);
            return;
        }
#endif
        sofab_istream_read_array_of_fp32(ctx, test->array.f32, NAN_WIRE_MAX);
    }
}

/* scalar id 1 = item[at], array id 2 = every item */
static size_t _nan_message (uint8_t *msg, const nan_wire_t *item, size_t at, size_t width, int reencoded)
{
    const uint8_t word = (width == 4) ? 0x20 : 0x41;   /* fixlen_word: width and subtype */
    size_t len = 0;

    msg[len++] = 0x0A;
    msg[len++] = word;
    for (size_t i = 0; i <= NAN_WIRE_MAX; i++)
    {
        const nan_wire_t *src = (i == 0) ? &item[at] : &item[i - 1];
        uint64_t bits = reencoded ? src->out : src->in;

        for (size_t k = 0; k < width; k++)
        {
            msg[len++] = (uint8_t)(bits >> (8 * k));
        }
        if (i == 0)
        {
            msg[len++] = 0x15;
            msg[len++] = NAN_WIRE_MAX;
            msg[len++] = word;
        }
    }

    return len;
}

/* Compare a delivered value with the bits that were on the wire. */
static void _check_delivered (const uint8_t *value, uint64_t wire, size_t width)
{
    uint64_t bits;
    uint64_t inf = (width == 4) ? UINT64_C(0x7F800000) : UINT64_C(0x7FF0000000000000);
    uint64_t mask = (width == 4) ? UINT64_C(0x7FFFFFFF) : UINT64_C(0x7FFFFFFFFFFFFFFF);

    if (width == 4)
    {
        uint32_t bits32;
        memcpy(&bits32, value, sizeof(bits32));
        bits = bits32;
    }
    else
    {
        memcpy(&bits, value, sizeof(bits));
    }

    if ((wire & mask) > inf)
    {
        TEST_ASSERT_TRUE_MESSAGE((bits & mask) > inf, "a NaN was not delivered as a NaN");
    }
    else
    {
        TEST_ASSERT_EQUAL_HEX64_MESSAGE(wire, bits, "a value changed its bits");
    }
}

static void _check_nan_message (const nan_wire_t *item, size_t width)
{
    for (size_t at = 0; at < NAN_WIRE_MAX; at++)
    {
        uint8_t wire[8 * (NAN_WIRE_MAX + 1) + 5];
        uint8_t expected[sizeof(wire)];
        size_t len = _nan_message(wire, item, at, width, 0);
        _nan_message(expected, item, at, width, 1);

        /* chunk == 1 splits every value, chunk == len feeds the message whole */
        for (size_t chunk = 1; chunk <= len; chunk += len - 1)
        {
            test_nan_t test;
            sofab_istream_t ctx;
            sofab_ret_t ret = SOFAB_RET_OK;

            memset(&test, 0, sizeof(test));
            test.width = width;
            sofab_istream_init(&ctx, _nan_callback, &test);
            for (size_t pos = 0; pos < len; pos += chunk)
            {
                ret = sofab_istream_feed(&ctx, wire + pos, chunk);
                TEST_ASSERT_NOT_EQUAL_MESSAGE(SOFAB_RET_E_INVALID_MSG, ret, "a NaN is not INVALID");
            }
            TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, ret, "message not complete");
            TEST_ASSERT_EQUAL_INT_MESSAGE(1, test.scalar_calls, "scalar not delivered exactly once");
            TEST_ASSERT_EQUAL_INT_MESSAGE(1, test.array_calls, "array not delivered exactly once");

            _check_delivered(test.scalar.raw, item[at].in, width);
            for (size_t i = 0; i < NAN_WIRE_MAX; i++)
            {
                _check_delivered(test.array.raw + i * width, item[i].in, width);
            }

            uint8_t out[sizeof(wire)];
            sofab_ostream_t os;
            sofab_ostream_init(&os, out, sizeof(out), 0, NULL, NULL);
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
            if (width == 8)
            {
                TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_ostream_write_fp64(&os, 1, test.scalar.f64));
                TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_ostream_write_array_of_fp64(&os, 2, test.array.f64, NAN_WIRE_MAX));
            }
            else
#endif
            {
                TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_ostream_write_fp32(&os, 1, test.scalar.f32));
                TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_ostream_write_array_of_fp32(&os, 2, test.array.f32, NAN_WIRE_MAX));
            }

            TEST_ASSERT_EQUAL_size_t_MESSAGE(len, sofab_ostream_bytes_used(&os), "re-encoded length differs");
            TEST_ASSERT_EQUAL_HEX8_ARRAY_MESSAGE(expected, out, len, "re-encoded bytes are not canonical");
        }
    }
}

static void test_fp32_nan_reencodes_canonically (void)
{
    _check_nan_message(_nan_wire_fp32, 4);
}

static void test_fp64_nan_reencodes_canonically (void)
{
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    _check_nan_message(_nan_wire_fp64, 8);
#endif
}
#endif /* !SOFAB_DISABLE_FIXLEN_SUPPORT && !SOFAB_DISABLE_ARRAY_SUPPORT */

/* ---------------------------------------------------------------------------
 * CORELIB_PLAN §7.2 items 5, 5b and 6 -- the cases that exist to catch a split
 * between two decision points. Every one of them already behaves correctly here;
 * what was missing is anything that would notice if it stopped.
 * ------------------------------------------------------------------------- */

/* A handler that binds nothing, so every field is skipped and the verdict is the
 * decoder's own. */
static void _skip_everything (sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)ctx; (void)id; (void)size; (void)count; (void)usrptr;
}

/* Feed a byte string in one go and return the verdict. */
static sofab_ret_t _verdict (const uint8_t *wire, size_t n)
{
    sofab_istream_t ctx;
    sofab_istream_init(&ctx, _skip_everything, NULL);
    return sofab_istream_feed(&ctx, wire, n);
}

/* item 5: the id ceiling binds a SEQUENCE-END header like every other.
 *
 * §6.2: "ID_MAX binds every header without exception -- the value-bearing types,
 * sequence start, and the sequence-end marker alike. That a sequence end's id is
 * discarded (§4.9) does not exempt it." §7.2 item 5 asks for this case by name,
 * "because an implementation that validates the id only in the branches that
 * *use* it passes the value-bearing case and misses this one" -- and this suite's
 * only oversized-id case was value-bearing. */
static void test_msg_invalid_seqend_id_overflow (void)
{
    /* sequence start id 0, then a sequence end whose id is ID_MAX + 1 */
    const uint8_t wire[] = {0x06, 0x87, 0x80, 0x80, 0x80, 0x40};
    TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_E_INVALID_MSG, _verdict(wire, sizeof(wire)),
                              "an over-ID_MAX sequence-end id must be INVALID");
}

/* item 5b (tolerance): the same header at exactly ID_MAX is accepted. The pair
 * matters -- a port that rejected one byte too early would pass the case above. */
static void test_msg_valid_seqend_id_at_id_max (void)
{
    const uint8_t wire[] = {0x06, 0xFF, 0xFF, 0xFF, 0xFF, 0x3F};
    TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, _verdict(wire, sizeof(wire)),
                              "a sequence-end id AT ID_MAX must be accepted");
}

/* item 5b: a sequence end whose id is non-zero but in range closes the innermost
 * sequence like any other. §4.9: "A decoder MUST discard the id: the marker
 * closes the innermost open sequence whatever the id says." */
static void test_msg_valid_seqend_nonzero_id (void)
{
    const uint8_t wire[] = {0x06, 0x1F};   /* end marker carrying id 3 */
    TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, _verdict(wire, sizeof(wire)),
                              "a sequence end with id != 0 must be accepted");
}

/* item 5b: a NON-MINIMAL encoding of the sequence-end header. §4.1.2 makes a
 * non-minimal varint tolerated, not INVALID -- this is the mirror of item 5, and
 * §7.2 calls it "the one a majority-vote conformance check cannot catch, since
 * implementations may be uniformly too strict". */
static void test_msg_valid_seqend_nonminimal (void)
{
    const uint8_t wire[] = {0x06, 0x87, 0x00};   /* 0x07 written in two bytes */
    TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, _verdict(wire, sizeof(wire)),
                              "a non-minimal sequence-end header must be accepted");
}

/* item 5b: a non-minimal FIXLEN_WORD. The suite had a non-minimal field header
 * and nothing else, and §7.2 names all three positions. */
static void test_msg_valid_nonminimal_fixlen_word (void)
{
    /* id 0 fixlen; fixlen_word (2 << 3) | string written as 92 00; payload "hi" */
    const uint8_t wire[] = {0x02, 0x92, 0x00, 0x68, 0x69};
    TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, _verdict(wire, sizeof(wire)),
                              "a non-minimal fixlen_word must be accepted");
}

/* item 5b: a non-minimal ELEMENT COUNT, the third position §7.2 names. */
static void test_msg_valid_nonminimal_element_count (void)
{
    /* id 0, unsigned array; count 2 written as 82 00; elements 1, 2 */
    const uint8_t wire[] = {0x03, 0x82, 0x00, 0x01, 0x02};
    TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, _verdict(wire, sizeof(wire)),
                              "a non-minimal element count must be accepted");
}

/* item 6: a fixlen_word cut after its FIRST byte, where that byte already
 * carries a RESERVED subtype.
 *
 * §4.1.1: a varint "has no value until the byte with a clear continuation flag
 * arrives", and a decoder "MUST NOT let such a part influence an outcome, even
 * when those bits are already arithmetically fixed". The subtype lives in the low
 * three bits and is settled by that first byte, so a decoder that peeked would
 * answer INVALID (reserved subtype) where the answer is INCOMPLETE.
 *
 * §7.2 item 6 asks for exactly this and says why: "Nothing else in this list
 * exercises the no-partial-evaluation rule -- the dangling 0x80 carries no
 * settled sub-field to peek at." */
static void test_msg_incomplete_fixlen_word_cut_on_reserved_subtype (void)
{
    for (uint8_t sub = 0x84; sub <= 0x87; sub++)
    {
        const uint8_t wire[] = {0x02, sub};   /* id 0 fixlen; word truncated */
        char msg[64];
        snprintf(msg, sizeof(msg), "0x%02X: settled reserved subtype must not decide", sub);
        TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_INCOMPLETE, _verdict(wire, sizeof(wire)), msg);
    }
}

/* §7.2 item 4 / §6.0: a fed chunk is borrowed only for the duration of feed().
 *
 * "Overwrite every chunk after feed returns -- scrub it with a fill byte, or free
 * it -- and assert the decoded message is unchanged. This makes the chunk
 * lifetime of §6.0 a checked property rather than a stated one; nothing else in
 * this list would notice a decoder that kept a slice into a fed chunk."
 *
 * Fed one byte at a time, so the string payload spans chunks and any retained
 * pointer is to a buffer that is scrubbed before the value is read back. */
typedef struct { char s[8]; } test_chunk_life_t;

static void _chunk_life_callback (sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    test_chunk_life_t *t = (test_chunk_life_t *)usrptr;
    (void)size; (void)count;
    if (id == 1) sofab_istream_read_string(ctx, t->s, sizeof(t->s));
}

static void test_chunk_is_borrowed_only_for_the_feed_call (void)
{
    /* id 1 fixlen string "abcde" */
    const uint8_t wire[] = {0x0A, 0x2A, 'a', 'b', 'c', 'd', 'e'};

    test_chunk_life_t t;
    memset(&t, 0, sizeof(t));

    sofab_istream_t ctx;
    sofab_istream_init(&ctx, _chunk_life_callback, &t);

    sofab_ret_t ret = SOFAB_RET_OK;
    for (size_t i = 0; i < sizeof(wire); i++)
    {
        uint8_t chunk = wire[i];          /* a one-byte buffer, per feed */
        ret = sofab_istream_feed(&ctx, &chunk, 1);
        chunk = 0xEE;                     /* scrubbed the moment feed returns */
        (void)chunk;
    }

    TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, ret, "byte-at-a-time feed did not complete");
    TEST_ASSERT_EQUAL_STRING_MESSAGE("abcde", t.s, "the decoded value followed a scrubbed chunk");
}

/* §7.2 item 4, the one-shot half: "Overwrite the one-shot buffer too -- run
 * decode(buffer), scrub the whole buffer, and assert the decoded message is
 * unchanged. The one-shot path has no view exemption (§6.7.1), and this is the
 * test that proves it; a port that borrows from the buffer it was handed passes
 * every other item on this list." */
static void test_oneshot_buffer_is_borrowed_only_for_the_call (void)
{
    uint8_t wire[] = {0x0A, 0x2A, 'a', 'b', 'c', 'd', 'e'};   /* id 1 = "abcde" */

    test_chunk_life_t t;
    memset(&t, 0, sizeof(t));

    sofab_istream_t ctx;
    sofab_istream_init(&ctx, _chunk_life_callback, &t);

    sofab_ret_t ret = sofab_istream_feed(&ctx, wire, sizeof(wire));
    memset(wire, 0xEE, sizeof(wire));   /* scrubbed the moment feed returns */

    TEST_ASSERT_EQUAL_MESSAGE(SOFAB_RET_OK, ret, "one-shot feed did not complete");
    TEST_ASSERT_EQUAL_STRING_MESSAGE("abcde", t.s, "the decoded value followed a scrubbed buffer");
}

static void test_read_full_scale_example (void)
{
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    sofab_istream_t ctx;
    sofab_ret_t ret;
    const uint8_t buffer[] = {
        0x00, 0xC8, 0x01, 0x09, 0xC7, 0x01, 0x10, 0xD0, 0x86, 0x03, 0x19, 0xBF,
        0xB8, 0x02, 0x20, 0x80, 0xBC, 0xC1, 0x96, 0x0B, 0x29, 0xFF, 0xA7, 0xD6,
        0xB9, 0x07, 0x30, 0x80, 0xC0, 0xCA, 0xF3, 0x84, 0xA3, 0x02, 0x39, 0xFF,
        0xBF, 0xCA, 0xF3, 0x84, 0xA3, 0x02, 0x56, 0x02, 0x20, 0xC3, 0xF5, 0x48,
        0x40, 0x0A, 0x41, 0xF1, 0xD4, 0xC8, 0x53, 0xFB, 0x21, 0x09, 0x40, 0x12,
        0x6A, 0x48, 0x65, 0x6C, 0x6C, 0x6F, 0x2C, 0x20, 0x57, 0x6F, 0x72, 0x6C,
        0x64, 0x21, 0x1A, 0x23, 0xDE, 0xAD, 0xBE, 0xEF, 0x07, 0xA6, 0x06, 0x03,
        0x05, 0x00, 0x40, 0x80, 0x01, 0xBF, 0x01, 0xFF, 0x01, 0x0C, 0x05, 0xFF,
        0x01, 0x7F, 0x00, 0x7E, 0xFE, 0x01, 0x13, 0x05, 0x00, 0x80, 0x80, 0x01,
        0x80, 0x80, 0x02, 0xFF, 0xFF, 0x02, 0xFF, 0xFF, 0x03, 0x1C, 0x05, 0xFF,
        0xFF, 0x03, 0xFF, 0xFF, 0x01, 0x00, 0xFE, 0xFF, 0x01, 0xFE, 0xFF, 0x03,
        0x23, 0x05, 0x00, 0x80, 0x80, 0x80, 0x80, 0x04, 0x80, 0x80, 0x80, 0x80,
        0x08, 0xFF, 0xFF, 0xFF, 0xFF, 0x0B, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F, 0x2C,
        0x05, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F, 0xFF, 0xFF, 0xFF, 0xFF, 0x07, 0x00,
        0xFE, 0xFF, 0xFF, 0xFF, 0x07, 0xFE, 0xFF, 0xFF, 0xFF, 0x0F, 0x33, 0x05,
        0x00, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x40, 0x80, 0x80,
        0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x01, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xBF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0x01, 0x3C, 0x05, 0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0x7F, 0x00, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0xFE,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 0x56, 0x05, 0x05,
        0x20, 0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x40,
        0x40, 0xFF, 0xFF, 0x7F, 0xFF, 0xFF, 0xFF, 0x7F, 0x7F, 0x0D, 0x05, 0x41,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xF0, 0x3F, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x40,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xEF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xEF, 0x7F, 0x07, 0x07, 0xC6, 0x0C, 0x02, 0x6A, 0x48, 0x65,
        0x6C, 0x6C, 0x6F, 0x2C, 0x20, 0x53, 0x6F, 0x66, 0x61, 0x62, 0x21, 0x0A,
        0x02, 0x12, 0x52, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39,
        0x30, 0x1A, 0x72, 0xC3, 0xA4, 0xC3, 0xB6, 0xC3, 0xBC, 0xC3, 0x84, 0xC3,
        0x96, 0xC3, 0x9C, 0xC3, 0x9F, 0x22, 0xBA, 0x03, 0x54, 0x68, 0x69, 0x73,
        0x5F, 0x69, 0x73, 0x5F, 0x61, 0x5F, 0x76, 0x65, 0x72, 0x79, 0x5F, 0x6C,
        0x6F, 0x6E, 0x67, 0x5F, 0x74, 0x65, 0x73, 0x74, 0x5F, 0x73, 0x74, 0x72,
        0x69, 0x6E, 0x67, 0x5F, 0x77, 0x69, 0x74, 0x68, 0x5F, 0x21, 0x40, 0x23,
        0x24, 0x25, 0x5E, 0x26, 0x2A, 0x28, 0x29, 0x5F, 0x2B, 0x2D, 0x3D, 0x5B,
        0x5D, 0x7B, 0x7D, 0x07};

    full_scale_example_t value;

    sofab_istream_init(&ctx, _full_scale_example, &value);
    ret = sofab_istream_feed(&ctx, buffer, sizeof(buffer));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, ret);

    TEST_ASSERT_EQUAL_UINT8(200, value.u8);
    TEST_ASSERT_EQUAL_INT8(-100, value.i8);
    TEST_ASSERT_EQUAL_UINT16(50000, value.u16);
    TEST_ASSERT_EQUAL_INT16(-20000, value.i16);
    TEST_ASSERT_EQUAL_UINT32(3000000000, value.u32);
    TEST_ASSERT_EQUAL_INT32(-1000000000, value.i32);
    TEST_ASSERT_EQUAL_UINT64(10000000000000ULL, value.u64);
    TEST_ASSERT_EQUAL_INT64(-5000000000000LL, value.i64);

    {
        const uint8_t expected_bytes[] = {0xDE, 0xAD, 0xBE, 0xEF};
        TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.14f, value.nested.f32);
        TEST_ASSERT_FLOAT_WITHIN(0.001f, 3.14159265, value.nested.f64);
        TEST_ASSERT_EQUAL_STRING("Hello, World!", value.nested.str);
        TEST_ASSERT_EQUAL_UINT8_ARRAY(expected_bytes, value.nested.bytes, sizeof(expected_bytes));
    }

    {
        const uint8_t expected_u8[] = {0, 64, 128, 191, 255};
        const int8_t expected_i8[] = {-128, -64, 0, 63, 127};
        const uint16_t expected_u16[] = {0, 16384, 32768, 49151, 65535};
        const int16_t expected_i16[] = {-32768, -16384, 0, 16383, 32767};
        const uint32_t expected_u32[] = {0, 1073741824, 2147483648, 3221225471, 4294967295};
        const int32_t expected_i32[] = {-2147483648, -1073741824, 0, 1073741823, 2147483647};
        const uint64_t expected_u64[] = {0, 4611686018427387904ULL, 9223372036854775808ULL, 13835058055282163711ULL, 18446744073709551615ULL};
        const int64_t expected_i64[] = {-9223372036854775807LL, -4611686018427387904LL, 0LL, 4611686018427387903LL, 9223372036854775807LL};

        TEST_ASSERT_EQUAL_UINT8_ARRAY(expected_u8, value.arrays.u8, sizeof(expected_u8));
        TEST_ASSERT_EQUAL_INT8_ARRAY(expected_i8, value.arrays.i8, sizeof(expected_i8));
        TEST_ASSERT_EQUAL_UINT16_ARRAY(expected_u16, value.arrays.u16, sizeof(expected_u16) / sizeof(expected_u16[0]));
        TEST_ASSERT_EQUAL_INT16_ARRAY(expected_i16, value.arrays.i16, sizeof(expected_i16) / sizeof(expected_i16[0]));
        TEST_ASSERT_EQUAL_UINT32_ARRAY(expected_u32, value.arrays.u32, sizeof(expected_u32) / sizeof(expected_u32[0]));
        TEST_ASSERT_EQUAL_INT32_ARRAY(expected_i32, value.arrays.i32, sizeof(expected_i32) / sizeof(expected_i32[0]));
        TEST_ASSERT_EQUAL_UINT64_ARRAY(expected_u64, value.arrays.u64, sizeof(expected_u64) / sizeof(expected_u64[0]));
        TEST_ASSERT_EQUAL_INT64_ARRAY(expected_i64, value.arrays.i64, sizeof(expected_i64) / sizeof(expected_i64[0]));

        {
            const float expected_fp32[] = {1.0, 2.0, 3.0, -FLT_MAX, FLT_MAX};
            const double expected_fp64[] = {1.0, 2.0, 3.0, -DBL_MAX, DBL_MAX};

            TEST_ASSERT_FLOAT_ARRAY_WITHIN(0.001f, expected_fp32, value.arrays.nested.fp32, sizeof(expected_fp32) / sizeof(expected_fp32[0]));
            TEST_ASSERT_DOUBLE_ARRAY_WITHIN(0.001, expected_fp64, value.arrays.nested.fp64, sizeof(expected_fp64) / sizeof(expected_fp64[0]));
        }
    }

    {
        const char *expected_strings[] = {
            "Hello, Sofab!",
            "",
            "1234567890",
            "äöüÄÖÜß",
            "This_is_a_very_long_test_string_with_!@#$%^&*()_+-=[]{}"
        };

        for (size_t i = 0; i < (sizeof(expected_strings) / sizeof(expected_strings[0])); i++)
        {
            TEST_ASSERT_EQUAL_STRING(expected_strings[i], value.string_array.strings[i]);
        }
    }
#endif
}

/*
 * sofab_istream_invalidate() — the callback->decoder abort channel (issue #92).
 *
 * A fixed-count string/blob array lowers to a wrapper SEQUENCE whose elements are
 * delivered to the nested callback keyed by their wire id. The core never learns
 * the schema capacity N, so only the (generated) callback can detect an element
 * whose wire index is at or beyond N. These tests model that collector: it binds
 * an in-range element and calls sofab_istream_invalidate() for an over-index one,
 * turning the otherwise-silent skip into a hard INVALID verdict (MESSAGE_SPEC
 * §7/§7.1).
 */
#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)

#define _OVERINDEX_CAP  5

typedef struct
{
    sofab_istream_decoder_t decoder;    /* outlives the field cb (deferred decode) */
    char slots[_OVERINDEX_CAP][8];
    int  invalidated;
} test_overindex_t;

/* The fixed-string-array element collector: reject wire index >= capacity. */
static void _overindex_element_cb (
    sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    test_overindex_t *t = (test_overindex_t *)usrptr;

    if (id >= _OVERINDEX_CAP)
    {
        // over-index element: no destination slot exists — reject the message
        // instead of silently dropping it (the pre-#92 behaviour).
        t->invalidated++;
        sofab_istream_invalidate(ctx);
        return;
    }

    sofab_istream_read_string(ctx, t->slots[id], sizeof(t->slots[id]));
}

/* The wrapper: id 0 opens the string-array sequence. */
static void _overindex_wrapper_cb (
    sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    test_overindex_t *t = (test_overindex_t *)usrptr;

    if (id == 0)
    {
        sofab_istream_read_sequence(ctx, &t->decoder, _overindex_element_cb, t);
    }
}

static void test_invalidate_over_index_rejects (void)
{
    sofab_istream_t ctx;
    test_overindex_t t = {0};

    /*
     * id 0: wrapper sequence
     *   id 120: string "x"   <- wire index 120 >= capacity 5 => INVALID
     * sequence end
     */
    const uint8_t buffer[] = {0x06, 0xC2, 0x07, 0x0A, 0x78, 0x07};

    sofab_istream_init(&ctx, _overindex_wrapper_cb, &t);
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL_INT(1, t.invalidated);
}

static void test_invalidate_in_range_accepts (void)
{
    sofab_istream_t ctx;
    test_overindex_t t = {0};

    /*
     * id 0: wrapper sequence
     *   id 4: string "x"     <- wire index 4 < capacity 5 => OK
     * sequence end
     */
    const uint8_t buffer[] = {0x06, 0x22, 0x0A, 0x78, 0x07};

    sofab_istream_init(&ctx, _overindex_wrapper_cb, &t);
    TEST_ASSERT_EQUAL(SOFAB_RET_OK,
        sofab_istream_feed(&ctx, buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL_INT(0, t.invalidated);
    TEST_ASSERT_EQUAL_STRING("x", t.slots[4]);
}

static void test_invalidate_sticky_across_feeds (void)
{
    sofab_istream_t ctx;
    test_overindex_t t = {0};

    const uint8_t buffer[] = {0x06, 0xC2, 0x07, 0x0A, 0x78, 0x07};

    sofab_istream_init(&ctx, _overindex_wrapper_cb, &t);
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, buffer, sizeof(buffer)));

    // Sticky: a subsequent feed is short-circuited and still reports INVALID,
    // without decoding the freshly supplied byte.
    const uint8_t more[] = {0x00};
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, more, sizeof(more)));
    TEST_ASSERT_EQUAL_INT(1, t.invalidated);
}

static void test_invalidate_precedence_over_incomplete (void)
{
    sofab_istream_t ctx;
    test_overindex_t t = {0};

    /* Same over-index element, but truncated before the sequence end: an open
     * sequence would normally be INCOMPLETE — the invalid verdict wins. */
    const uint8_t buffer[] = {0x06, 0xC2, 0x07, 0x0A, 0x78};

    sofab_istream_init(&ctx, _overindex_wrapper_cb, &t);
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, buffer, sizeof(buffer)));
}

/* A zero-element array binds a NULL destination without aborting.
 *
 * sofab_istream_read_array asserted `var != NULL` unconditionally, so a *valid*
 * message carrying an array field with count 0 aborted any asserts-enabled build.
 * A caller cannot avoid it: a growable destination resized to 0 is exactly this,
 * and std::vector::data() on an empty vector may return NULL. There is no payload
 * to write for a zero-element array, so there is no destination to require. */
static void _zero_count_array_cb (
    sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)size;
    (void)count;
    unsigned *seen = (unsigned *)usrptr;

    if (id == 0)
    {
        (*seen)++;
        /* NULL destination, zero elements — the case the precondition forbade. */
        sofab_istream_read_array_of_u8(ctx, NULL, 0);
    }
}

static void test_read_array_zero_count_accepts_null_destination (void)
{
    sofab_istream_t ctx;
    unsigned seen = 0;

    /* A top-level unsigned array field, id 0, count 0. */
    const uint8_t buffer[] = {0x03, 0x00};

    sofab_istream_init(&ctx, _zero_count_array_cb, &seen);
    TEST_ASSERT_EQUAL(SOFAB_RET_OK, sofab_istream_feed(&ctx, buffer, sizeof(buffer)));
    TEST_ASSERT_EQUAL(1, seen);
}

/* A decoder-raised INVALID is terminal, exactly like a callback-raised one.
 *
 * CORELIB_PLAN §5.2 puts INVALID in the "can more bytes change it? — no,
 * terminal" row, but that was documentation only: the verdict lasted a single
 * feed. The decoder stops mid-message and keeps its position, so the next feed
 * resynchronized on the bytes *after* the rejected construct and decoded them as
 * fresh fields — delivering values the message never framed, and eventually
 * landing on a field boundary and reporting SOFAB_RET_OK for a message it had
 * already rejected. A streaming caller feeding a socket sees exactly this.
 *
 * This matters most to a build with wire constructs compiled out
 * (SOFAB_DISABLE_*_SUPPORT), where the rejection is the whole contract — but the
 * defect is general, so it is pinned here on a malformation every build rejects:
 * a sequence end with no open sequence. */
static void _terminal_cb (
    sofab_istream_t *ctx, sofab_id_t id, size_t size, size_t count, void *usrptr)
{
    (void)ctx; (void)size; (void)count;
    unsigned *seen = (unsigned *)usrptr;

    seen[id < 8 ? id : 7]++;
}

static void test_msg_invalid_terminal_across_feeds (void)
{
    sofab_istream_t ctx;
    unsigned seen[8] = {0};

    /* id 1 = 42 | an unbalanced sequence end | id 2 = 7 */
    const uint8_t buffer[] = {0x08, 0x2A, 0x07, 0x10, 0x07};

    sofab_istream_init(&ctx, _terminal_cb, seen);

    /* fed one byte at a time, the way a streaming caller does */
    TEST_ASSERT_EQUAL(SOFAB_RET_INCOMPLETE,
        sofab_istream_feed(&ctx, &buffer[0], 1));
    TEST_ASSERT_EQUAL(SOFAB_RET_OK,
        sofab_istream_feed(&ctx, &buffer[1], 1));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, &buffer[2], 1));

    /* every byte after the verdict stays INVALID: never INCOMPLETE, never OK */
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, &buffer[3], 1));
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, &buffer[4], 1));

    /* the field standing after the rejected construct was never delivered */
    TEST_ASSERT_EQUAL_UINT(1, seen[1]);
    TEST_ASSERT_EQUAL_UINT(0, seen[2]);
}

static void test_msg_invalid_terminal_short_circuits_valid_bytes (void)
{
    sofab_istream_t ctx;
    unsigned seen[8] = {0};

    const uint8_t bad[]  = {0x07};        /* sequence end, nothing open */
    const uint8_t good[] = {0x08, 0x2A};  /* a perfectly well-formed field */

    sofab_istream_init(&ctx, _terminal_cb, seen);
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, bad, sizeof(bad)));

    /* a condemned stream decodes nothing further, however valid the bytes */
    TEST_ASSERT_EQUAL(SOFAB_RET_E_INVALID_MSG,
        sofab_istream_feed(&ctx, good, sizeof(good)));
    TEST_ASSERT_EQUAL_UINT(0, seen[1]);

    /* sofab_istream_init is the only way back */
    sofab_istream_init(&ctx, _terminal_cb, seen);
    TEST_ASSERT_EQUAL(SOFAB_RET_OK,
        sofab_istream_feed(&ctx, good, sizeof(good)));
    TEST_ASSERT_EQUAL_UINT(1, seen[1]);
}

#endif /* SEQUENCE && FIXLEN support */

int test_istream_main (void)
{
    UNITY_BEGIN();

    RUN_TEST(test_init);
    RUN_TEST(test_feed_buffer);
    RUN_TEST(test_feed_buffer_stream);
    RUN_TEST(test_wiretype_varint_for_fp32_skipped);
    RUN_TEST(test_wiretype_array_for_string_skipped);
    RUN_TEST(test_wiretype_string_for_u8_skipped);
    RUN_TEST(test_wiretype_skip_resyncs);
    RUN_TEST(test_wiretype_sequence_for_scalar_pops_decoder);
    RUN_TEST(test_usage_invalid_target_len_varint_unsigned);
    RUN_TEST(test_usage_invalid_target_len_varint_signed);
    RUN_TEST(test_read_nothing);

    RUN_TEST(test_id_max);

    RUN_TEST(test_msg_invalid_id_overflow);
    RUN_TEST(test_msg_invalid_varint_unsigned_varint_overflow);
    RUN_TEST(test_msg_invalid_varint_signed_varint_overflow);
    RUN_TEST(test_msg_invalid_fixlen_length_varint_overflow);
    RUN_TEST(test_msg_invalid_fixlen_length_limit_overflow);
    RUN_TEST(test_msg_invalid_array_count_varint_overflow);
    RUN_TEST(test_msg_invalid_array_count_limit_overflow);
    RUN_TEST(test_msg_array_count_zero_signed);
    RUN_TEST(test_msg_array_count_zero_unsigned);
    RUN_TEST(test_msg_array_count_zero_fixlen);
    RUN_TEST(test_msg_array_count_zero_resumes_next_field);
    RUN_TEST(test_msg_invalid_array_fixlen_type);
    RUN_TEST(test_msg_invalid_array_fixlen_string_blob_subtype);
    RUN_TEST(test_msg_invalid_nested_sequence_depth);
    RUN_TEST(test_msg_nested_sequence_depth_boundary_bound);
    RUN_TEST(test_msg_nested_sequence_depth_boundary_skipped);
    RUN_TEST(test_msg_invalid_nested_sequence_extra_end);
    RUN_TEST(test_msg_invalid_target_len_fixlen);
    RUN_TEST(test_msg_invalid_target_len_fixlen_string);
    RUN_TEST(test_msg_invalid_target_array_count_too_small);
    RUN_TEST(test_msg_target_array_partial_fill);
    RUN_TEST(test_msg_target_array_empty_into_sized_buffer);
    RUN_TEST(test_msg_target_array_fixlen_empty_into_sized_buffer);
    RUN_TEST(test_msg_target_array_fixlen_partial_fill);
    RUN_TEST(test_msg_invalid_target_array_fixlen_count_too_small);

    RUN_TEST(test_msg_incomplete_dangling_varint);
    RUN_TEST(test_msg_incomplete_partial_value_varint);
    RUN_TEST(test_msg_incomplete_truncated_fixlen);
    RUN_TEST(test_msg_invalid_varint_over_64bit);
    RUN_TEST(test_msg_invalid_varint_ten_continuation_bytes);
    RUN_TEST(test_msg_invalid_varint_ten_continuation_bytes_bytewise);
    RUN_TEST(test_msg_incomplete_nine_continuation_bytes);
    RUN_TEST(test_msg_invalid_varint_eleven_bytes);
    RUN_TEST(test_msg_valid_nonminimal_ten_byte_header_varint);
    RUN_TEST(test_msg_valid_ten_byte_varint_max_value);
    RUN_TEST(test_msg_invalid_varint_payload_bit_past_width);
    RUN_TEST(test_msg_invalid_varint_ten_continuation_at_value);
    RUN_TEST(test_msg_invalid_varint_ten_continuation_at_fixlen_word);
    RUN_TEST(test_msg_invalid_varint_ten_continuation_at_array_count);
    RUN_TEST(test_msg_invalid_fixlen_fp32_wrong_width_truncated);
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    RUN_TEST(test_msg_invalid_fixlen_fp64_wrong_width_truncated);
#endif
    RUN_TEST(test_msg_incomplete_fixlen_fp32_correct_width_truncated);
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
    RUN_TEST(test_msg_incomplete_fixlen_fp64_correct_width_truncated);
#endif

    RUN_TEST(test_read_unsigned_min);
    RUN_TEST(test_read_unsigned_max);
    RUN_TEST(test_read_signed_min);
    RUN_TEST(test_read_signed_max);
    RUN_TEST(test_read_i8);
    RUN_TEST(test_read_u8);
    RUN_TEST(test_read_i16);
    RUN_TEST(test_read_u16);
    RUN_TEST(test_read_i32);
    RUN_TEST(test_read_u32);
    RUN_TEST(test_read_i64);
    RUN_TEST(test_read_u64);
    RUN_TEST(test_read_fp32);
    RUN_TEST(test_read_fp64);
    RUN_TEST(test_read_boolean);
    RUN_TEST(test_read_boolean_tolerant);
#if !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
    RUN_TEST(test_read_array_of_boolean_tolerant);
#endif
    RUN_TEST(test_read_fp32);
    RUN_TEST(test_read_fp64);
    RUN_TEST(test_read_string);
    RUN_TEST(test_read_string_empty);
    RUN_TEST(test_read_blob);
    RUN_TEST(test_read_blob_empty);

    RUN_TEST(test_read_array_of_i8);
    RUN_TEST(test_read_array_of_i8_varint_count);
    RUN_TEST(test_read_array_of_u8);
    RUN_TEST(test_read_array_of_i16);
    RUN_TEST(test_read_array_of_u16);
    RUN_TEST(test_read_array_of_i32);
    RUN_TEST(test_read_array_of_u32);
    RUN_TEST(test_read_array_of_i64);
    RUN_TEST(test_read_array_of_u64);
    RUN_TEST(test_read_array_of_fp32);
    RUN_TEST(test_read_array_of_fp32_specials);
    RUN_TEST(test_read_array_of_fp64);
    RUN_TEST(test_read_array_of_fp64_specials);

    RUN_TEST(test_read_nested_sequence);
    RUN_TEST(test_msg_incomplete_open_sequence);
    RUN_TEST(test_read_nested_sequence_skip);
    RUN_TEST(test_read_nested_sequence_skip_with_array);
    RUN_TEST(test_read_nested_sequence_skip_multilevel);

#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
    RUN_TEST(test_invalidate_over_index_rejects);
    RUN_TEST(test_invalidate_in_range_accepts);
    RUN_TEST(test_invalidate_sticky_across_feeds);
    RUN_TEST(test_invalidate_precedence_over_incomplete);
    RUN_TEST(test_read_array_zero_count_accepts_null_destination);
    RUN_TEST(test_msg_invalid_terminal_across_feeds);
    RUN_TEST(test_msg_invalid_terminal_short_circuits_valid_bytes);
#endif

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) && !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
    RUN_TEST(test_fp32_nan_reencodes_canonically);
    RUN_TEST(test_fp64_nan_reencodes_canonically);
#endif

    RUN_TEST(test_msg_invalid_seqend_id_overflow);
    RUN_TEST(test_msg_valid_seqend_id_at_id_max);
    RUN_TEST(test_msg_valid_seqend_nonzero_id);
    RUN_TEST(test_msg_valid_seqend_nonminimal);
#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
    RUN_TEST(test_msg_valid_nonminimal_fixlen_word);
    RUN_TEST(test_msg_incomplete_fixlen_word_cut_on_reserved_subtype);
    RUN_TEST(test_chunk_is_borrowed_only_for_the_feed_call);
    RUN_TEST(test_oneshot_buffer_is_borrowed_only_for_the_call);
#endif
#if !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
    RUN_TEST(test_msg_valid_nonminimal_element_count);
#endif

    RUN_TEST(test_read_full_scale_example);

    return UNITY_END();
}
