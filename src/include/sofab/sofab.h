/*!
 * @file sofab.h
 * @brief SofaBuffers C - Type definitions and constants.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SOFAB_H
#define SOFAB_H

/**
 * @defgroup c_api C API
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

#ifndef SOFAB_C
# define SOFAB_EXTERN extern
#else
# define SOFAB_EXTERN
#endif

/* includes *******************************************************************/
#include <stdint.h>
#include <stdbool.h>

/* constants ******************************************************************/
/*! @brief SofaBuffers C API version */
#define SOFAB_API_VERSION 1

/* macros *********************************************************************/

/* types **********************************************************************/
/*! @brief Return status codes */
typedef enum
{
    /* Non-error outcomes first — kept low-numbered and contiguous, ahead of the
     * error codes. INCOMPLETE is a valid (partial) result, not a failure. */
    SOFAB_RET_OK,                //!< OK
    SOFAB_RET_INCOMPLETE,        //!< Consumed bytes end inside a field or with an open
                                 //!< sequence: a valid but partial decode. NOT an error —
                                 //!< the caller owns end-of-input and may feed more bytes.
                                 //!< Distinct from SOFAB_RET_OK (a complete message
                                 //!< boundary) and SOFAB_RET_E_INVALID_MSG (malformed).
    /* Error codes follow. */
    SOFAB_RET_E_ARGUMENT,        //!< The caller handed the library a value it cannot act
                                 //!< on: an id above SOFAB_ID_MAX, a destination or
                                 //!< descriptor width that is not 1/2/4/8, a descriptor
                                 //!< field type that does not exist, or (with strict
                                 //!< UTF-8 on) a `string` that is not valid UTF-8.
                                 //!< Always a defect in the calling code, never in the
                                 //!< data on the wire.
    SOFAB_RET_E_BUFFER_FULL,     //!< Sofab serialization failed due to buffer overflow
    SOFAB_RET_E_INVALID_MSG,     //!< Sofab deserialization failed: the message is malformed, or it
                                 //!< carries a wire construct this build was compiled without (the
                                 //!< SOFAB_DISABLE_*_SUPPORT switches below). **Terminal**: once
                                 //!< sofab_istream_feed returns it, every subsequent feed on that
                                 //!< context returns it too and no further callback fires
                                 //!< (CORELIB_PLAN §5.2) — only sofab_istream_init resets it.
    SOFAB_RET_E_LIMIT_EXCEEDED,  //!< A configured receiver-side limit (CORELIB_PLAN §6.2.1) was
                                 //!< exceeded on a schema-**unbounded** field. The message is
                                 //!< well-formed — the same bytes decode under a looser limit — so
                                 //!< it is neither SOFAB_RET_E_INVALID_MSG nor the INVALID outcome,
                                 //!< but a terminal, receiver-local *policy* rejection (§6.3).
                                 //!<
                                 //!< **No C API function returns this code.** A receiver limit
                                 //!< bounds a field the schema leaves unbounded, and this C API has
                                 //!< no such field: every read is handed a destination that already
                                 //!< exists, so its capacity is the bound (see @c sofab_object_field_t
                                 //!< and sofab_istream_read_string / _read_blob / _read_array, all of
                                 //!< which take the destination's own size). The code is declared
                                 //!< here because @c sofab_ret_t is the C half of §6.3's shared code
                                 //!< table: the C++ wrapper, whose string/blob/array destinations may
                                 //!< be growable and therefore *can* be schema-unbounded, enforces the
                                 //!< limits and reports them as @c sofab::Error::LimitExceeded, which
                                 //!< is this enumerator. Declaring it once here is what keeps the two
                                 //!< enums a single numbering.
} sofab_ret_t;

/*! @brief SofaBuffers 3bit field data types */
typedef enum
{
    SOFAB_TYPE_VARINT_UNSIGNED       = 0x00,
    SOFAB_TYPE_VARINT_SIGNED         = 0x01,
    SOFAB_TYPE_FIXLEN                = 0x02,
    SOFAB_TYPE_VARINTARRAY_UNSIGNED  = 0x03,
    SOFAB_TYPE_VARINTARRAY_SIGNED    = 0x04,
    SOFAB_TYPE_FIXLENARRAY           = 0x05,
    SOFAB_TYPE_SEQUENCE_START        = 0x06,
    SOFAB_TYPE_SEQUENCE_END          = 0x07,
} sofab_type_t;

