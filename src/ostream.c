/*!
 * @file ostream.c
 * @brief SofaBuffers C - Output stream encoder for Sofab messages.
 *
 * SPDX-License-Identifier: MIT
 */

#define SOFAB_OSTREAM_C

/* includes *******************************************************************/
#include "sofab/ostream.h"
#include "sofab/utf8.h"

#include <assert.h>

/* constants ******************************************************************/

/* macros *********************************************************************/
/*!
 * @brief Keep a shared helper out of line so its one copy is reused.
 *
 * Several writers share a common prefix (header + varint) or body (the varint
 * array loop). Forcing those helpers out of line makes the toolchain emit a
 * single copy instead of inlining — and thus duplicating — them into every
 * caller, which is a net size win on the small targets this corelib targets.
 * Falls back to nothing on compilers without the attribute (the code stays
 * correct, just potentially inlined).
 */
#if defined(__GNUC__)
# define SOFAB_NOINLINE __attribute__((noinline))
#else
# define SOFAB_NOINLINE
#endif

/*!
 * @brief Host byte order, and which half of an fp64 comes first in memory.
 */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
# define SOFAB_BIG_ENDIAN
# define SOFAB_HI 0
# define SOFAB_LO 1
#else
# define SOFAB_HI 1
# define SOFAB_LO 0
#endif

/* types **********************************************************************/

/* prototypes *****************************************************************/

/* static vars ****************************************************************/

/* functions ******************************************************************/

/*!
 * @brief ZigZag-encode a signed value to an unsigned one.
 *
 * Maps small-magnitude signed values to small unsigned values so they encode
 * compactly as a varint.
 *
 * @param v  Signed value to transform.
 * @return The ZigZag-encoded unsigned value.
 */
static inline sofab_unsigned_t _zigzag_encode (sofab_signed_t v)
{
    const int bits = sizeof(v) * 8;
    // Cast to unsigned before shifting: left-shifting a negative signed value
    // is undefined behavior (C11 6.5.7/4) and trips -fsanitize=undefined. The
    // sign-extending right shift below is implementation-defined on two's-
    // complement targets, which is what SofaBuffers assumes.
    return (((sofab_unsigned_t)v) << 1) ^ (sofab_unsigned_t)(v >> (bits - 1));
}

/*!
 * @brief Hand the buffered bytes to the flush callback.
 *
 * The cursor is reset **before** the callback runs, not after. CORELIB_PLAN
 * §5.1 states the start offset over the *installation* rather than the buffer:
 * a sofab_ostream_buffer_set() the callback makes begins a new installation
 * whose cursor starts at *that call's* offset, and that is how a sink reserves
 * framing-header room in every flushed unit. Resetting after the return would
 * silently discard the offset the callback just installed -- the buffer swap
 * would survive and the reservation would not, so every unit but the first
 * would have its header room overwritten.
 *
 * Resetting first also states the other half of the same rule: a sink that
 * copied and returns without installing anything leaves this reset standing
 * and the encoder resumes at offset 0.
 *
 * Caller checks @c ctx->flush; @p ctx->buffer and the byte count are read
 * before the call, so the callback is free to install anything it likes.
 *
 * @param ctx   Output stream context.
 */
static void _drain (sofab_ostream_t *ctx)
{
    uint8_t *data = ctx->buffer;
    size_t used = (size_t)(ctx->offset - data);

    ctx->offset = data;
    ctx->flush(ctx, data, used, ctx->usrptr);
}

/*!
 * @brief Push a single byte to the buffer, flushing first if it is full.
 *
 * If the buffer is full and a flush callback is set, it is invoked and the
 * cursor reset; without a callback a full buffer is an overflow.
 *
 * Out of line in a size-optimized build while it has two callers (the varint and
 * the fixlen writer): the compiler would otherwise inline a copy into each. With
 * one caller left, inlining is the smaller choice and stays the compiler's.
 *
 * @param ctx   Output stream context.
 * @param byte  Byte to append.
 * @return SOFAB_RET_OK on success, SOFAB_RET_E_BUFFER_FULL on overflow (buffer
 *         full and no flush callback).
 */
