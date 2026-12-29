/*!
 * @file ostream.h
 * @brief SofaBuffers C - Output stream encoder for Sofab messages.
 *
 * This module implements a streaming encoder for SofaBuffers (Sofab), a compact,
 * TLV-like (Type-Length-Value) binary message format. The encoder writes
 * fields into a user-provided buffer and calls a user-supplied flush callback
 * when the buffer is full or when the user explicitly requests a flush.
 *
 * Typical usage:
 *  - Initialize an sofab_ostream_t with sofab_ostream_init(), providing a buffer
 *    and optionally a flush callback.
 *  - Use the sofab_ostream_write_*() functions to append fields (unsigned,
 *    signed, fixed-length, arrays, nested sequences).
 *  - If a flush callback is provided, it will be invoked automatically when
 *    the internal buffer needs space; the callback is responsible for handling
 *    (sending, persisting) the buffered bytes and usually calls
 *    sofab_ostream_buffer_set() to provide a fresh buffer.
 *  - Call sofab_ostream_flush() to flush any remaining bytes before teardown.
 *
 * Ownership and semantics (brief):
 *  - The sofab_ostream_t holds pointers into a buffer supplied by the caller.
 *    The stream never allocates or frees that buffer. The caller owns the
 *    memory and must ensure it remains valid until replaced with
 *    sofab_ostream_buffer_set() or the stream is destroyed.
 *  - The flush callback is optional (may be NULL). If NULL and the buffer
 *    becomes full, write calls will return an appropriate error code.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SOFAB_OSTREAM_H
#define SOFAB_OSTREAM_H

/**
 * @defgroup c_api C API
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

#ifndef SOFAB_OSTREAM_C
# define SOFAB_OSTREAM_EXTERN extern
#else
# define SOFAB_OSTREAM_EXTERN
#endif

/* includes *******************************************************************/
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "sofab/sofab.h"

/* types **********************************************************************/

/*!
 * @brief Opaque Sofab output stream context.
 *
 * This structure holds all state related to the incremental encoding of
 * Sofab-encoded data. Users should not access its fields directly; instead,
 * they interact with it through the provided API.
 */
typedef struct sofab_ostream sofab_ostream_t;

/*!
 * @brief Output stream flush callback type.
 *
 * The flush callback is invoked when the output stream needs to free or hand
 * off previously written bytes (for example, when the internal buffer is full
 * or when sofab_ostream_flush() is called). The callback implementation is
 * responsible for processing the bytes (e.g. sending them over a transport,
 * writing to storage) and for providing, if desired, a new buffer through
 * sofab_ostream_buffer_set().
 *
 * The callback must not block the stream reentrantly (the library does not
 * perform internal locking). If required, the callback should copy or queue
 * data and return quickly.
 *
 * @param usrptr  User-provided pointer.
 * @param data    Pointer to the buffer that contains bytes to flush.
 * @param len     Number of bytes available at @p data to flush.
 */
typedef void (*sofab_ostream_flush_cb_t) (
    sofab_ostream_t *ctx, const uint8_t *data, size_t len, void *usrptr);

/*!
 * @brief Sofab output stream context.
 *
 * This structure holds the state required to encode Sofab fields into a
 * contiguous buffer. The user initializes it with sofab_ostream_init(), then
 * repeatedly calls writer functions (sofab_ostream_write_*). The application
 * is responsible for supplying and owning the buffer memory; the stream only
 * holds pointers into that memory.
 */