/*! @brief SofaBuffers 3bit fixed-length data types */
typedef enum
{
    SOFAB_FIXLENTYPE_FP32            = 0x00,
    SOFAB_FIXLENTYPE_FP64            = 0x01,
    SOFAB_FIXLENTYPE_STRING          = 0x02,
    SOFAB_FIXLENTYPE_BLOB            = 0x03,
} sofab_fixlentype_t;

/*! @brief Field identifier type */
typedef uint32_t sofab_id_t;

/*! @brief Scalar varint value types.
 *
 * By default the unsigned/signed scalar values carried by varint fields are
 * 64-bit. Defining @ref SOFAB_DISABLE_INT64_SUPPORT narrows them to 32-bit,
 * which removes the 64-bit varint math (smaller/faster on 32-bit MCUs) at the
 * cost of the 64-bit value range and wire compatibility for larger values —
 * see the @c SOFAB_DISABLE_INT64_SUPPORT notes below before enabling it.
 */
#if !defined(SOFAB_DISABLE_INT64_SUPPORT)
/*! @brief Unsigned value type */
typedef uint64_t sofab_unsigned_t;
#define SOFAB_UNSIGNED_MAX (UINT64_MAX)

/*! @brief Signed value type */
typedef int64_t sofab_signed_t;
#define SOFAB_SIGNED_MAX (INT64_MAX)
#define SOFAB_SIGNED_MIN (INT64_MIN)

/*! @brief Largest encodable field id (the (id<<3)|type header must fit in
 *  @ref sofab_unsigned_t). */
#define SOFAB_ID_MAX (INT32_MAX)
#else
/*! @brief Unsigned value type (32-bit; see SOFAB_DISABLE_INT64_SUPPORT) */
typedef uint32_t sofab_unsigned_t;
#define SOFAB_UNSIGNED_MAX (UINT32_MAX)

/*! @brief Signed value type (32-bit; see SOFAB_DISABLE_INT64_SUPPORT) */
typedef int32_t sofab_signed_t;
#define SOFAB_SIGNED_MAX (INT32_MAX)
#define SOFAB_SIGNED_MIN (INT32_MIN)

/*! @brief Largest encodable field id. The (id<<3)|type header is itself a
 *  varint accumulated in @ref sofab_unsigned_t, so with 32-bit values the id
 *  is capped to what leaves room for the 3 type bits (UINT32_MAX >> 3). */
#define SOFAB_ID_MAX (UINT32_MAX >> 3)
#endif /* !defined(SOFAB_DISABLE_INT64_SUPPORT) */

/*! @name Format-wide ceilings (CORELIB_PLAN §6.2)
 *
 * A declared length or element count above its ceiling is `INVALID` (§5.2.2),
 * judged where the bytes that declare it are read (§5.2.3) — at the
 * @c fixlen_word and at the @c element_count respectively.
 *
 * §6.2 puts both ceilings at 2,147,483,647 and grants constrained profiles the
 * allowance to lower them to 65,535. **This port takes that allowance exactly
 * where the target forces it, and derives the value from @c SIZE_MAX rather
 * than restating it per target.** The decoder narrows the declared length and
 * count to @c size_t (istream.c), so a ceiling above @c SIZE_MAX would admit a
 * value the target cannot represent and the narrowing would silently truncate
 * it — turning an over-long field into a short or empty one and desynchronising
 * the stream instead of rejecting it. Deriving from @c SIZE_MAX makes that
 * unrepresentable: the ceiling is, by construction, never wider than what it is
 * narrowed into. istream.c static-asserts exactly that.
 *
 * **The profile choice §6.2 requires be documented:** 2,147,483,647 on every
 * target whose @c size_t is 32-bit or wider, and 65,535 — the value §6.2
 * sanctions — where @c size_t is 16 bits (AVR).
 *
 * Both are overridable (@c -DSOFAB_FIXLEN_MAX=... ) so a wide host can build
 * with the constrained ceiling; that is how the lowered ceiling is exercised
 * without a 16-bit target (test/c/test_limits.c). An override still has to fit
 * in @c size_t — the static assertions hold it to that.
 *
 * @note The predecessor of this code tested `SIZE_MAX == INT16_MAX`. A 16-bit
 *       @c size_t has @c SIZE_MAX == @c UINT16_MAX (65535), never the *signed*
 *       32767, so that branch was unreachable on every target and no profile
 *       ever got the constrained ceiling.
 * @{
 */