#if defined(__OPTIMIZE_SIZE__) && !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
SOFAB_NOINLINE
#endif /* defined(__OPTIMIZE_SIZE__) && !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) */
static sofab_ret_t _push_byte (sofab_ostream_t *ctx, uint8_t byte)
{
    if (ctx->offset >= ctx->bufend)
    {
        // buffer full, flush if possible
        if (ctx->flush)
        {
            _drain(ctx);
        }
        else
        {
            // no flush callback, return buffer overflow
            return SOFAB_RET_E_BUFFER_FULL;
        }

        /* The callback may have installed a buffer that starts out full -- an
         * offset at its end, or no length to speak of. There is no room to
         * write into and nothing further to flush, so report it rather than
         * run past the end. Before the cursor honoured the installed offset
         * this could not happen: the post-flush reset forced the cursor to the
         * buffer start, which guaranteed room. */
        if (ctx->offset >= ctx->bufend)
        {
            return SOFAB_RET_E_BUFFER_FULL;
        }
    }

    *ctx->offset++ = byte;

    return SOFAB_RET_OK;
}

/*!
 * @brief Write an unsigned value to the buffer as a LEB128 varint.
 *
 * @param ctx    Output stream context.
 * @param value  Unsigned value to encode.
 * @return SOFAB_RET_OK on success, SOFAB_RET_E_BUFFER_FULL on overflow.
 */
static sofab_ret_t _varint_encode (sofab_ostream_t *ctx, sofab_unsigned_t value)
{
    sofab_ret_t ret;

    do
    {
        uint8_t b = value & 0x7F;
        value >>= 7;
        if (value) b |= 0x80;
        if ((ret = _push_byte(ctx, b)) != SOFAB_RET_OK)
        {
            return ret;
        }
    } while (value != 0);

    return SOFAB_RET_OK;
}

/*!
 * @brief Combine a value and a 3-bit type tag into a single field header word.
 *
 * Shifts @p var left by 3 and packs @p type into the low 3 bits, ready to be
 * emitted as a varint.
 *
 * @param var   Value to shift into the upper bits (e.g. field id or length).
 * @param type  3-bit type tag to store in the low bits.
 * @return The combined @c (var<<3)|type word.
 */
static sofab_unsigned_t _type_encode (sofab_unsigned_t var, int type)
{
    return ((var << 3) | (type & 0x07));
}

#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
/*!
 * @brief Write out the held-back sequence headers, outermost first.
 *
 * Runs at most once per non-default sequence, never per field, so it is kept out
 * of line: the hot writers only pay the npending test.
 *
 * On SOFAB_RET_E_BUFFER_FULL the ids that did NOT reach the buffer stay pending:
 * they are shifted down so ctx->pending still holds exactly the still-unwritten
 * (innermost) run, and it still is a suffix of the open sequences — the ones
 * dropped from it are on the wire, framed. Without that, a partial commit would
 * forget the rest of the run, and the matching sofab_ostream_write_sequence_end()
 * calls would emit end markers for headers that were never written, leaving an
 * unbalanced (INVALID) stream even for a caller that installs a fresh buffer via
 * sofab_ostream_buffer_set() and retries. Retained is not the same as atomic: the
 * header that hit the wall may already have pushed the low bytes of its varint,
 * exactly as every other writer here can (see _push_byte) — the retained run is
 * what keeps the *bookkeeping* consistent, not a rollback of the buffer.
 *
 * @param ctx  Output stream context.
 * @return SOFAB_RET_OK on success, otherwise an sofab_ret_t error code.
 */
SOFAB_NOINLINE
static sofab_ret_t _commit_pending (sofab_ostream_t *ctx)
{
    sofab_ret_t ret = SOFAB_RET_OK;
    uint8_t n = ctx->npending;
    uint8_t i = 0;

    for (; i < n; i++)
    {
        if ((ret = _varint_encode(ctx, _type_encode(ctx->pending[i],
                                                   SOFAB_TYPE_SEQUENCE_START))) != SOFAB_RET_OK)
        {
            break;
        }
    }

    /* Keep the ids from i on -- everything before it is framed already. On the
     * success path i == n, so this is "npending = 0" plus an empty loop. */
    ctx->npending = (uint8_t)(n - i);
    for (uint8_t k = 0; k < ctx->npending; k++)
    {
        ctx->pending[k] = ctx->pending[i + k];
    }

    return ret;
}
#endif /* SEQUENCE && LAZY_SEQ */