#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
/*!
 * @brief How many nested sequence headers sofab_ostream_write_sequence_begin_lazy()
 *        can hold back at once. Default 8.
 *
 * **The documented bound of this heap-free profile** (CORELIB_PLAN §6, "How deep
 * the hold-back reaches"). An implementation that can allocate MUST hold back to
 * the full SOFAB_MAX_DEPTH and is canonical at every depth; a heap-free profile
 * cannot, so it MAY bound the run — and MUST say where the bound is, because two
 * encoders that disagree about it disagree about *bytes*.
 *
 * What the bound costs, concretely:
 *
 *   - At nesting depth <= SOFAB_LAZY_SEQ_DEPTH the encoder is **canonical**: an
 *     all-default sequence field is omitted entirely (MESSAGE_SPEC §2).
 *   - Deeper than that, the run is committed and the sequence is framed
 *     **eagerly**. If it then turns out to be all-default, the two-byte empty
 *     frame §2 would have omitted stays on the wire. That output is
 *     **well-formed and decodes to the same value** — it is the non-canonical
 *     form §2 already requires every decoder to accept and normalize — so a
 *     bounded and an unbounded encoder interoperate. What it is not is
 *     byte-identical to an unbounded encoder's output.
 *
 * This is the same constrained-profile allowance SOFAB_FIXLEN_MAX / SOFAB_ARRAY_MAX
 * already carry, for the same reason: a bound that costs RAM per stream is a real
 * cost on a target that has none to spare. Raise it (-DSOFAB_LAZY_SEQ_DEPTH=N) if
 * a schema nests sequence *fields* deeper than 8 and canonical output matters;
 * every extra level costs 4 bytes of RAM per output stream.
 *
 * **Ceiling: 255.** The run counter (@c sofab_ostream::npending) is a @c uint8_t,
 * so a larger window could not be counted; the preprocessor check below rejects such a
 * build rather than let the counter wrap and silently lose a pending run. 255 is
 * already past SOFAB_MAX_DEPTH-deep sequence *fields* being useful, and a profile
 * that wants an unbounded window needs a heap, which this corelib does not have.
 *
 * Not a wire-format limit and not a nesting limit: nesting itself is bounded by
 * SOFAB_MAX_DEPTH (255) and that check is unaffected — exceeding
 * SOFAB_LAZY_SEQ_DEPTH is never an error, only a loss of canonicity.
 */
#  if !defined(SOFAB_LAZY_SEQ_DEPTH)
#    define SOFAB_LAZY_SEQ_DEPTH 8
#  endif
#  if SOFAB_LAZY_SEQ_DEPTH < 1 || SOFAB_LAZY_SEQ_DEPTH > 255
#    error "SOFAB_LAZY_SEQ_DEPTH must be 1..255 (npending is a uint8_t)"
#  endif
#endif /* SEQUENCE && LAZY_SEQ */

struct sofab_ostream
{
    uint8_t *buffer;                /*!< Pointer to the start of the active buffer. */
    uint8_t *bufend;                /*!< Pointer one-past-the-end of the active buffer. */
    uint8_t *offset;                /*!< Current write cursor within the buffer. */
    sofab_ostream_flush_cb_t flush; /*!< Optional flush callback invoked when buffer data must be handled. */
    void *usrptr;                   /*!< User-provided pointer passed to the flush callback. */
#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) && !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
    /*! Ids of the innermost open sequences whose header is still held back
     *  (see sofab_ostream_write_sequence_begin_lazy). Always a contiguous suffix
     *  of the open sequences: writing any field, opening an eager frame, or
     *  overflowing the window commits the whole run.
     *
     *  Costs 4 * SOFAB_LAZY_SEQ_DEPTH bytes plus the counter -- 36 B per stream at
     *  the default depth of 8 on a 32-bit target. A pure-C consumer that
     *  encodes through sofab_object_encode() never needs it -- the descriptor
     *  decides omission per field before opening anything -- so a footprint build
     *  can compile the whole mechanism out with SOFAB_DISABLE_LAZY_SEQ_SUPPORT.
     *  The macro changes this struct's layout, so it MUST be defined identically
     *  for the library and every one of its users. */
    sofab_id_t pending[SOFAB_LAZY_SEQ_DEPTH];
    uint8_t npending;               /*!< Valid entries in @c pending. */
#endif /* SEQUENCE && LAZY_SEQ */
};

/* prototypes *****************************************************************/