/*! @brief Maximum fixed-length field size in bytes */
#if !defined(SOFAB_FIXLEN_MAX)
# if SIZE_MAX < INT32_MAX
#  define SOFAB_FIXLEN_MAX (SIZE_MAX)
# else
#  define SOFAB_FIXLEN_MAX (INT32_MAX)
# endif
#endif

/*! @brief Maximum number of elements in an array */
#if !defined(SOFAB_ARRAY_MAX)
# if SIZE_MAX < INT32_MAX
#  define SOFAB_ARRAY_MAX (SIZE_MAX)
# else
#  define SOFAB_ARRAY_MAX (INT32_MAX)
# endif
#endif

/*! @} */

/*! @brief Maximum sequence nesting depth.
 *
 * A message may nest sequences at most @c SOFAB_MAX_DEPTH levels deep; a decode
 * that would exceed this bound is rejected with @ref SOFAB_RET_E_INVALID_MSG.
 * The limit governs the skip path — nested sequences the caller does not bind
 * with @c sofab_istream_read_sequence() — where the depth counter is a
 * @c uint8_t. Actively-decoded nesting is instead bounded by the number of
 * caller-provided decoder handles (see @c sofab_object_decoder_t::depth). */
#define SOFAB_MAX_DEPTH (UINT8_MAX)

/*! @brief Smallest output buffer this port accepts **for streaming**
 *  (CORELIB_PLAN §5.1).
 *
 * This port declares **1**. Every writer here reaches the buffer through a
 * single byte-at-a-time push that flushes and continues when the buffer is
 * full, so nothing has to land contiguously: a field header varint, a
 * @c fixlen_word, an @c element_count, an integer value and an fp32/fp64
 * element may each be split across a flush at any byte. §5.1 calls that
 * byte-granular case "fully conformant, and the right choice for a footprint
 * profile" -- a port declaring 1 imposes no requirement on its caller at all.
 *
 * **Streaming only.** The minimum binds a buffer installed together with a
 * flush callback -- at @c sofab_ostream_init() and at every
 * @c sofab_ostream_buffer_set() -- which must satisfy
 * @c buflen @c - @c offset @c >= @c SOFAB_MIN_OUTPUT_BUFFER. A buffer installed
 * *without* a callback is subject to no minimum: no flush can occur, so no unit
 * can be split, and the buffer either holds the message or reports
 * @ref SOFAB_RET_E_BUFFER_FULL. That is the case a caller sizes from a
 * generated @c MAX_SIZE, and it stays exact -- a message that encodes to two
 * bytes encodes into a two-byte buffer whatever this constant says.
 *
 * **Not a build knob.** Unlike @c SOFAB_LAZY_SEQ_DEPTH this states what the
 * encoder *does*, not what the caller may configure: raising it would not make
 * any write land contiguously, it would only misinform the caller. Defining it
 * from the build is therefore an error rather than a silent redefinition.
 *
 * **Ceiling 20** (§5.1): a header varint and its value, 2 x 10, which is also
 * the largest message a schema can bound to a single scalar field. Reserving
 * further ahead must be handled by flushing, not by raising this declaration.
 * The check below guards an edit to the value here against that ceiling. */
#if defined(SOFAB_MIN_OUTPUT_BUFFER)
# error "SOFAB_MIN_OUTPUT_BUFFER states what this encoder does; it is not configurable"
#endif
#define SOFAB_MIN_OUTPUT_BUFFER 1

#if SOFAB_MIN_OUTPUT_BUFFER < 1 || SOFAB_MIN_OUTPUT_BUFFER > 20
# error "SOFAB_MIN_OUTPUT_BUFFER must be 1..20 (CORELIB_PLAN §5.1)"
#endif