/*!
 * @brief Write a field header (id + type) to the buffer as a varint.
 *
 * @param ctx   Output stream context.
 * @param id    Field identifier (rejected if greater than @ref SOFAB_ID_MAX).
 * @param type  Field type tag.
 * @return SOFAB_RET_OK on success, SOFAB_RET_E_ARGUMENT for an out-of-range id,
 *         or SOFAB_RET_E_BUFFER_FULL on overflow.
 */
SOFAB_NOINLINE
static sofab_ret_t _write_id_type (sofab_ostream_t *ctx, sofab_id_t id, sofab_type_t type)
{
    if (id > SOFAB_ID_MAX)
    {
        return SOFAB_RET_E_ARGUMENT;
    }

#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
    /* Every writer funnels through here, so this is where a held-back sequence
     * run is committed: the field about to be written is content, which means
     * every enclosing sequence is non-default and must be framed after all
     * (MESSAGE_SPEC §2, see sofab_ostream_write_sequence_begin_lazy). */
    if (ctx->npending != 0
        && type != SOFAB_TYPE_SEQUENCE_START && type != SOFAB_TYPE_SEQUENCE_END)
    {
        sofab_ret_t cret = _commit_pending(ctx);
        if (cret != SOFAB_RET_OK)
        {
            return cret;
        }
    }
#endif /* SEQUENCE && LAZY_SEQ */

    return _varint_encode(ctx, _type_encode(id, type));
}

/*!
 * @brief Emit a field's (id, type) header followed by one varint payload.
 *
 * This id/type header + trailing varint is the common prefix of every writer:
 * for a scalar the payload is the (possibly ZigZag-encoded) value; for a fixlen
 * field it is the length/subtype word; for an array it is the element count.
 * Factoring it here (a single out-of-line copy) keeps that prefix — and its
 * overflow handling — from being duplicated across all the writers.
 *
 * @param ctx      Output stream context.
 * @param id       Field identifier.
 * @param type     Wire type tag.
 * @param payload  Varint payload to append after the header.
 * @return SOFAB_RET_OK on success, or an sofab_ret_t error code.
 */
SOFAB_NOINLINE
static sofab_ret_t _write_id_varint (
    sofab_ostream_t *ctx, sofab_id_t id, sofab_type_t type, sofab_unsigned_t payload)
{
    sofab_ret_t ret;

    if ((ret = _write_id_type(ctx, id, type)) != SOFAB_RET_OK)
    {
        return ret;
    }

    return _varint_encode(ctx, payload);
}

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
/*!
 * @brief Array flag on the type argument of @ref _write_fixlen, and the mask that
 *        leaves the type.
 *
 * The flag is the first bit above the subtype tag. Without array support both
 * are chosen so that the array branch and the masking fold away.
 */
#if !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
# define SOFAB_FIXLEN_ARRAY     0x08
# define SOFAB_FIXLEN_TYPE_MASK 0x07
#else
# define SOFAB_FIXLEN_ARRAY     0
# define SOFAB_FIXLEN_TYPE_MASK (~0)
#endif /* !defined(SOFAB_DISABLE_ARRAY_SUPPORT) */

/*!
 * @brief Test for a type whose payload is a float in this build.
 *
 * Without FP64 support the fp64 subtype is no part of the format, so there is
 * nothing to recognise.
 */
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
# define SOFAB_IS_FLOAT(type) ((type) <= SOFAB_FIXLENTYPE_FP64)
#else
# define SOFAB_IS_FLOAT(type) ((type) == SOFAB_FIXLENTYPE_FP32)
#endif /* !defined(SOFAB_DISABLE_FP64_SUPPORT) */