/*!
 * @brief Initialize an Sofab output stream context.
 *
 * Prepares the sofab_ostream_t for usage. The supplied buffer will be used for
 * subsequent writes. If @p flush is non-NULL it will be called whenever the
 * implementation needs to hand off buffered bytes (for example when the buffer
 * is full or when sofab_ostream_flush() is invoked). The user pointer @p usrptr
 * is passed unchanged to that callback.
 *
 * The function does not copy the provided buffer; the caller retains ownership
 * and must ensure the memory remains valid until replaced by
 * sofab_ostream_buffer_set() or the stream is destroyed.
 *
 * @param ctx      Pointer to the output stream context to initialize.
 * @param buffer   Pointer to a writable buffer used to accumulate encoded bytes.
 * @param buflen   Size of @p buffer in bytes.
 * @param offset   Initial offset (0..buflen) to start writing from. The offset
 *                 is applied relative to @p buffer; e.g. offset==0 writes at
 *                 buffer[0], offset==buflen makes the buffer effectively full.
 * @param flush    Optional flush callback invoked when the buffer data must be handled.
 * @param usrptr   Optional user pointer passed to @p flush when invoked.
 *
 * @note When @p flush is non-NULL the buffer is installed **for streaming** and
 *       must satisfy @c buflen @c - @c offset @c >= @ref SOFAB_MIN_OUTPUT_BUFFER
 *       (CORELIB_PLAN §5.1). With @p flush NULL no flush can occur and no
 *       minimum applies: @p buflen may be 0 and @p offset may equal @p buflen,
 *       and the buffer either holds the message or reports
 *       @ref SOFAB_RET_E_BUFFER_FULL. The all-default message is the empty byte
 *       string (MESSAGE_SPEC §2), so the zero-length case is a real one.
 *
 * @note Both preconditions are checked with @c assert(), which is this port's
 *       mechanism for an out-of-range argument on a @c void entry point. A
 *       release build (@c NDEBUG) does not reject; an installation that leaves
 *       no room then surfaces as @ref SOFAB_RET_E_BUFFER_FULL on the first
 *       write that needs space, never as a write past the buffer.
 */
extern void sofab_ostream_init (
    sofab_ostream_t *ctx, uint8_t *buffer, size_t buflen, size_t offset,
    sofab_ostream_flush_cb_t flush, void *usrptr);

/*!
 * @brief Flush any pending bytes from the output stream.
 *
 * If a flush callback was registered during initialization, it is invoked with
 * any pending bytes currently present in the active buffer. After the call,
 * the internal buffer is considered empty; offset is reset to the start of the
 * buffer (unless the flush callback calls sofab_ostream_buffer_set() to provide
 * a different buffer).
 *
 * @param ctx   Pointer to the output stream context.
 * @return Number of bytes flushed.
 */
extern size_t sofab_ostream_flush (sofab_ostream_t *ctx);

/*!
 * @brief Get the number of bytes used in the current buffer.
 *
 * This function returns the number of bytes that have been written into the
 * active buffer since the last flush or initialization.
 *
 * @param ctx      Pointer to the output stream context.
 * @return Number of bytes used in the current buffer.
 */
extern size_t sofab_ostream_bytes_used (sofab_ostream_t *ctx);

/*!
 * @brief Replace the active buffer used by the output stream.
 *
 * This function updates the stream to use a new buffer region. Typical usage
 * is inside a flush callback: after handing off the old buffer bytes the
 * callback calls sofab_ostream_buffer_set() to present a fresh buffer and resume
 * encoding without losing data.
 *
 * The buffer is not copied; the stream simply adjusts pointers to the new
 * region. The caller retains ownership of the memory.
 *
 * @param ctx      Pointer to the output stream context.
 * @param buffer   Pointer to the new buffer to use.
 * @param buflen   Size of @p buffer in bytes.
 * @param offset   Initial offset within the new buffer (0..buflen). The offset
 *                 belongs to *this* installation (CORELIB_PLAN §5.1): the cursor
 *                 starts at it, and it is consumed, so a later flush the callback
 *                 returns from without installing anything resumes at 0. Passing
 *                 the same buffer again is a new installation like any other --
 *                 that is how a sink re-arms header room in every flushed unit,
 *                 one framing header per packet.
 */