// disable double support automatically on platforms where double is not 8 bytes
#if defined(__SIZEOF_DOUBLE__) && __SIZEOF_DOUBLE__ != 8
# define SOFAB_DISABLE_FP64_SUPPORT
#endif

/* configuration **************************************************************/
/*!
 * @brief Wire-construct switches — what a reduced build does on the wire.
 *
 * @warning The @c SOFAB_DISABLE_*_SUPPORT switches below remove a **wire
 * construct**, not merely the ability to store one. A decoder built without a
 * construct **rejects** any message that carries it with
 * @ref SOFAB_RET_E_INVALID_MSG — terminally, per
 * @ref sofab_istream_feed — even where the field would otherwise have been
 * skipped: an unknown id, a field the callback declined, or a field inside a
 * sequence nobody bound. The decoder is schema-agnostic and cannot tell those
 * apart from a field the caller wanted.
 *
 * The consequence is an **interop bound, and it is the caller's to manage**: such
 * a build only talks to peers that never emit the removed construct, in any field,
 * ever — including fields added by a later revision of the schema. That rules out
 * the usual forward-compatibility story, where a reader ignores ids it does not
 * know (MESSAGE_SPEC §7.3 describes the skip a full build performs). Enable these
 * when both ends of the link are yours and the wire profile is fixed; do not
 * enable them on a receiver exposed to messages you do not control.
 *
 * Nothing is silently dropped either way: the message is rejected, never
 * half-accepted. But note that fields *preceding* the offending one have already
 * been delivered to the callback when the rejection lands — @ref sofab_istream_feed
 * documents what the caller must do about that.
 */

/*! @brief Disable support for 64-bit floating point types (if the check above fails).
 *  Rejects any message carrying an fp64 fixlen subtype — see the warning above. */
// #define SOFAB_DISABLE_FP64_SUPPORT

/*! @brief Disable support for fixed-length fields (floating point types, strings, and blobs).
 *  Rejects any message carrying a fixlen or fixlen-array field — see the warning above. */
// #define SOFAB_DISABLE_FIXLEN_SUPPORT

/*! @brief Disable support for array fields.
 *  Rejects any message carrying an array field — see the warning above. */
// #define SOFAB_DISABLE_ARRAY_SUPPORT

/*! @brief Disable support for sequence fields.
 *  Rejects any message carrying a sequence — see the warning above. */
// #define SOFAB_DISABLE_SEQUENCE_SUPPORT

/*! @brief Disable integer overflow checks when reading integer values. */
// #define SOFAB_DISABLE_INTEGER_OVERFLOW_CHECK

/*!
 * @brief Disable the encode-side bound refusal.
 *
 * By default @ref sofab_object_encode reads a @c STRING field bounded by its
 * own storage (@c char[maxlen + 1]) and refuses, with
 * @ref SOFAB_RET_E_ARGUMENT, a value that fills that storage without a
 * terminator: it is longer than the field's @c maxlen. Defining this switch
 * removes the refusal (a compare and a branch per string field) for a caller
 * that guarantees its strings are terminated within their bound; the read stays
 * bounded, so such a value is emitted as the whole buffer instead of read past
 * it. The C++ wrapper reads the same switch as @c sofab::ENCODE_BOUNDS. A
 * sized blob's length and a sized array's or wrapper holder's element count are
 * clamped to the capacity in either build (the documented clamp contract), and
 * decode-side bound checks are not affected.
 */
// #define SOFAB_DISABLE_ENCODE_BOUNDS

/*!
 * @brief Disable wrapper arrays in the object API.
 *
 * Removes arrays of @c string, @c blob, @c struct, @c union and @c array from
 * @c object.c, for a schema that nests structs but has no such array. Structs,
 * unions and native arrays are not affected, nor are the stream API and the C++
 * wrapper. On the wire a wrapper array is an ordinary sequence, so a decoder
 * cannot refuse one; the descriptor macros (@ref SOFAB_OBJECT_DESCR_SEQ and its
 * sized forms) fail to compile instead. A received array in a field the
 * descriptors do not know is skipped as always.
 */