/*!
 * @brief Shared body of the scalar and the array fixlen writer.
 *
 * Emits the field header, for an array the element count, the fixlen_word and
 * then the payload. The two forms differ in nothing but that count, so one copy
 * serves both.
 *
 * Floats are the one payload that is looked at: every NaN is written as the
 * canonical one, 0x7FC00000 or 0x7FF8000000000000 (CORELIB_PLAN §4.6, §6.5).
 * The test is on the bits as an integer, so no compiler option such as
 * -ffast-math can remove it, and on a copy, so @p data may have any alignment.
 * The copy is a byte loop rather than a memcpy: nothing else in this file needs
 * libc, and an image that does not link memcpy yet would pay for all of it. Its
 * reads are volatile because GCC turns the plain loop back into that call.
 *
 * @param ctx    Output stream context.
 * @param id     Field identifier.
 * @param data   Pointer to the bytes to write.
 * @param size   For an array the number of elements, for a scalar the size in
 *               bytes. The width of a float follows from its type instead.
 * @param flags  Fixed-length type, with @ref SOFAB_FIXLEN_ARRAY set for an array,
 *               which must be one of floats.
 * @return SOFAB_RET_OK on success, or an sofab_ret_t error code.
 */
static sofab_ret_t _write_fixlen (
    sofab_ostream_t *ctx, sofab_id_t id, const void *data,
    size_t size, int flags)
{
    /* Advanced only where a float is read: any other payload has one element, and
     * an empty one may be (NULL, 0). */
    const uint8_t *next = (const uint8_t *)data;
    const int type = flags & SOFAB_FIXLEN_TYPE_MASK;
    size_t count = 1;
    sofab_ret_t ret;

    if ((flags & SOFAB_FIXLEN_ARRAY) != 0)
    {
        count = size;
        ret = _write_id_varint(ctx, id, SOFAB_TYPE_FIXLENARRAY, count);
    }
    else
    {
        ret = _write_id_type(ctx, id, SOFAB_TYPE_FIXLEN);
    }

    if (ret != SOFAB_RET_OK)
    {
        return ret;
    }

    if (SOFAB_IS_FLOAT(type))
    {
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
        size = (size_t)4 << type;
#else
        size = 4;
#endif /* !defined(SOFAB_DISABLE_FP64_SUPPORT) */
    }

    // The fixlen_word (element width + subtype) is ALWAYS written, even for a
    // zero-count array. Otherwise an empty fp32 and an empty fp64 array would be
    // wire-identical ([header][count=0]) and a decoder could not tell them apart.
    // A zero-count array is thus [header][count=0][fixlen_word], with no payload.
    if ((ret = _varint_encode(ctx, _type_encode(size, type))) != SOFAB_RET_OK)
    {
        return ret;
    }

    for (; count > 0; count--)
    {
        const uint8_t *bytes = next;

#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
        uint32_t word[2];

        if (SOFAB_IS_FLOAT(type))
        {
            /* The value goes to the end of word[] that holds the exponent, so
             * word[SOFAB_HI] is the upper half of an fp64 and all of an fp32,
             * whose other half stays zero. */
            word[SOFAB_LO] = 0;
            uint8_t *copy = (uint8_t *)word;
# if !defined(SOFAB_BIG_ENDIAN)
            copy += sizeof(word) - size;
# endif /* !defined(SOFAB_BIG_ENDIAN) */
            bytes = copy;
            size_t n = size;
            do
            {
                n--;
                copy[n] = ((const volatile uint8_t *)next)[n];
            } while (n != 0);
            next += size;

            /* Infinity without its sign bit: 0xFF000000 for fp32, 0xFFE00000 for
             * fp64, which has three more exponent bits. Anything above it is a
             * NaN, and for an fp64 the low half decides when the upper halves
             * are equal. */
            uint32_t inf = (uint32_t)((int32_t)0xFF000000 >> (type * 3));
            if ((word[SOFAB_HI] << 1) >= inf + (word[SOFAB_LO] == 0))
            {
                /* The same exponent plus the quiet bit, sign clear. */
                word[SOFAB_HI] = (uint32_t)((int32_t)inf >> 1) >> 1;
                word[SOFAB_LO] = 0;
            }
        }
#else
        uint32_t word;

        if (SOFAB_IS_FLOAT(type))
        {
            uint8_t *copy = (uint8_t *)&word;
            bytes = copy;
            size_t n = sizeof(word);
            do
            {
                n--;
                copy[n] = ((const volatile uint8_t *)next)[n];
            } while (n != 0);
            next += sizeof(word);
            if ((uint32_t)(word << 1) > UINT32_C(0xFF000000))
            {
                word = UINT32_C(0x7FC00000);
            }
        }
#endif /* !defined(SOFAB_DISABLE_FP64_SUPPORT) */

        for (size_t i = 0; i < size; i++)
        {
#if defined(SOFAB_BIG_ENDIAN)
            // A float is little-endian on the wire; every other payload is bytes.
            uint8_t byte = SOFAB_IS_FLOAT(type) ? bytes[size - 1 - i] : bytes[i];
#else
            uint8_t byte = bytes[i];
#endif /* defined(SOFAB_BIG_ENDIAN) */
            if ((ret = _push_byte(ctx, byte)) != SOFAB_RET_OK)
            {
                return ret;
            }
        }
    }

    return SOFAB_RET_OK;
}
#endif /* !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) */