extern void sofab_ostream_buffer_set (
    sofab_ostream_t *ctx, uint8_t *buffer, size_t buflen, size_t offset);

/* write functions ************************************************************/

/*!
 * @brief Write an unsigned integer field.
 *
 * Encodes a field header for the given @p id with an unsigned varint payload
 * and writes the varint-encoded @p value into the stream buffer.
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier (sofab_id_t).
 * @param value  Unsigned integer value to encode.
 *
 * @return SOFAB_RET_OK on success, otherwise an sofab_ret_t error code will be returned.
 */
extern sofab_ret_t sofab_ostream_write_unsigned (
    sofab_ostream_t *ctx, sofab_id_t id, sofab_unsigned_t value);

/*!
 * @brief Write a signed integer field.
 *
 * Encodes a field header for @p id and writes a signed integer value. The
 * value encoding typically uses zigzag transformation followed by varint
 * encoding.
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier.
 * @param value  Signed integer value to encode.
 *
 * @return SOFAB_RET_OK on success, otherwise an error code.
 */
extern sofab_ret_t sofab_ostream_write_signed (
    sofab_ostream_t *ctx, sofab_id_t id, sofab_signed_t value);

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
/*!
 * @brief Write a fixed-length field.
 *
 * Encodes a fixed-length field header for @p id and copies @p datalen bytes
 * from @p data into the output stream. The @p type parameter specifies the
 * semantic type of the fixed-length data.
 *
 * A float (FP32, FP64) is read in host byte order from any alignment and written
 * little-endian. Every value keeps its exact bits except a NaN: whatever its
 * sign, kind or payload, it is written as 0x7FC00000 or 0x7FF8000000000000.
 * Strings and blobs are copied unchanged. FP64 must not be passed in a build
 * with @c SOFAB_DISABLE_FP64_SUPPORT, whose format does not contain it.
 *
 * @param ctx      Pointer to the output stream context.
 * @param id       Field identifier.
 * @param data     Pointer to bytes to write (may be NULL if datalen is 0).
 * @param datalen  Number of bytes to write from @p data; always 4 for FP32 and
 *                 8 for FP64.
 * @param type     Semantic fixed-length type (sofab_fixlentype_t).
 *
 * @return SOFAB_RET_OK on success, otherwise an sofab_ret_t error code.
 */
extern sofab_ret_t sofab_ostream_write_fixlen (
    sofab_ostream_t *ctx, sofab_id_t id,
    const void *data, int32_t datalen,
    sofab_fixlentype_t type);
#endif /* !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) */

/* inline convenience functions ***********************************************/

/*!
 * @brief Write a boolean value (1 byte).
 *
 * Convenience wrapper that encodes a boolean as an unsigned value (0 or 1).
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier.
 * @param value  Boolean value to encode.
 *
 * @return See sofab_ostream_write_unsigned().
 */
static inline sofab_ret_t sofab_ostream_write_boolean (
    sofab_ostream_t *ctx, sofab_id_t id, bool value)
{
    return sofab_ostream_write_unsigned(ctx, id, value ? 1 : 0);
}

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
/*!
 * @brief Write a 32-bit floating-point value.
 *
 * Keeps the exact bits of every value except a NaN, which is always written as
 * 0x7FC00000.
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier.
 * @param value  Float value to encode.
 *
 * @return See sofab_ostream_write_fixlen().
 */
static inline sofab_ret_t sofab_ostream_write_fp32 (
    sofab_ostream_t *ctx, sofab_id_t id, float value)
{
    return sofab_ostream_write_fixlen(ctx, id, &value, sizeof(value), SOFAB_FIXLENTYPE_FP32);
}