// #define SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT

/*!
 * @brief Disable default values of wrapper arrays in the object API.
 *
 * For a schema that has arrays of @c string, @c blob or @c array, but none with a
 * default: the arrays stay and start empty. A field with such a default (@ref
 * SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE) fails to compile. Implied by
 * @c SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT.
 */
// #define SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS

/*!
 * @brief Disable default values in the object API.
 *
 * For a schema without any @c default: every field starts at 0, @c false or empty,
 * and is omitted at that value. A descriptor with a default image fails to compile.
 * That includes a union whose `default_id` is not 0, also when the schema names none
 * and its lowest option id is not 0. Implies
 * @c SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS.
 */
// #define SOFAB_DISABLE_OBJECT_DEFAULTS

/*!
 * @brief Strict UTF-8 validation of @c string fields (default OFF — opt-in).
 *
 * A @c string payload is UTF-8 (MESSAGE_SPEC §8); @c blob is the type for
 * opaque bytes. With strict validation enabled a @c string whose bytes are not
 * valid UTF-8 is rejected @b symmetrically (CORELIB_PLAN §6.4):
 *  - @b decode: a materialized (read, not skipped) @c string with invalid bytes
 *    makes the message the @ref SOFAB_RET_E_INVALID_MSG outcome — the same
 *    terminal class as any other malformed message. Skipped @c string fields are
 *    never validated (wire validity of unread content is the producer's
 *    responsibility). Cross-chunk: a multi-byte sequence split at end-of-chunk
 *    stays @ref SOFAB_RET_INCOMPLETE; only a sequence still ill-formed once the
 *    complete declared payload has arrived is @c INVALID.
 *  - @b encode: a @c string value that is not valid UTF-8 is refused with
 *    @ref SOFAB_RET_E_ARGUMENT (@c sofab_ostream_write_fixlen with the
 *    @ref SOFAB_FIXLENTYPE_STRING subtype). @c blob bytes are never validated.
 *
 * This is a @b validation @b policy, never a wire-format switch: it only decides
 * accept-vs-reject and never changes how valid data is encoded, so peers with
 * different settings interoperate on all valid data. It is @b never lossy — an
 * invalid @c string is rejected, never silently replaced with @c U+FFFD or
 * truncated, in either direction and in either state.
 *
 * This is a @b footprint/embedded corelib (the @c c and @c c-cpp targets), so
 * the check @b defaults @b OFF and is @b opt-in — the constrained-profile
 * allowance in CORELIB_PLAN §6.4 (a documented non-strict build; zero
 * @c .text / @c .rodata cost when OFF, since @c utf8.c and every gated site
 * compile to nothing). With the check OFF the wire bytes are stored verbatim
 * (byte-container behavior), never lossy — an invalid @c string is never
 * silently replaced or dropped, only accepted verbatim.
 *
 * The check follows the corelib's opt-in style: it is enabled by defining
 * @c SOFAB_ENABLE_STRICT_UTF8 (conformance/fuzzer/CI builds do this). A direct
 * @c -DSOFAB_STRICT_UTF8=1 also works and wins over both knobs. The legacy
 * @c SOFAB_DISABLE_STRICT_UTF8 opt-out is still honored — it forces the check
 * OFF, which is now also the default, so it is harmless. The resolved boolean
 * @ref SOFAB_STRICT_UTF8 (1 when on, 0 when off) is what the corelib and
 * generated code gate on, so flipping the flag never requires regenerating code.
 */
// #define SOFAB_ENABLE_STRICT_UTF8
#if !defined(SOFAB_STRICT_UTF8)
# if defined(SOFAB_ENABLE_STRICT_UTF8) && !defined(SOFAB_DISABLE_STRICT_UTF8)
#  define SOFAB_STRICT_UTF8 1
# else
#  define SOFAB_STRICT_UTF8 0
# endif
#endif