//

/* Stand-in for a zero-length buffer handed over as NULL.
 *
 * A (pointer, length) pair of (NULL, 0) is what std::vector<uint8_t>::data()
 * yields for an empty vector, and the generated C++ one-shot encode of a
 * FIELD-LESS message installs exactly that (generator#738): MESSAGE_SPEC §2
 * makes the all-default message the empty byte string, so a zero-length buffer
 * is the right size for it, and §5.1 already admits one ("a buffer installed
 * without a sink is subject to no minimum"). The two install functions below
 * therefore accept a null pointer at length 0 -- the same precondition every
 * other (pointer, length) pair in this API states -- and point the cursor here
 * rather than at NULL, so no pointer arithmetic in this file is ever performed
 * on a null pointer (undefined before C23, and -fsanitize=undefined reports
 * it). With buflen == 0 the cursor starts at the end of the buffer, so this
 * byte can never be read or written and every stream may share it.
 */
static uint8_t _empty_buffer;

extern void sofab_ostream_init (
    sofab_ostream_t *ctx, uint8_t *buffer, size_t buflen, size_t offset,
    sofab_ostream_flush_cb_t flush, void *usrptr)
{
    assert(ctx != NULL);

    ctx->flush = flush;
    ctx->usrptr = usrptr;
#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
    /* No sequence is open yet, so nothing is held back. The pending[] slots
     * themselves stay untouched -- npending bounds every read of them. */
    ctx->npending = 0;
#endif /* SEQUENCE && LAZY_SEQ */

    /* The buffer half IS the mid-stream installation, preconditions included:
     * the sink is already in place above, so the §5.1 minimum is checked
     * against the one this stream will actually drain through. One
     * implementation of the install rules, not two. */
    sofab_ostream_buffer_set(ctx, buffer, buflen, offset);
}

extern size_t sofab_ostream_flush (sofab_ostream_t *ctx)
{
    size_t used;

    assert(ctx != NULL);

    used = (size_t)(ctx->offset - ctx->buffer);
    if (ctx->flush && used)
    {
        _drain(ctx);
    }

    return used;
}

extern size_t sofab_ostream_bytes_used (sofab_ostream_t *ctx)
{
    assert(ctx != NULL);

    return (size_t)(ctx->offset - ctx->buffer);
}

extern void sofab_ostream_buffer_set	(
    sofab_ostream_t *ctx, uint8_t *buffer, size_t buflen, size_t offset)
{
    assert(ctx != NULL);
    assert(buflen == 0 || buffer != NULL);   /* see _empty_buffer above */
    /* CORELIB_PLAN §5.1 binds SOFAB_MIN_OUTPUT_BUFFER to a buffer installed
     * *with* a sink, "and on no other" (§13). A buffer without one can be
     * arbitrarily small -- no flush can occur, so nothing can be split, and it
     * either holds the message or reports SOFAB_RET_E_BUFFER_FULL. That case
     * has to stay exact: the all-default message is the empty byte string
     * (MESSAGE_SPEC §2), so a zero-length buffer is a legitimate installation
     * and offset == buflen is a legitimate (immediately full) cursor. */
    assert(offset <= buflen);
    assert(ctx->flush == NULL || buflen - offset >= SOFAB_MIN_OUTPUT_BUFFER);

    if (buffer == NULL)
    {
        buffer = &_empty_buffer;
    }

    ctx->buffer = buffer;
    ctx->offset = buffer + offset;
    ctx->bufend = buffer + buflen;
}