/*!
 * @brief Write a 64-bit floating-point value.
 *
 * Keeps the exact bits of every value except a NaN, which is always written as
 * 0x7FF8000000000000.
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier.
 * @param value  Double value to encode.
 *
 * @return See sofab_ostream_write_fixlen().
 */
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
static inline sofab_ret_t sofab_ostream_write_fp64 (
    sofab_ostream_t *ctx, sofab_id_t id, double value)
{
    return sofab_ostream_write_fixlen(ctx, id, &value, sizeof(value), SOFAB_FIXLENTYPE_FP64);
}
#endif /* !defined(SOFAB_DISABLE_FP64_SUPPORT) */

/*!
 * @brief Write a null-terminated string.
 *
 * Convenience wrapper that writes a string field by using strlen()
 * to determine length.
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier.
 * @param text   Null-terminated C string to write.
 *
 * @return See sofab_ostream_write_fixlen().
 */
static inline sofab_ret_t sofab_ostream_write_string (
    sofab_ostream_t *ctx, sofab_id_t id, const char *text)
{
    return sofab_ostream_write_fixlen(ctx, id, text, strlen(text), SOFAB_FIXLENTYPE_STRING);
}

/*!
 * @brief Write a binary blob field.
 *
 * Convenience wrapper that writes raw bytes as a blob fixed-length field.
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier.
 * @param data   Pointer to binary data.
 * @param size   Number of bytes to write.
 *
 * @return See sofab_ostream_write_fixlen().
 */
static inline sofab_ret_t sofab_ostream_write_blob (
    sofab_ostream_t *ctx, sofab_id_t id, const void *data, size_t size)
{
    return sofab_ostream_write_fixlen(ctx, id, data, size, SOFAB_FIXLENTYPE_BLOB);
}
#endif /* !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) */

/* write array functions ******************************************************/

#if !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
/*!
 * @brief Write an array of unsigned integers.
 *
 * Encodes an array field composed of unsigned integer elements. Each array
 * element is encoded according to the element size and unsigned varint rules.
 * Supported types: uint8_t, uint16_t, uint32_t, uint64_t.
 *
 * @param ctx            Pointer to the output stream context.
 * @param id             Field identifier.
 * @param data           Pointer to the array data.
 * @param element_count  Number of elements in @p data.
 * @param element_size   Size of each element in bytes.
 *
 * @return SOFAB_RET_OK on success, otherwise an error code.
 */
extern sofab_ret_t sofab_ostream_write_array_of_unsigned (
    sofab_ostream_t *ctx, sofab_id_t id,
    const void *data, int32_t element_count, int32_t element_size);

/*!
 * @brief Write an array of signed integers.
 *
 * Encodes an array field composed of signed integer elements. Each array
 * element is encoded according to the element size and signed varint rules.
 * Supported types: int8_t, int16_t, int32_t, int64_t.
 *
 * @param ctx            Pointer to the output stream context.
 * @param id             Field identifier.
 * @param data           Pointer to the array data.
 * @param element_count  Number of elements in @p data.
 * @param element_size   Size of each element in bytes.
 *
 * @return SOFAB_RET_OK on success, otherwise an error code.
 */
extern sofab_ret_t sofab_ostream_write_array_of_signed (
    sofab_ostream_t *ctx, sofab_id_t id,
    const void *data, int32_t element_count, int32_t element_size);

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
/*!
 * @brief Write an array of fixed-length elements.
 *
 * Writes a contiguous block representing @p element_count elements of fixed
 * size @p element_size. The @p type describes the semantic fixed-length type
 * for the array elements.
 * Only floating-point types (FP32, FP64) are supported for fixed-length arrays;
 * no other type may be passed, nor FP64 with @c SOFAB_DISABLE_FP64_SUPPORT.
 * Each element is written as sofab_ostream_write_fixlen() writes a float: a NaN
 * in its canonical form, everything else bit for bit.
 *
 * @param ctx            Pointer to the output stream context.
 * @param id             Field identifier.
 * @param data           Pointer to element data.
 * @param element_count  Number of elements.
 * @param element_size   Size of each element in bytes: 4 for FP32, 8 for FP64.
 * @param type           Semantic fixed-length type of elements.
 *
 * @return SOFAB_RET_OK on success, otherwise an error code.
 */