/*!
 * @brief Count fields skipped because their wire type contradicted the read
 *        bound for them (MESSAGE_SPEC §7.3).
 *
 * Such a skip is normal traffic, not an error: it is how a reader and a writer
 * built from different revisions of a schema keep talking. The counter exists
 * only so an application can *notice* it — a non-zero count after a successful
 * decode means the two sides disagree about what an id means, which belongs in a
 * log line or a health metric. Nothing in the decode path reads it.
 *
 * Being a pure diagnostic, it follows the same opt-in style as
 * @ref SOFAB_STRICT_UTF8 and @b defaults @b OFF for this footprint corelib.
 * Measured cost when ON: 16–24 bytes of @c .text (the saturating increment plus
 * @ref sofab_istream_skipped), and no @c .data / @c .bss — the counter shares
 * the alignment padding the context already had. Enable it by defining
 * @c SOFAB_ENABLE_SKIP_COUNTER; a direct @c -DSOFAB_SKIP_COUNTER=1 also works
 * and wins. The resolved boolean @ref SOFAB_SKIP_COUNTER is what the corelib and
 * the C++ wrapper gate on.
 */
// #define SOFAB_ENABLE_SKIP_COUNTER
#if !defined(SOFAB_SKIP_COUNTER)
# if defined(SOFAB_ENABLE_SKIP_COUNTER) && !defined(SOFAB_DISABLE_SKIP_COUNTER)
#  define SOFAB_SKIP_COUNTER 1
# else
#  define SOFAB_SKIP_COUNTER 0
# endif
#endif

/*!
 * @brief Narrow unsigned/signed scalar varint values from 64-bit to 32-bit.
 *
 * Changes @ref sofab_unsigned_t / @ref sofab_signed_t to 32-bit and removes the
 * 64-bit integer convenience API (read_u64/read_i64, write/read array_of_u64 and
 * array_of_i64). Useful on 32-bit MCUs where 64-bit varint math is emulated.
 *
 * @warning Change only if you know what you are doing — side effects:
 *  - @b Wire @b compatibility: the format itself is width-agnostic, so messages
 *    whose every value fits in 32 bits stay byte-identical and interoperable.
 *    A value beyond 32-bit range from a 64-bit peer is rejected as a malformed
 *    message (@ref SOFAB_RET_E_INVALID_MSG) and never silently truncated.
 *  - @b ABI: the value types appear in public signatures and context structs, so
 *    32-bit and 64-bit builds are not ABI-compatible — do not mix them.
 *  - @b Field @b ids: @ref SOFAB_ID_MAX shrinks to @c UINT32_MAX>>3, because the
 *    field header is itself a varint of @c (id<<3)|type.
 *  - @b Conformance: the shipped test vectors include 64-bit values and will not
 *    decode in this mode.
 */
// #define SOFAB_DISABLE_INT64_SUPPORT

/* object descriptor configuration ********************************************/
/*!
 * @brief Object descriptor size profiles.
 *
 * The integer widths used for the @ref sofab_object_descr_field_t members
 * @c id, @c offset and @c size are selectable so the descriptor footprint can
 * be tuned to the messages actually in use. Smaller profiles shrink every
 * descriptor table at the cost of a lower addressable range.
 *
 * @c offset and @c size both index into the described object structure, so
 * they always share the same width; @c id is bounded by the highest field ID
 * in use. All three follow the selected profile.
 *
 * Profiles are ordered ascending by capacity so generated code can verify at
 * compile time that the corelib is configured wide enough, e.g.
 * @code
 *   // require at least 16-bit descriptors
 *   #if SOFAB_OBJECT_DESCR_PROFILE < SOFAB_OBJECT_DESCR_MEDIUM
 *   # error "generated descriptors require at least the MEDIUM profile"
 *   #endif
 *
 *   // or check concrete limits
 *   #if MY_MESSAGE_MAX_FIELD_ID > SOFAB_OBJECT_DESCR_ID_MAX
 *   # error "field IDs exceed the configured descriptor id width"
 *   #endif
 * @endcode
 *
 * A field that does not fit the selected profile is a compile error naming the
 * ceiling, not a silently truncated offset: every @c SOFAB_OBJECT_FIELD* macro
 * checks its id, offset and size against the three maxima below
 * (@c SOFAB_OBJECT_ASSERT_FITS_PROFILE in object.h). The check generates no code.
 */