extern sofab_ret_t sofab_ostream_write_unsigned (
    sofab_ostream_t *ctx, sofab_id_t id, sofab_unsigned_t value)
{
    assert(ctx != NULL);

    return _write_id_varint(ctx, id, SOFAB_TYPE_VARINT_UNSIGNED, value);
}

extern sofab_ret_t sofab_ostream_write_signed (
    sofab_ostream_t *ctx, sofab_id_t id, sofab_signed_t value)
{
    assert(ctx != NULL);

    return _write_id_varint(ctx, id, SOFAB_TYPE_VARINT_SIGNED, _zigzag_encode(value));
}

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
extern sofab_ret_t sofab_ostream_write_fixlen (
    sofab_ostream_t *ctx, sofab_id_t id, const void *data, int32_t datalen,
    sofab_fixlentype_t type)
{
    assert(ctx != NULL);
    assert(datalen == 0 || data != NULL);
    // a float has the one width its type names
    assert(!SOFAB_IS_FLOAT(type) || datalen == 4 << (int)type);

#if SOFAB_FIXLEN_MAX < INT32_MAX
    /* The format ceiling binds the encoder too (CORELIB_PLAN §6.2 states it over
     * the wire format, not over one direction of it). Without this the declared
     * length would be written from the full int32_t while the payload copy
     * narrows to size_t — a header announcing N bytes followed by N mod
     * (SIZE_MAX+1) of them, which is a corrupt stream produced from a
     * well-formed call rather than a rejected one.
     *
     * Compiled out where the parameter type already enforces the ceiling: with
     * SOFAB_FIXLEN_MAX == INT32_MAX no int32_t can exceed it, and the comparison
     * would be both dead .text and a -Wtype-limits error. It is live only on a
     * profile that took the §6.2 allowance to lower the ceiling. */
    if ((uintmax_t)datalen > (uintmax_t)SOFAB_FIXLEN_MAX)
    {
        return SOFAB_RET_E_ARGUMENT;
    }
#endif /* SOFAB_FIXLEN_MAX < INT32_MAX */

#if SOFAB_STRICT_UTF8
    // A `string` value MUST be valid UTF-8 (MESSAGE_SPEC §8); refuse a non-UTF-8
    // one with the invalid-argument error before any bytes are emitted. This is
    // the encode-side half of the symmetric strict check and enforces the
    // producer-side MUST NOT: without it a strict ecosystem's own encoders could
    // emit bytes its decoders reject (CORELIB_PLAN §6.4). Only STRING is checked
    // - a blob is opaque bytes and is never validated.
    if (type == SOFAB_FIXLENTYPE_STRING &&
        !sofab_utf8_valid((const uint8_t *)data, (size_t)datalen))
    {
        return SOFAB_RET_E_ARGUMENT;
    }
#endif /* SOFAB_STRICT_UTF8 */

    return _write_fixlen(ctx, id, data, (size_t)datalen, (int)type);
}
#endif /* !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) */

#if !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
/*!
 * @brief Shared body for the unsigned/signed varint array writers.
 *
 * Emits the field header, the element count, then each element as a varint.
 * @p is_signed selects the wire type, the sign-extending element load and the
 * ZigZag transform; the two public writers are thin wrappers over this so the
 * header/count/loop machinery is emitted only once.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param data           Pointer to the element array.
 * @param element_count  Number of elements.
 * @param element_size   Size of each element in bytes.
 * @param is_signed      Non-zero for the signed (ZigZag) path.
 * @return SOFAB_RET_OK on success, or an sofab_ret_t error code.
 */