extern sofab_ret_t sofab_ostream_write_array_of_fixlen (
    sofab_ostream_t *ctx, sofab_id_t id,
    const void *data, int32_t element_count, int32_t element_size,
    sofab_fixlentype_t type);
#endif /* !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) */
#endif /* !defined(SOFAB_DISABLE_ARRAY_SUPPORT) */

/* inline convenience array functions *****************************************/

#if !defined(SOFAB_DISABLE_ARRAY_SUPPORT)
/*!
 * @brief Writes an array of 8-bit signed integers.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param var            Destination array.
 * @param element_count  Number of elements to write.
 *
 * @return See sofab_ostream_write_array_of_signed().
 */
static inline sofab_ret_t sofab_ostream_write_array_of_i8 (
    sofab_ostream_t *ctx, sofab_id_t id, const int8_t *var, int32_t element_count)
{
    return sofab_ostream_write_array_of_signed(ctx, id, var, element_count, sizeof(int8_t));
}

/*!
 * @brief Writes an array of 8-bit unsigned integers.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param var            Destination array.
 * @param element_count  Number of elements to write.
 *
 * @return See sofab_ostream_write_array_of_unsigned().
 */
static inline sofab_ret_t sofab_ostream_write_array_of_u8 (
    sofab_ostream_t *ctx, sofab_id_t id, const uint8_t *var, int32_t element_count)
{
    return sofab_ostream_write_array_of_unsigned(ctx, id, var, element_count, sizeof(uint8_t));
}

/*!
 * @brief Writes an array of 16-bit signed integers.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param var            Destination array.
 * @param element_count  Number of elements to write.
 *
 * @return See sofab_ostream_write_array_of_signed().
 */
static inline sofab_ret_t sofab_ostream_write_array_of_i16 (
    sofab_ostream_t *ctx, sofab_id_t id, const int16_t *var, int32_t element_count)
{
    return sofab_ostream_write_array_of_signed(ctx, id, var, element_count, sizeof(int16_t));
}

/*!
 * @brief Writes an array of 16-bit unsigned integers.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param var            Destination array.
 * @param element_count  Number of elements to write.
 *
 * @return See sofab_ostream_write_array_of_unsigned().
 */
static inline sofab_ret_t sofab_ostream_write_array_of_u16 (
    sofab_ostream_t *ctx, sofab_id_t id, const uint16_t *var, int32_t element_count)
{
    return sofab_ostream_write_array_of_unsigned(ctx, id, var, element_count, sizeof(uint16_t));
}

/*!
 * @brief Writes an array of 32-bit signed integers.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param var            Destination array.
 * @param element_count  Number of elements to write.
 *
 * @return See sofab_ostream_write_array_of_signed().
 */
static inline sofab_ret_t sofab_ostream_write_array_of_i32 (
    sofab_ostream_t *ctx, sofab_id_t id, const int32_t *var, int32_t element_count)
{
    return sofab_ostream_write_array_of_signed(ctx, id, var, element_count, sizeof(int32_t));
}

/*!
 * @brief Writes an array of 32-bit unsigned integers.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param var            Destination array.
 * @param element_count  Number of elements to write.
 *
 * @return See sofab_ostream_write_array_of_unsigned().
 */
static inline sofab_ret_t sofab_ostream_write_array_of_u32 (
    sofab_ostream_t *ctx, sofab_id_t id, const uint32_t *var, int32_t element_count)
{
    return sofab_ostream_write_array_of_unsigned(ctx, id, var, element_count, sizeof(uint32_t));
}

/*!
 * @brief Writes an array of 64-bit signed integers.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param var            Destination array.
 * @param element_count  Number of elements to write.
 *
 * @return See sofab_ostream_write_array_of_signed().
 */