#define SOFAB_OBJECT_DESCR_SMALL  1  /*!< uint8_t  id/offset/size (max 255) */
#define SOFAB_OBJECT_DESCR_MEDIUM 2  /*!< uint16_t id/offset/size (max 65535) */
#define SOFAB_OBJECT_DESCR_BIG    3  /*!< uint32_t id/offset/size (max 4294967295) */

/*! @brief Selected object descriptor profile (default: MEDIUM). */
#ifndef SOFAB_OBJECT_DESCR_PROFILE
# define SOFAB_OBJECT_DESCR_PROFILE SOFAB_OBJECT_DESCR_MEDIUM
#endif

#if SOFAB_OBJECT_DESCR_PROFILE == SOFAB_OBJECT_DESCR_SMALL
typedef uint8_t  sofab_object_descr_id_t;
typedef uint8_t  sofab_object_descr_offset_t;
typedef uint8_t  sofab_object_descr_size_t;
# define SOFAB_OBJECT_DESCR_ID_MAX     (UINT8_MAX)
# define SOFAB_OBJECT_DESCR_OFFSET_MAX (UINT8_MAX)
# define SOFAB_OBJECT_DESCR_SIZE_MAX   (UINT8_MAX)
#elif SOFAB_OBJECT_DESCR_PROFILE == SOFAB_OBJECT_DESCR_MEDIUM
typedef uint16_t sofab_object_descr_id_t;
typedef uint16_t sofab_object_descr_offset_t;
typedef uint16_t sofab_object_descr_size_t;
# define SOFAB_OBJECT_DESCR_ID_MAX     (UINT16_MAX)
# define SOFAB_OBJECT_DESCR_OFFSET_MAX (UINT16_MAX)
# define SOFAB_OBJECT_DESCR_SIZE_MAX   (UINT16_MAX)
#elif SOFAB_OBJECT_DESCR_PROFILE == SOFAB_OBJECT_DESCR_BIG
typedef uint32_t sofab_object_descr_id_t;
typedef uint32_t sofab_object_descr_offset_t;
typedef uint32_t sofab_object_descr_size_t;
# define SOFAB_OBJECT_DESCR_ID_MAX     (UINT32_MAX)
# define SOFAB_OBJECT_DESCR_OFFSET_MAX (UINT32_MAX)
# define SOFAB_OBJECT_DESCR_SIZE_MAX   (UINT32_MAX)
#else
# error "SOFAB_OBJECT_DESCR_PROFILE must be SOFAB_OBJECT_DESCR_SMALL, _MEDIUM or _BIG"
#endif

/* sanity checks **************************************************************/
#if !defined(__SIZEOF_DOUBLE__) && !defined(SOFAB_DISABLE_FP64_SUPPORT)
typedef char sofab_check_size_double[(sizeof(double) == 8) ? 1 : -1];
#endif

typedef char sofab_check_size_float[(sizeof(float) == 4) ? 1 : -1];
typedef char sofab_check_size_char_t[(sizeof(char) == 1) ? 1 : -1];
typedef char sofab_check_size_uint8_t[(sizeof(uint8_t) == 1) ? 1 : -1];
typedef char sofab_check_size_int8_t[(sizeof(int8_t) == 1) ? 1 : -1];
typedef char sofab_check_size_uint16_t[(sizeof(uint16_t) == 2) ? 1 : -1];
typedef char sofab_check_size_int16_t[(sizeof(int16_t) == 2) ? 1 : -1];
typedef char sofab_check_size_uint32_t[(sizeof(uint32_t) == 4) ? 1 : -1];
typedef char sofab_check_size_int32_t[(sizeof(int32_t) == 4) ? 1 : -1];
typedef char sofab_check_size_uint64_t[(sizeof(uint64_t) == 8) ? 1 : -1];
typedef char sofab_check_size_int64_t[(sizeof(int64_t) == 8) ? 1 : -1];

/* exported vars **************************************************************/
// SOFAB_EXTERN type sofab_<varname>;

/* prototypes *****************************************************************/

#ifdef __cplusplus
}
#endif

/** @} */ // end of defgroup

#endif /* SOFAB_H */