SOFAB_NOINLINE
static sofab_ret_t _write_varint_array (
    sofab_ostream_t *ctx, sofab_id_t id, const void *data,
    int32_t element_count, int32_t element_size, int is_signed)
{
    sofab_ret_t ret;

#if SOFAB_ARRAY_MAX < INT32_MAX
    /* The encode-side half of the §6.2 count ceiling; see the matching check in
     * sofab_ostream_write_fixlen for why it exists and why it is #if-gated. */
    if ((uintmax_t)element_count > (uintmax_t)SOFAB_ARRAY_MAX)
    {
        return SOFAB_RET_E_ARGUMENT;
    }
#endif /* SOFAB_ARRAY_MAX < INT32_MAX */

    if ((ret = _write_id_varint(ctx, id,
            is_signed ? SOFAB_TYPE_VARINTARRAY_SIGNED
                      : SOFAB_TYPE_VARINTARRAY_UNSIGNED,
            (sofab_unsigned_t)element_count)) != SOFAB_RET_OK)
    {
        return ret;
    }

    const uint8_t *ptr = (const uint8_t*)data;
    for (int32_t i = 0; i < element_count; i++)
    {
        // Both signednesses read the same bytes and differ only in how they are
        // re-signed afterwards, so one width dispatch serves them and the
        // element loop carries a single 1/2/4/8 load chain.
        sofab_unsigned_t enc;

        if (element_size == 1)
            enc = *(const uint8_t *)ptr;
        else if (element_size == 2)
            enc = *(const uint16_t *)ptr;
        else if (element_size == 4)
            enc = *(const uint32_t *)ptr;
#if !defined(SOFAB_DISABLE_INT64_SUPPORT)
        else if (element_size == 8)
            enc = *(const uint64_t *)ptr;
#endif /* !defined(SOFAB_DISABLE_INT64_SUPPORT) */
        else
            // unsupported element size (8 requires 64-bit value support)
            return SOFAB_RET_E_ARGUMENT;

        if (is_signed)
        {
            // Re-sign the loaded low bytes, then ZigZag them. A cast per width,
            // not a shift by a computed amount: the widths are a fixed set, so
            // each arm is a single sign-extend instruction, while a variable
            // shift of a 64-bit value costs a multi-instruction sequence on a
            // 32-bit target (measured: 36 bytes on Cortex-M3/M7/M55).
            sofab_signed_t value;
            switch (element_size)
            {
                case 1:  value = (int8_t)enc;  break;
                case 2:  value = (int16_t)enc; break;
                case 4:  value = (int32_t)enc; break;
                default: value = (sofab_signed_t)enc; break; /* full width */
            }
            enc = _zigzag_encode(value);
        }

        if ((ret = _varint_encode(ctx, enc)) != SOFAB_RET_OK)
        {
            return ret;
        }

        ptr += element_size;
    }

    return SOFAB_RET_OK;
}

extern sofab_ret_t sofab_ostream_write_array_of_unsigned (
    sofab_ostream_t *ctx, sofab_id_t id, const void *data,
    int32_t element_count, int32_t element_size)
{
    assert(ctx != NULL);
    assert(element_count >= 0); /* zero-count arrays are legal */
    assert(data != NULL || element_count == 0); /* data unused when empty */
    assert(element_size > 0);

    return _write_varint_array(ctx, id, data, element_count, element_size, 0);
}