#if !defined(SOFAB_DISABLE_INT64_SUPPORT)
static inline sofab_ret_t sofab_ostream_write_array_of_i64 (
    sofab_ostream_t *ctx, sofab_id_t id, const int64_t *var, int32_t element_count)
{
    return sofab_ostream_write_array_of_signed(ctx, id, var, element_count, sizeof(int64_t));
}

/*!
 * @brief Writes an array of 64-bit unsigned integers.
 *
 * @param ctx            Output stream context.
 * @param id             Field identifier.
 * @param var            Destination array.
 * @param element_count  Number of elements to write.
 *
 * @return See sofab_ostream_write_array_of_unsigned().
 */
static inline sofab_ret_t sofab_ostream_write_array_of_u64 (
    sofab_ostream_t *ctx, sofab_id_t id, const uint64_t *var, int32_t element_count)
{
    return sofab_ostream_write_array_of_unsigned(ctx, id, var, element_count, sizeof(uint64_t));
}
#endif /* !defined(SOFAB_DISABLE_INT64_SUPPORT) */

#if !defined(SOFAB_DISABLE_FIXLEN_SUPPORT)
/*!
 * @brief Write an array of 32-bit floating-point values.
 *
 * @param ctx            Pointer to the output stream context.
 * @param id             Field identifier.
 * @param data           Pointer to float array.
 * @param element_count  Number of float elements.
 *
 * @return See sofab_ostream_write_array_of_fixlen().
 */
static inline sofab_ret_t sofab_ostream_write_array_of_fp32 (
    sofab_ostream_t *ctx, sofab_id_t id, const float *data, int32_t element_count)
{
    return sofab_ostream_write_array_of_fixlen(
        ctx, id, data, element_count, sizeof(float), SOFAB_FIXLENTYPE_FP32);
}

/*!
 * @brief Write an array of 64-bit floating-point values.
 *
 * @param ctx            Pointer to the output stream context.
 * @param id             Field identifier.
 * @param data           Pointer to double array.
 * @param element_count  Number of double elements.
 *
 * @return See sofab_ostream_write_array_of_fixlen().
 */
#if !defined(SOFAB_DISABLE_FP64_SUPPORT)
static inline sofab_ret_t sofab_ostream_write_array_of_fp64 (
    sofab_ostream_t *ctx, sofab_id_t id, const double *data, int32_t element_count)
{
    return sofab_ostream_write_array_of_fixlen(
        ctx, id, data, element_count, sizeof(double), SOFAB_FIXLENTYPE_FP64);
}
#endif /* !defined(SOFAB_DISABLE_FP64_SUPPORT) */
#endif /* !defined(SOFAB_DISABLE_FIXLEN_SUPPORT) */
#endif /* !defined(SOFAB_DISABLE_ARRAY_SUPPORT) */

/* nested sequence functions **************************************************/

#if !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT)
/*!
 * @brief Begin encoding a nested sequence (start marker).
 *
 * Writes the header that begins a nested sequence for field @p id. After this
 * call, subsequent writes belong to the nested sequence until
 * sofab_ostream_write_sequence_end() is called. Nested sequences allow
 * hierarchical message structures with a new field identifier space.
 *
 * This opener frames unconditionally: the header is on the wire before the
 * content is known, so the sequence reaches the wire even if nothing is written
 * into it. That is what a hand-written encoder wants (an empty sequence is a
 * legal wire primitive, §4.9) and what an element position needs (§5.1). A
 * sequence-typed *field* that may equal its declared default belongs to
 * sofab_ostream_write_sequence_begin_lazy() instead, which omits it
 * (MESSAGE_SPEC §2).
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier representing the sequence.
 *
 * @return SOFAB_RET_OK on success, otherwise an sofab_ret_t error code.
 */
extern sofab_ret_t sofab_ostream_write_sequence_begin (sofab_ostream_t *ctx, sofab_id_t id);

/*!
 * @brief Begin a nested sequence whose header is held back until it has content.
 *
 * MESSAGE_SPEC §2 omits a sequence-typed field whose value equals its declared
 * default, and "not one child field was written" is exactly that condition --
 * evaluated per child field, recursively, for free. A sequence opened with this
 * function and closed without a single field in it emits **nothing** instead of a
 * two-byte empty frame, so an all-default message becomes the empty byte string.
 *
 * The predicate never touches a byte image of the object, so struct padding
 * cannot influence it and a non-zero nested default is handled by the caller's
 * ordinary per-field test.
 *
 * This is the message-layer primitive, for generated code and for the C++
 * wrapper. Two callers keep using the eager sofab_ostream_write_sequence_begin():
 *   - a direct (hand-written) encoder, for which an empty sequence is a legal
 *     wire primitive in its own right (§4.9);
 *   - an array wrapper whose field declares a **non-empty** default, where the
 *     empty frame is the only encoding of "explicitly empty" (§2, §3).
 *
 * The descriptor-driven sofab_object_encode() needs neither: it decides omission
 * per field, before opening anything.
 *
 * **Bounded**: at most @ref SOFAB_LAZY_SEQ_DEPTH headers are held back at once.
 * A sequence opened deeper than that is framed eagerly and therefore keeps its
 * empty frame when it turns out to be all-default — well-formed and
 * value-identical, but not canonical. See @ref SOFAB_LAZY_SEQ_DEPTH for why this
 * heap-free profile takes that allowance and how to raise the bound.
 *
 * **On a full buffer**: whatever commits the run (a field write, an eager
 * sequence_begin, sofab_ostream_write_sequence_end_keep(), or overflowing the
 * window) can hit SOFAB_RET_E_BUFFER_FULL partway through it. The ids that did
 * not reach the buffer stay held back, so a caller that supplies a fresh buffer
 * with sofab_ostream_buffer_set() and retries emits them then — the pending run
 * never silently loses a sequence whose end marker is still coming. As everywhere
 * in this encoder, the *bytes* are not rolled back: the header that hit the wall
 * may have left a partial varint behind.
 *
 * @param ctx    Pointer to the output stream context.
 * @param id     Field identifier representing the sequence.
 *
 * @return SOFAB_RET_OK on success, otherwise an sofab_ret_t error code.
 */
#if !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
extern sofab_ret_t sofab_ostream_write_sequence_begin_lazy (sofab_ostream_t *ctx, sofab_id_t id);

/*!
 * @brief End a nested sequence, keeping its frame even without content.
 *
 * The counterpart of sofab_ostream_write_sequence_end() for a sequence opened
 * with sofab_ostream_write_sequence_begin_lazy(): it first emits the held-back
 * headers -- this frame's and every enclosing one's -- and then the end marker,
 * so an empty sequence reaches the wire as begin + end.
 *
 * Required wherever the frame carries information beyond its contents: a
 * wrapper-array ELEMENT (element presence carries a dynamic array's length,
 * MESSAGE_SPEC §5.1), and an array field already known to differ from a
 * non-empty declared default (§2, §3).
 *
 * @param ctx   Pointer to the output stream context.
 *
 * @return SOFAB_RET_OK on success, otherwise an sofab_ret_t error code.
 */
extern sofab_ret_t sofab_ostream_write_sequence_end_keep (sofab_ostream_t *ctx);
#endif /* !defined(SOFAB_DISABLE_LAZY_SEQ_SUPPORT) */

/*!
 * @brief End encoding a nested sequence (end marker).
 *
 * Writes the termination marker for the current nested sequence started via
 * sofab_ostream_write_sequence_begin().
 *
 * @param ctx   Pointer to the output stream context.
 *
 * @return SOFAB_RET_OK on success, otherwise an sofab_ret_t error code.
 */
extern sofab_ret_t sofab_ostream_write_sequence_end (sofab_ostream_t *ctx);
#endif /* !defined(SOFAB_DISABLE_SEQUENCE_SUPPORT) */

#ifdef __cplusplus
}
#endif

/** @} */ // end of defgroup

#endif /* SOFAB_OSTREAM_H */