extern sofab_ret_t sofab_ostream_write_array_of_signed (
    sofab_ostream_t *ctx, sofab_id_t id, const void *data,
    int32_t element_count, int32_t element_size)
{
    assert(ctx != NULL);
    assert(element_count >= 0); /* zero-count arrays are legal */
    assert(data != NULL || element_count == 0); /* data unused when empty */
    assert(element_size > 0);

    return _write_varint_array(ctx, id, data, element_count, element_size, 1);
}

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
extern sofab_ret_t sofab_ostream_write_array_of_fixlen (
    sofab_ostream_t *ctx, sofab_id_t id, const void *data,
    int32_t element_count, int32_t element_size,
    sofab_fixlentype_t type)
{
    assert(ctx != NULL);
    assert(element_count >= 0); /* zero-count arrays are legal */
    assert(data != NULL || element_count == 0); /* data unused when empty */
    assert(element_size > 0);

    // only FP32 and FP64 are supported for fixlen arrays
    assert(SOFAB_IS_FLOAT(type));
    assert(element_size == 4 << (int)type);
    (void)element_size; /* the width follows from the type */

#if SOFAB_ARRAY_MAX < INT32_MAX
    /* Same §6.2 count ceiling as _write_varint_array; see there. */
    if ((uintmax_t)element_count > (uintmax_t)SOFAB_ARRAY_MAX)
    {
        return SOFAB_RET_E_ARGUMENT;
    }
#endif /* SOFAB_ARRAY_MAX < INT32_MAX */

    return _write_fixlen(ctx, id, data, (size_t)element_count, (int)type | SOFAB_FIXLEN_ARRAY);
}
#endif /* !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) */
#endif /* !defined(SOFAB_DISABLE_ARRAY_SUPPORT) */

#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT)
extern sofab_ret_t sofab_ostream_write_sequence_begin (sofab_ostream_t *ctx, sofab_id_t id)
{
    sofab_ret_t ret;

    assert(ctx != NULL);

    /* A framed sequence is content for everything enclosing it. Committing here
     * also keeps ctx->pending a suffix of the open sequences, which
     * sofab_ostream_write_sequence_end() relies on. */
#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
    if (ctx->npending != 0 && (ret = _commit_pending(ctx)) != SOFAB_RET_OK)
    {
        return ret;
    }
#endif /* SEQUENCE && LAZY_SEQ */

    if ((ret = _write_id_type(ctx, id, SOFAB_TYPE_SEQUENCE_START)) != SOFAB_RET_OK)
    {
        return ret;
    }

    return SOFAB_RET_OK;
}

#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
extern sofab_ret_t sofab_ostream_write_sequence_begin_lazy (sofab_ostream_t *ctx, sofab_id_t id)
{
    sofab_ret_t ret;

    assert(ctx != NULL);

    if (id > SOFAB_ID_MAX)
    {
        return SOFAB_RET_E_ARGUMENT;
    }

    if (ctx->npending < SOFAB_LAZY_SEQ_DEPTH)
    {
        ctx->pending[ctx->npending++] = id;
        return SOFAB_RET_OK;
    }

    /* Deeper than the hold-back window: commit the run and frame eagerly, which
     * keeps the suffix invariant above. Valid, just not canonical if this
     * sequence turns out to be all-default. */
    if ((ret = _commit_pending(ctx)) != SOFAB_RET_OK)
    {
        return ret;
    }

    return _write_id_type(ctx, id, SOFAB_TYPE_SEQUENCE_START);
}

extern sofab_ret_t sofab_ostream_write_sequence_end_keep (sofab_ostream_t *ctx)
{
    sofab_ret_t ret;

    assert(ctx != NULL);

    /* Like a write: emit the held-back headers first, then the end marker, so a
     * sequence that never got content still reaches the wire as begin + end
     * (MESSAGE_SPEC §5.1 -- element presence carries the array length). */
    if (ctx->npending != 0 && (ret = _commit_pending(ctx)) != SOFAB_RET_OK)
    {
        return ret;
    }

    return _write_id_type(ctx, 0, SOFAB_TYPE_SEQUENCE_END);
}
#endif /* SEQUENCE && LAZY_SEQ */

extern sofab_ret_t sofab_ostream_write_sequence_end (sofab_ostream_t *ctx)
{
    sofab_ret_t ret;

    assert(ctx != NULL);

    /* The innermost open sequence is the last held-back one, if any: it had no
     * content, so the whole field is omitted -- header and end marker both
     * (MESSAGE_SPEC §2). */
#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
    if (ctx->npending != 0)
    {
        ctx->npending--;
        return SOFAB_RET_OK;
    }
#endif /* SEQUENCE && LAZY_SEQ */

    if ((ret = _write_id_type(ctx, 0, SOFAB_TYPE_SEQUENCE_END)) != SOFAB_RET_OK)
    {
        return ret;
    }

    return SOFAB_RET_OK;
}
#endif /* !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) */
