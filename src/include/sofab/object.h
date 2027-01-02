/*!
 * @file object.h
 * @brief SofaBuffers C - Object encoder and decoder.
 *
 * This module implements a generic message encoder and decoder.
 * Since programmatic transcoding of messages using the corelib API can
 * generate a lot of program code under certain circumstances,
 * this generic transcoder helps to keep the footprint small.
 * Instead of API calls, a constant message description is used to
 * serialize and deserialize messages.
 * For large messages, these descriptions are smaller than the code
 * required for API calls. Even in projects with many messages,
 * program code can be saved by reusing the transcoder multiple times.
 * For small embedded projects with few small messages, however,
 * it may make sense to use the corelib without this transcoder.
 *
 * Typically, this module is used from generated code that defines
 * the message structures and their descriptors.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SOFAB_OBJECT_H
#define SOFAB_OBJECT_H

/**
 * @defgroup c_api C API
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

#ifndef SOFAB_OBJECT_C
# define SOFAB_OBJECT_EXTERN extern
#else
# define SOFAB_OBJECT_EXTERN
#endif

/* includes *******************************************************************/
#include <stddef.h>

#include "sofab/istream.h"
#include "sofab/ostream.h"

/* constants ******************************************************************/
/*!
 * @name Object field types
 * @brief Field type tags stored in @ref sofab_object_descr_field_t::type.
 *
 * Each descriptor field carries one of these tags; it selects which
 * encode/decode path the transcoder takes for that struct member. Pass the tag
 * as the @c type argument of the @ref SOFAB_OBJECT_FIELD family of macros.
 * @{
 */
#define SOFAB_OBJECT_FIELDTYPE_UNSIGNED 		0x0 /*!< Unsigned integer (uint8/16/32/64). */
#define SOFAB_OBJECT_FIELDTYPE_SIGNED   		0x1 /*!< Signed integer (int8/16/32/64). */
#define SOFAB_OBJECT_FIELDTYPE_FP32     		0x2 /*!< 32-bit floating point (float). */
#define SOFAB_OBJECT_FIELDTYPE_FP64     		0x3 /*!< 64-bit floating point (double). */
#define SOFAB_OBJECT_FIELDTYPE_STRING   		0x4 /*!< Null-terminated string. */
#define SOFAB_OBJECT_FIELDTYPE_BLOB     		0x5 /*!< Raw binary blob. Fixed full-capacity by default; a variable used-length variant is built with @ref SOFAB_OBJECT_FIELD_BLOB_SIZED (flagged via a non-zero @c nested_idx). */
#define SOFAB_OBJECT_FIELDTYPE_ARRAY_UNSIGNED	0x6 /*!< Array of unsigned integers. Fixed full-capacity by default; a length-carrying variant is built with @ref SOFAB_OBJECT_FIELD_ARRAY_SIZED (flagged via a non-zero @c nested_idx). */
#define SOFAB_OBJECT_FIELDTYPE_ARRAY_SIGNED   	0x7 /*!< Array of signed integers (sized variant as above). */
#define SOFAB_OBJECT_FIELDTYPE_ARRAY_FP32     	0x8 /*!< Array of 32-bit floats (sized variant as above). */
#define SOFAB_OBJECT_FIELDTYPE_ARRAY_FP64     	0x9 /*!< Array of 64-bit doubles (sized variant as above). */
#define SOFAB_OBJECT_FIELDTYPE_ARRAY_BOOLEAN  	0xA /*!< Array of booleans (sized variant as above); each element follows the §4.4 rule. */
#define SOFAB_OBJECT_FIELDTYPE_SEQUENCE       	0xB /*!< Nested object (encoded as a sequence). */
#define SOFAB_OBJECT_FIELDTYPE_BOOLEAN        	0xC /*!< Boolean. Rides the unsigned varint wire type, but every non-zero value decodes to @c true and is normalized (CORELIB_PLAN §4.4). */
/*! @} */

/*
 * A note for whoever adds the fourteenth tag: no *semantics* hang off a tag's
 * value. Nothing derives "this is an array" from a tag being numerically high —
 * the transcoder asks @ref _expected_opt what wire form the type takes and reads
 * the answer off that. The boolean tags are why: a scalar cannot be appended
 * after the array tags while a numeric test decides the two apart.
 *
 * Their *order*, though, is not free. The tags carrying a companion length in
 * @c nested_idx — BLOB and every ARRAY_* — are deliberately contiguous (0x5..0xA)
 * so @ref _sized_width is one range check. Scatter them and it becomes a compare
 * chain that -Os declines to inline at its five call sites, which costs ~600
 * instructions per message on a 434 B one. So: a sized tag goes at the end of
 * that run, an unsized one after it. Measured, not assumed — see the PR that
 * moved ARRAY_BOOLEAN out of 0xC.
 */

/* macros *********************************************************************/
/*!
 * @brief Build a scalar field descriptor (@ref sofab_object_descr_field_t).
 *
 * Derives the field offset and size from the struct type, so the descriptor
 * stays in sync with the C declaration. The element size is taken as the size
 * of the whole field (scalars are a single element).
 *
 * @param id     Field ID on the wire.
 * @param obj    Enclosing struct type (e.g. @c struct my_msg).
 * @param field  Member name within @p obj.
 * @param type   Field type tag (one of the scalar @ref SOFAB_OBJECT_FIELDTYPE_UNSIGNED "SOFAB_OBJECT_FIELDTYPE_*").
 */
#define SOFAB_OBJECT_FIELD(id, obj, field, type) \
    { id, offsetof(obj, field) + SOFAB_OBJECT_ASSERT_FITS_PROFILE(obj, field, id), \
      sizeof(((obj *)0)->field), 0, type, \
      /* on a SEQUENCE this slot says "has a default image" */ \
      ((type) == SOFAB_OBJECT_FIELDTYPE_SEQUENCE ? 0 : sizeof(((obj *)0)->field) & 0xF) }

/*!
 * @brief Build a variable-length blob field descriptor (reuses the BLOB type).
 *
 * A sized blob pairs a fixed-capacity buffer @p dfield (@c sizeof(dfield) bytes)
 * with a companion length member @p lfield holding how many bytes are actually
 * used (@c 0..sizeof(dfield)). On encode only @p lfield bytes reach the wire; on
 * decode the received length is stored back into @p lfield. The buffer capacity
 * never reaches the wire. This is the C counterpart of C++ @c sofab::FixedBytes,
 * and it produces byte-identical wire to a plain blob of the same actual length.
 *
 * @warning @p lfield @b must immediately precede @p dfield in @p obj, i.e.
 * @c offsetof(obj,dfield) @c == @c offsetof(obj,lfield)+sizeof(lfield); declare
 * them adjacently as @c { uintX lfield; uint8_t dfield[N]; }. Placing the length
 * @b before the buffer is alignment-robust: a byte buffer (alignment 1) always
 * abuts the length with no padding, for any @p lfield width and any @c N (a
 * length placed after the buffer could be padded away from @c offset+size). The
 * companion width @c sizeof(lfield) (one of 1/2/4/8) is stored in the
 * descriptor's @c nested_idx slot, which also flags the blob as sized: a plain
 * @ref SOFAB_OBJECT_FIELD blob keeps @c nested_idx @c == @c 0 and its original
 * fixed full-capacity behaviour.
 *
 * @param id      Field ID on the wire.
 * @param obj     Enclosing struct type.
 * @param dfield  Blob buffer member within @p obj (its size is the capacity).
 * @param lfield  Used-length member, declared immediately before @p dfield.
 */
#define SOFAB_OBJECT_FIELD_BLOB_SIZED(id, obj, dfield, lfield) \
    { id, offsetof(obj, dfield) + SOFAB_OBJECT_ASSERT_FITS_PROFILE(obj, dfield, id), \
      sizeof(((obj *)0)->dfield), \
      (uint8_t)(sizeof(((obj *)0)->lfield) \
                + SOFAB_OBJECT_ASSERT_LEN_ADJACENT(obj, dfield, lfield)), \
      SOFAB_OBJECT_FIELDTYPE_BLOB, \
      (sizeof(((obj *)0)->dfield) & 0xF) }

/*!
 * @brief Compile-time check that a field fits the configured descriptor profile.
 *
 * @ref SOFAB_OBJECT_DESCR_PROFILE narrows the descriptor's @c id, @c offset and
 * @c size members (SMALL: 8 bit, MEDIUM: 16, BIG: 32). A field past the
 * resulting ceiling does not merely fail to be described -- its offset is
 * silently truncated, so the walk reads and writes the wrong member. The
 * compiler's own @c -Woverflow catches the narrowing only as a warning, and only
 * where it is enabled; this makes it an error that names the cause, at no cost
 * to the descriptor.
 *
 * The test is the narrowing itself -- does the value survive the round trip
 * through the profile's type? -- not a comparison against the ceiling. A range
 * test is tautological wherever @c size_t is no wider than the member (BIG on a
 * 32-bit target), which @c -Wtype-limits rejects; the round trip is the same
 * question and is never trivially true.
 */
#define SOFAB_OBJECT_ASSERT_FITS_PROFILE(obj, field, id) \
    (0u * sizeof(struct { int field_exceeds_the_SOFAB_OBJECT_DESCR_PROFILE_id_offset_or_size_ceiling \
            : ((size_t)(sofab_object_descr_offset_t)(offsetof(obj, field)) \
                   == (size_t)(offsetof(obj, field)) \
               && (size_t)(sofab_object_descr_size_t)(sizeof(((obj *)0)->field)) \
                   == (size_t)(sizeof(((obj *)0)->field)) \
               && (size_t)(sofab_object_descr_id_t)(id) == (size_t)(id)) ? 1 : -1; }))

/*!
 * @brief Compile-time check that @p lfield immediately precedes @p dfield.
 *
 * Evaluates to 0, or fails to compile (negative array bound) when the two
 * members are not adjacent — i.e. when the compiler inserted padding between
 * them.
 *
 * Used by the @b field-level @c *_SIZED macros (@ref SOFAB_OBJECT_FIELD_BLOB_SIZED,
 * @ref SOFAB_OBJECT_FIELD_ARRAY_SIZED), and only by them. A field descriptor
 * knows one address — the field's own @c offset inside the enclosing object — so
 * "immediately before the storage" is the only anchor available to it, and the
 * adjacency has to hold. An @b object descriptor is not in that position: it
 * describes the whole object, so it can anchor at the object's start instead, and
 * @ref SOFAB_OBJECT_DESCR_SEQ_SIZED does exactly that
 * (@ref SOFAB_OBJECT_ASSERT_LEN_FIRST).
 */
#define SOFAB_OBJECT_ASSERT_LEN_ADJACENT(obj, dfield, lfield) \
    (0 * sizeof(struct { int length_member_must_sit_immediately_before_the_data_member \
            : (offsetof(obj, dfield) \
               == offsetof(obj, lfield) + sizeof(((obj *)0)->lfield)) ? 1 : -1; }))

/*!
 * @brief Compile-time check that @p lfield is the @b first member of @p obj.
 *
 * Evaluates to 0, or fails to compile (negative array bound) when @p lfield does
 * not sit at offset 0. Used by @ref SOFAB_OBJECT_DESCR_SEQ_SIZED, whose
 * descriptor records only the count's @e width and locates it at offset 0 of the
 * holder.
 */
#define SOFAB_OBJECT_ASSERT_LEN_FIRST(obj, lfield) \
    (0 * sizeof(struct { int length_member_must_be_the_first_member_of_the_object \
            : (offsetof(obj, lfield) == 0) ? 1 : -1; }))

/*!
 * @brief Build a nested-object (sequence) field descriptor.
 *
 * Like @ref SOFAB_OBJECT_FIELD but for a nested struct serialized as a
 * sequence. @p idx selects the child descriptor from the enclosing object's
 * @c nested_list.
 *
 * @param id     Field ID on the wire.
 * @param obj    Enclosing struct type.
 * @param field  Nested struct member within @p obj.
 * @param type   Field type tag (typically @ref SOFAB_OBJECT_FIELDTYPE_SEQUENCE).
 * @param idx    Index of the nested descriptor in the @c nested_list.
 */
#define SOFAB_OBJECT_FIELD_SEQUENCE(id, obj, field, type, idx) \
    { id, offsetof(obj, field) + SOFAB_OBJECT_ASSERT_FITS_PROFILE(obj, field, id), \
      sizeof(((obj *)0)->field), idx, type, 0 }

/*! @cond INTERNAL */
#if defined(SOFAB_DISABLE_OBJECT_DEFAULTS)
/* 0 when @p ok holds, else a build error that names the switch. A build without
 * default values would seed such a field with zero and omit it at zero, while the
 * other side reads the omission as the declared default. */
#  define _SOFAB_OBJECT_NO_DEFAULTS(ok) \
    (0u * sizeof(struct { int a_default_value_needs_SOFAB_DISABLE_OBJECT_DEFAULTS_to_be_off \
            : (ok) ? 1 : -1; }))
#endif
/*! @endcond */

/*!
 * @brief Build the field descriptor of a wrapper array that has a default.
 *
 * As @ref SOFAB_OBJECT_FIELD_SEQUENCE, for an array of @c string, @c blob or
 * @c array whose declared default is not empty. @ref sofab_object_init seeds the
 * field with @p image, and encode omits it when the held array equals the image:
 * its length and every element. An empty array differs from it and is written as
 * an explicit empty frame.
 *
 * @p image is a PREFIX of the holder: the length, then the used elements. It need
 * not have slots for the whole capacity, as long as its members sit at the same
 * offsets, so a two-element default costs two elements of @c .rodata whatever the
 * capacity. Its length must be in @c 1 ... the number of slots the image has.
 *
 * The image itself stands in the @c nested_list, directly after the holder:
 * @code
 * static const struct { uint8_t len; char s[2][8]; } names_default = { 2, { "a", "b" } };
 * static const sofab_object_descr_t *const nested[] = {
 *     &names_holder, SOFAB_OBJECT_DEFAULT_IMAGE(names_default) };
 * ... SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE(1, msg_t, names, 0, names_default)
 * @endcode
 *
 * The holder must be a sized one (@ref SOFAB_OBJECT_DESCR_SEQ_SIZED), and so must
 * every array inside it. An array of @c struct or @c union takes no image: such an
 * element has its default in its own type. The image counts as one entry of the
 * @c nested_list.
 *
 * @param id     Field ID on the wire.
 * @param obj    Enclosing struct type.
 * @param field  Holder member within @p obj.
 * @param idx    Index of the holder descriptor in the @c nested_list.
 * @param image  The default image object (not a pointer to it).
 */
/* Without the code that reads it the image would be ignored, and both sides would
 * disagree about an omitted field. */
#if defined(SOFAB_DISABLE_OBJECT_DEFAULTS)
#  define SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE(id, obj, field, idx, image) \
    { 0, 0, 0, 0, 0, _SOFAB_OBJECT_NO_DEFAULTS(0) }
#elif defined(SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS) || defined(SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT)
#  define SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE(id, obj, field, idx, image) \
    { 0, 0, 0, 0, 0, 0u * sizeof(char[ \
      an_array_default_needs_SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS_to_be_off ? 1 : -1]) }
#else
#  define SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE(id, obj, field, idx, image) \
    { id, offsetof(obj, field) + SOFAB_OBJECT_ASSERT_FITS_PROFILE(obj, field, id), \
      sizeof(image) + 0u * sizeof(struct { int a_default_image_may_not_be_longer_than_its_holder \
              : (sizeof(image) <= sizeof(((obj *)0)->field)) ? 1 : -1; }), \
      idx, SOFAB_OBJECT_FIELDTYPE_SEQUENCE, 1 }
#endif

/*! @brief The @c nested_list entry of a default image, see @ref SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE. */
#define SOFAB_OBJECT_DEFAULT_IMAGE(image) \
    ((const struct sofab_object_descr *)(const void *)&(image))

/*!
 * @brief Build an array field descriptor.
 *
 * Like @ref SOFAB_OBJECT_FIELD but the element size is taken from a single
 * array element (@c field[0]); the element count is derived at run time from
 * the total field size divided by the element size.
 *
 * @param id     Field ID on the wire.
 * @param obj    Enclosing struct type.
 * @param field  Array member within @p obj.
 * @param type   Field type tag (one of the array @ref SOFAB_OBJECT_FIELDTYPE_ARRAY_UNSIGNED "SOFAB_OBJECT_FIELDTYPE_ARRAY_*").
 */
#define SOFAB_OBJECT_FIELD_ARRAY(id, obj, field, type) \
    { id, offsetof(obj, field) + SOFAB_OBJECT_ASSERT_FITS_PROFILE(obj, field, id), \
      sizeof(((obj *)0)->field), 0, type, (sizeof(((obj *)0)->field[0]) & 0xF) }

/*!
 * @brief Build a length-carrying (sized) array field descriptor.
 *
 * A plain @ref SOFAB_OBJECT_FIELD_ARRAY has nowhere to keep a length: it derives
 * the element count from @c sizeof(field)/sizeof(field[0]), which is the array's
 * @b capacity. MESSAGE_SPEC §3 makes the schema @c count a capacity too and the
 * wire count @c M the array's @b length, with no element elided — so a capacity-
 * only object can never hold an array shorter than @c N, and a decode of
 * @c M @c < @c N followed by a re-encode silently lengthens the value back to
 * @c N. A sized array fixes that the same way @ref SOFAB_OBJECT_FIELD_BLOB_SIZED
 * fixes it for a blob: it pairs the fixed-capacity array @p dfield with a
 * companion length member @p lfield holding how many elements are actually used
 * (@c 0..N). On encode exactly @p lfield elements reach the wire — a trailing
 * element equal to the element default included, because @c M is the length; on
 * decode the received count is stored back into @p lfield. The capacity never
 * reaches the wire.
 *
 * @warning @p lfield @b must immediately precede @p dfield in @p obj, and the
 * two must be @b adjacent — @c offsetof(obj,dfield) @c == @c
 * offsetof(obj,lfield)+sizeof(lfield). For a sized @e blob that is automatic: a
 * byte buffer has alignment 1, so it abuts any length width. It is @b not
 * automatic here. An element wider than a byte carries a stricter alignment, so a
 * @e narrower length in front of it is padded away — @c { @c uint8_t @c len; @c
 * uint32_t @c vals[4]; @c } places @c vals at offset 4, three bytes past the
 * length, and the descriptor (which stores only the length's @e width and reads
 * it at @c offset @c - @c width) would address the padding instead. This macro
 * therefore does not assume the invariant, it @b asserts it: the adjacency is
 * checked at compile time (@ref SOFAB_OBJECT_ASSERT_LEN_ADJACENT), so a padded
 * pair is a build error rather than a silent misread. Declare the length at least
 * as wide as one element — @c { @c uint32_t @c len; @c uint32_t @c vals[4]; @c }
 * — or otherwise arrange the two members to leave no gap.
 *
 * The companion width @c sizeof(lfield) (one of 1/2/4/8) is stored in the
 * descriptor's @c nested_idx slot, which also flags the array as sized: a plain
 * @ref SOFAB_OBJECT_FIELD_ARRAY keeps @c nested_idx @c == @c 0 and encodes its
 * full capacity.
 *
 * @param id      Field ID on the wire.
 * @param obj     Enclosing struct type.
 * @param dfield  Array member within @p obj (its size is the capacity).
 * @param lfield  Used-length member (in elements), declared immediately before
 *                @p dfield.
 * @param type    Field type tag (one of the array @ref SOFAB_OBJECT_FIELDTYPE_ARRAY_UNSIGNED "SOFAB_OBJECT_FIELDTYPE_ARRAY_*").
 */
#define SOFAB_OBJECT_FIELD_ARRAY_SIZED(id, obj, dfield, lfield, type) \
    { id, offsetof(obj, dfield) + SOFAB_OBJECT_ASSERT_FITS_PROFILE(obj, dfield, id), \
      sizeof(((obj *)0)->dfield), \
      (uint8_t)(sizeof(((obj *)0)->lfield) \
                + SOFAB_OBJECT_ASSERT_LEN_ADJACENT(obj, dfield, lfield)), \
      type, (sizeof(((obj *)0)->dfield[0]) & 0xF) }

/*!
 * @name Count-word ceilings (@ref sofab_object_descr_t::count_extent)
 *
 * What the 16-bit count word can describe. Generated code can hold a schema
 * against these at compile time the way it holds a field id against
 * @ref SOFAB_ID_MAX, instead of discovering the ceiling as an assertion failure
 * inside this header -- which is why they are macros and not just prose.
 * @{
 */
/*! @brief Fields an object (message, struct, union) may declare. */
#define SOFAB_OBJECT_DESCR_FIELD_COUNT_MAX 255u
/*! @brief Bytes a PREFIX default image may describe (@ref SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS). */
#define SOFAB_OBJECT_DESCR_EXTENT_MAX      255u
/*! @brief Element slots a wrapper-array holder may declare (@ref SOFAB_OBJECT_DESCR_SEQ). */
#define SOFAB_OBJECT_DESCR_SLOT_COUNT_MAX  65535u
/*! @brief Position of the extent inside the count word. */
#define SOFAB_OBJECT_DESCR_EXTENT_SHIFT    8
/*! @} */

/*!
 * @brief Compile-time limit on an OBJECT's field count (message, struct, union).
 *
 * The low byte of @ref sofab_object_descr_t::count_extent holds it, so
 * @ref SOFAB_OBJECT_DESCR_FIELD_COUNT_MAX is the ceiling and a 256-field object
 * fails to compile here instead of wrapping silently. A wrapper-array HOLDER is
 * not affected: its slot count uses all 16 bits
 * (@ref SOFAB_OBJECT_ASSERT_SLOT_COUNT).
 */
#define SOFAB_OBJECT_ASSERT_FIELD_COUNT(n) \
    (0u * sizeof(struct { int an_object_may_not_declare_more_than_255_fields \
            : ((n) <= SOFAB_OBJECT_DESCR_FIELD_COUNT_MAX) ? 1 : -1; }))

/*!
 * @brief Compile-time limit on a PREFIX default image's byte extent.
 *
 * The high byte of @ref sofab_object_descr_t::count_extent holds the extent, and
 * an extent of 0 reads as "the image covers the whole object". A prefix longer
 * than @ref SOFAB_OBJECT_DESCR_EXTENT_MAX therefore has no extent that describes
 * it: recorded as 0, every field past the prefix would be seeded and compared
 * through the image, reading past its end. @ref SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS
 * refuses it here instead. A whole-object image of any length is not affected --
 * @ref SOFAB_OBJECT_DESCR_WITH_DEFAULTS records 0 for it, which is exactly right.
 */
#define SOFAB_OBJECT_ASSERT_EXTENT(n) \
    (0u * sizeof(struct { int a_prefix_default_image_may_not_exceed_255_bytes \
            : ((n) <= SOFAB_OBJECT_DESCR_EXTENT_MAX) ? 1 : -1; }))

/*!
 * @brief Compile-time limit on a wrapper-array holder's element slot count.
 *
 * A holder spends all 16 bits of @ref sofab_object_descr_t::count_extent on its
 * slot count, so @ref SOFAB_OBJECT_DESCR_SLOT_COUNT_MAX is the ceiling. Named
 * here rather than left to the narrowing in the initialiser: @c -Woverflow
 * reports that only where it is enabled, and a holder whose count wrapped walks
 * a fraction of its slots and rejects every element id above them as an
 * over-index (MESSAGE_SPEC §7.1) -- a silent change of meaning, not a build
 * failure.
 */
#define SOFAB_OBJECT_ASSERT_SLOT_COUNT(n) \
    (0u * sizeof(struct { int a_wrapper_array_may_not_declare_more_than_65535_slots \
            : ((n) <= SOFAB_OBJECT_DESCR_SLOT_COUNT_MAX) ? 1 : -1; }))

/*!
 * @brief The @ref sofab_object_descr_t::count_extent word of an object: the
 *        field count in the low byte, the default image's byte extent in the
 *        high byte.
 *
 * An extent of 0 reads as "the image covers the whole object": what every
 * descriptor written before the extent existed carries, what a union image uses,
 * and what an image too long for the high byte is recorded as. That last one is
 * right for a whole-object image -- the form every generated file before the
 * extent hands over, at any size -- and wrong for a prefix, which is why a
 * prefix goes through @ref SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS and is
 * refused there (@ref SOFAB_OBJECT_ASSERT_EXTENT) rather than clamped here.
 *
 * Generated code tests for @ref SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS, the
 * macro it calls, to tell a corelib that reads prefix images from one that does
 * not -- never for this helper.
 */
#define SOFAB_OBJECT_DESCR_COUNT_WORD(field_count, extent) \
    ((uint16_t)(((field_count) + SOFAB_OBJECT_ASSERT_FIELD_COUNT(field_count)) \
                | (uint16_t)(((extent) <= SOFAB_OBJECT_DESCR_EXTENT_MAX ? (extent) : 0u) \
                             << SOFAB_OBJECT_DESCR_EXTENT_SHIFT)))

/*!
 * @brief Build an object descriptor (@ref sofab_object_descr_t) without defaults.
 *
 * Fields whose value is all-zero are omitted from the encoding (see
 * @ref sofab_object_encode).
 *
 * @param field_list    Array of @ref sofab_object_descr_field_t for this object.
 * @param field_count   Number of entries in @p field_list.
 * @param nested_list   Array of pointers to nested @ref sofab_object_descr_t (may be NULL).
 * @param nested_count  Number of entries in @p nested_list.
 */
#define SOFAB_OBJECT_DESCR(field_list, field_count, nested_list, nested_count) \
    { (field_list), (nested_list), NULL, SOFAB_OBJECT_DESCR_COUNT_WORD(field_count, 0u), (nested_count), 0 }

/*!
 * @brief Build an object descriptor with a default-values reference.
 *
 * As @ref SOFAB_OBJECT_DESCR, but fields equal to the corresponding member in
 * @p default_struct are omitted from the encoding (instead of comparing against
 * zero), and @ref sofab_object_init seeds objects from it.
 *
 * @param field_list     Array of @ref sofab_object_descr_field_t for this object.
 * @param field_count    Number of entries in @p field_list.
 * @param nested_list    Array of pointers to nested @ref sofab_object_descr_t (may be NULL).
 * @param nested_count   Number of entries in @p nested_list.
 * @param default_struct Pointer to a fully-populated object holding the field
 *                       defaults. @c sizeof(*default_struct) is recorded as the
 *                       extent, or 0 ("the whole object") when it is longer than
 *                       @ref SOFAB_OBJECT_DESCR_EXTENT_MAX -- both mean the same
 *                       for a whole-object image, so this form takes one of any
 *                       size, as it always has. A PREFIX of the object goes
 *                       through @ref SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS: here,
 *                       one longer than the extent byte would be read as the whole
 *                       object and past its own end.
 */
#if defined(SOFAB_DISABLE_OBJECT_DEFAULTS)
#  define SOFAB_OBJECT_DESCR_WITH_DEFAULTS(field_list, field_count, nested_list, nested_count, default_struct) \
    { 0, 0, 0, 0, 0, _SOFAB_OBJECT_NO_DEFAULTS(0) }
#else
#  define SOFAB_OBJECT_DESCR_WITH_DEFAULTS(field_list, field_count,nested_list, nested_count, default_struct) \
    { (field_list), (nested_list), (default_struct), \
      SOFAB_OBJECT_DESCR_COUNT_WORD(field_count, sizeof(*(default_struct))), (nested_count), 0 }
#endif

/*!
 * @brief Build an object descriptor whose default image is a PREFIX of the object.
 *
 * As @ref SOFAB_OBJECT_DESCR_WITH_DEFAULTS, but @p default_prefix need not be a
 * whole object: any prefix of one will do, as long as every field it describes
 * sits at the same offset as in the object itself, because that is how the
 * fields are addressed. @c sizeof(*default_prefix) is recorded as the extent,
 * and a field at or past it is seeded with and compared against zero -- which is
 * what "no declared default" means. This is what the SofaBuffers generator emits
 * (the defaulted members first): a message that defaults one byte costs one byte
 * of @c .rodata instead of a copy of the whole object.
 *
 * The prefix may be at most @ref SOFAB_OBJECT_DESCR_EXTENT_MAX bytes; a longer
 * one is a build error (@ref SOFAB_OBJECT_ASSERT_EXTENT), because the extent has
 * no value that says how far it reaches. Hand over the whole object through
 * @ref SOFAB_OBJECT_DESCR_WITH_DEFAULTS instead.
 *
 * @param field_list     Array of @ref sofab_object_descr_field_t for this object.
 * @param field_count    Number of entries in @p field_list.
 * @param nested_list    Array of pointers to nested @ref sofab_object_descr_t (may be NULL).
 * @param nested_count   Number of entries in @p nested_list.
 * @param default_prefix Pointer to a prefix of the object holding the field defaults.
 */
#if defined(SOFAB_DISABLE_OBJECT_DEFAULTS)
#  define SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS(field_list, field_count, nested_list, nested_count, default_prefix) \
    { 0, 0, 0, 0, 0, _SOFAB_OBJECT_NO_DEFAULTS(0) }
#else
#  define SOFAB_OBJECT_DESCR_WITH_PREFIX_DEFAULTS(field_list, field_count, nested_list, nested_count, default_prefix) \
    { (field_list), (nested_list), (default_prefix), \
      SOFAB_OBJECT_DESCR_COUNT_WORD(field_count, sizeof(*(default_prefix)) \
                                + SOFAB_OBJECT_ASSERT_EXTENT(sizeof(*(default_prefix)))), \
      (nested_count), 0 }
#endif

/*!
 * @name Wrapper-array holder marker (@ref sofab_object_descr_t::fixed_seq)
 *
 * The @c fixed_seq slot packs two things: bit 0 flags the descriptor as a
 * wrapper-array holder, and the remaining bits carry the byte width of the
 * holder's companion element-count member (0 when it has none). It is the
 * holder-level counterpart of the way @c nested_idx doubles as the "is sized"
 * flag and the length width for @ref SOFAB_OBJECT_FIELD_BLOB_SIZED /
 * @ref SOFAB_OBJECT_FIELD_ARRAY_SIZED — with the flag kept in bit 0 so that every
 * plain "is this a holder?" test stays a truth test.
 * @{
 */
#define SOFAB_OBJECT_SEQ_HOLDER    0x01u /*!< Bit 0: this descriptor is a wrapper-array holder. */
#define SOFAB_OBJECT_SEQ_LEN_SHIFT 1     /*!< Shift of the length member's byte width (0 = unsized). */
#define SOFAB_OBJECT_UNION         0x80u /*!< Bit 7: a union; its tag is a sofab_object_descr_id_t at offset 0. */
/*! @} */

/*! @cond INTERNAL */
/* SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT removes the code that knows a holder. The
 * walk would treat one as a plain struct -- no length, no over-index reject, no
 * reset on re-open -- and nothing on the wire tells the two apart, so the decoder
 * cannot refuse it. Building the descriptor is refused here instead. */
#if defined(SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT)
#  define _SOFAB_OBJECT_HOLDER_BIT (0u * sizeof(char[ \
      a_wrapper_array_needs_SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT_to_be_off ? 1 : -1]))
#else
#  define _SOFAB_OBJECT_HOLDER_BIT SOFAB_OBJECT_SEQ_HOLDER
#endif
/*! @endcond */

/*!
 * @brief Build a fixed-capacity sequence-holder object descriptor.
 *
 * Like @ref SOFAB_OBJECT_DESCR, but marks the descriptor as a wrapper-array
 * holder: one whose fields are exactly the element slots
 * @c 0 … @p field_count - 1 of a bounded @c string / @c blob / @c struct /
 * @c union array (which lowers to a wrapper sequence). For such a descriptor a
 * wire element id outside that range is an over-index element and is rejected as
 * @ref SOFAB_RET_E_INVALID_MSG on decode (MESSAGE_SPEC §7/§7.1), rather than
 * silently skipped the way a message ignores an unknown forward-compatible id.
 *
 * That bound applies only to a field that survives MESSAGE_SPEC §7.3: an element
 * header whose wire type — or, for a @c fixlen element type, whose fixlen subtype
 * — contradicts the declared element type is skipped exactly as an unknown id is,
 * so its id is not an array index at all and nothing is left for the bound to
 * reject ("against a schema bound, this clause wins"). The element type tested
 * against is the one all slots share, taken from slot 0.
 *
 * The flag also selects the **positional** sparse rule of MESSAGE_SPEC §2/§5.1
 * on encode: inside a holder an element at an @e interior index equal to its
 * default is omitted (leaving an id gap) whatever its kind, and the element at
 * the @e last index is always written, because a wrapper carries no length and
 * *highest present id + 1* is what recovers it.
 *
 * This macro builds the **un-sized** holder: it has no length member, so its
 * @p field_count slots are all materialized, the last index is
 * @c field_count @c - @c 1 unconditionally, and the only two lengths it can
 * express are @c 0 (every slot default — the enclosing object omits the whole
 * field) and @c field_count. Use @ref SOFAB_OBJECT_DESCR_SEQ_SIZED to express
 * @c 0 … @c N like every other target.
 *
 * @param field_list    Array of @ref sofab_object_descr_field_t (the element slots).
 * @param field_count   Number of element slots (the array capacity N).
 * @param nested_list   Array of pointers to nested @ref sofab_object_descr_t (may be NULL).
 * @param nested_count  Number of entries in @p nested_list.
 */
#define SOFAB_OBJECT_DESCR_SEQ(field_list, field_count, nested_list, nested_count) \
    { (field_list), (nested_list), NULL, \
      (uint16_t)((field_count) + SOFAB_OBJECT_ASSERT_SLOT_COUNT(field_count)), \
      (nested_count), (uint8_t)_SOFAB_OBJECT_HOLDER_BIT }

/*!
 * @brief Build a length-carrying (sized) sequence-holder object descriptor.
 *
 * The wrapper-array counterpart of @ref SOFAB_OBJECT_FIELD_ARRAY_SIZED, and it
 * closes the same gap one level up. An un-sized holder
 * (@ref SOFAB_OBJECT_DESCR_SEQ) materializes all @p field_count element slots and
 * carries no length, so it can express only two lengths — @c 0 and @c N — while
 * MESSAGE_SPEC §5.1 gives a wrapper array the length *highest present id + 1*,
 * i.e. any of @c 0 … @c N. A sized holder adds the missing member: @p lfield holds
 * how many elements are actually used, exactly as a sized blob's companion holds
 * how many bytes are.
 *
 * What it buys, per MESSAGE_SPEC §2/§5.1:
 * - **encode** walks the slots @c [0, @p lfield) only — the last index is
 *   @c lfield @c - @c 1, not @c field_count @c - @c 1. An interior slot equal to
 *   its element default is omitted (id gap) whatever its kind; the slot at
 *   @c lfield @c - @c 1 is always written (a leaf as its value, a sequence element
 *   as an empty frame), because that is what carries the length. @c lfield @c ==
 *   @c 0 is the empty array and the enclosing object omits the field entirely.
 * - **decode** stores the received length — *highest present element id + 1* —
 *   back into @p lfield, so a received @c [{k:1}] re-encodes as one element
 *   instead of silently growing back to @c N. "Present" is an element that was
 *   actually bound: one skipped because its wire type contradicts the declared
 *   element type is skipped like an unknown id (§7.3) and counts for nothing, an
 *   empty one (empty frame, empty string) is present and counts.
 *
 * @warning @p lfield @b must be the @b first member of @p obj — @c
 * offsetof(obj,lfield) @c == @c 0. The descriptor stores only the count's
 * @e width and reads it at <b>offset 0 of the holder</b>, which is where this
 * macro requires it to be; the check is made at compile time
 * (@ref SOFAB_OBJECT_ASSERT_LEN_FIRST) rather than assumed.
 *
 * Anchoring at the holder's start — instead of at <em>first slot offset −
 * width</em>, the convention the @b field-level
 * @ref SOFAB_OBJECT_FIELD_BLOB_SIZED / @ref SOFAB_OBJECT_FIELD_ARRAY_SIZED must
 * keep — is what makes the count work for @b every element kind. The byte before
 * slot 0 is not always free: a blob element and a native inner-array row are
 * themselves SIZED, so each slot @e starts with its own used-length, and a count
 * placed in front of the slots is read as that element's length instead. Offset 0
 * of the holder has no such competition and needs no padding argument either: the
 * count may be narrower than the slots' alignment, the padding simply sits between
 * them. That also drops the old "declare the count at least as wide as the slot's
 * alignment" requirement.
 *
 * The width @c sizeof(lfield) (one of 1/2/4/8) is stored in the descriptor's
 * @c fixed_seq slot above the holder flag (@ref SOFAB_OBJECT_SEQ_LEN_SHIFT); a
 * plain @ref SOFAB_OBJECT_DESCR_SEQ keeps that width @c 0 and its original
 * full-capacity behaviour. Like @ref SOFAB_OBJECT_DESCR_SEQ this descriptor
 * carries no default image: @ref sofab_object_init on it clears @p lfield to 0.
 * A default belongs to the field that holds the array
 * (@ref SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE). Without one it is the @b empty
 * array, and "is default" means @c lfield @c == @c 0 (never a scan of the
 * slots, whose content past the used length is indeterminate — the same rule a
 * sized blob and a sized array follow).
 *
 * @param field_list    Array of @ref sofab_object_descr_field_t (the element slots).
 * @param field_count   Number of element slots (the array capacity N).
 * @param nested_list   Array of pointers to nested @ref sofab_object_descr_t (may be NULL).
 * @param nested_count  Number of entries in @p nested_list.
 * @param obj           The holder struct type.
 * @param lfield        Used-length member (in elements), declared @b first in
 *                      @p obj (at offset 0), ahead of the element slots.
 */
#define SOFAB_OBJECT_DESCR_SEQ_SIZED(field_list, field_count, nested_list, nested_count, obj, lfield) \
    { (field_list), (nested_list), NULL, \
      (uint16_t)((field_count) + SOFAB_OBJECT_ASSERT_SLOT_COUNT(field_count)), (nested_count), \
      (uint8_t)(_SOFAB_OBJECT_HOLDER_BIT \
                | (sizeof(((obj *)0)->lfield) << SOFAB_OBJECT_SEQ_LEN_SHIFT) \
                | 0u * sizeof(struct { int length_member_is_too_wide_to_share_fixed_seq_with_the_union_bit \
                        : ((sizeof(((obj *)0)->lfield) << SOFAB_OBJECT_SEQ_LEN_SHIFT) \
                           < SOFAB_OBJECT_UNION) ? 1 : -1; }) \
                | SOFAB_OBJECT_ASSERT_LEN_FIRST(obj, lfield)) }

/*!
 * @brief Build a tagged-union object descriptor.
 *
 * Like @ref SOFAB_OBJECT_DESCR — one field descriptor per `oneof` option — but
 * every option overlays the same storage (a C `union` inside @p obj), and the
 * tag member @p tfield, a @c sofab_object_descr_id_t at offset 0 of @p obj,
 * holds the id of the option the object currently holds. Only that option is
 * initialised, compared against its default and encoded (MESSAGE_SPEC §4.2: a
 * union frame carries at most one child); on decode the option received last
 * wins, and switching to a sequence option starts it from its default.
 *
 * **Encode** (MESSAGE_SPEC §2/§4.2). The held option is the only child the
 * union frame can carry. When it is the `default_id` option it is written like
 * an ordinary field — omitted iff it equals its default, so a union holding
 * `default_id` at its default is itself default and is omitted by its parent.
 * Any other held option is written @b even @b at @b its @b own @b default: a
 * scalar as its value, a string or sized blob as the empty value, a sized array
 * as count 0 (a fixlen array keeps its @c fixlen_word), and a sequence option
 * (struct, union or wrapper-array holder) as a present, possibly empty, frame.
 * Otherwise the receiver, whose fresh union holds `default_id`, could not tell
 * that another option was selected. A union holding a non-`default_id` option is
 * therefore never default, one level up included.
 *
 * **Decode** (MESSAGE_SPEC §7.4.1). The tag switches at the point where a field
 * is known to be bound — past the MESSAGE_SPEC §7.3 wire-type/subtype test — so a
 * skipped child or an unknown id never switches the union. A switch to a
 * sequence option starts it from its default (its own descriptor); the same
 * option received again continues its scope (§7.4 merge); a leaf option is
 * replaced whole by its payload — a scalar and a sized blob or array by their
 * value and length, a string by its payload and terminator, an array's slots past
 * the wire count by the element default the istream clears them to. A
 * capacity-only blob option is the one form that could NOT be replaced whole,
 * which is why it is not allowed (see below). Several children and re-opened
 * frames are legal: the option received last wins.
 *
 * @p default_image is the object's default image, or @c NULL. It covers the tag
 * and the `default_id` option @b only — a prefix of @p obj, never a full image:
 * the corelib reads the tag (the `default_id`) and, for a leaf `default_id`
 * option, that option's own bytes and companion length, and nothing else. A
 * non-`default_id` option is never compared (it is forced) and a sequence option
 * is always seeded through its own descriptor. So an image type is
 * `struct { sofab_object_descr_id_t which; }` when `default_id` names a sequence
 * option, or `struct { sofab_object_descr_id_t which; union { D; A align; } u; }`
 * for a leaf one, with @c offsetof(image, u) @c == @c offsetof(obj, u). @c NULL
 * means tag 0 with an all-zero `default_id` option — exactly what an image
 * carrying nothing but zeros would say, at no @c .rodata cost.
 *
 * Why one image is enough (MESSAGE_SPEC §4.2 / §6): a union option of type
 * string, blob or array may not declare a non-empty default. Init seeds only
 * `default_id`; the ≠-default test only ever compares a held `default_id`
 * option (any other held option is forced); a decode that switches to a
 * sequence option re-initialises it through its own descriptor, and a leaf
 * option is overwritten whole by its payload. No other option's default is ever
 * needed, so the options' overlay costs nothing in correctness.
 *
 * @warning A @c BLOB option @b must carry its length
 * (@ref SOFAB_OBJECT_FIELD_BLOB_SIZED), never the capacity-only form
 * @ref SOFAB_OBJECT_FIELDTYPE_BLOB "SOFAB_OBJECT_FIELD(…, BLOB)". A
 * capacity-only blob has nowhere to record the length it received, so its value
 * is always its full capacity: a peer sending fewer bytes than that (a different
 * schema revision, or a hostile one) leaves the rest at whatever the object held,
 * which in a union is the previously held option's payload — and encode would put
 * it back on the wire. The sized form has no such gap, because the length says
 * what the value is. @ref sofab_object_init asserts it.
 *
 * @warning Selecting an option by hand is the caller writing the tag @b and the
 * value — @b always both, for every option kind. The tag alone is never enough,
 * not even for an option "at its default": the options overlay each other and
 * @ref sofab_object_init seeds only the one held, so the storage of any other
 * option is indeterminate until the caller writes it. Encoding a string option
 * whose buffer was never written reads past it (the encoder measures a string
 * with @c strlen). For a sequence option at its default, "the value" is
 * @ref sofab_object_init on that option's own descriptor.
 *
 * A union frame is an ordinary sequence, so this descriptor needs sequence
 * support and carries no switch of its own: under
 * @c SOFAB_DISABLE_SEQUENCE_SUPPORT the macro fails to compile rather than
 * degrade to a plain struct, which no union survives (every overlaid option
 * would be initialised, compared and encoded).
 *
 * @param field_list    Array of @ref sofab_object_descr_field_t (one per option).
 * @param field_count   Number of options.
 * @param nested_list   Array of pointers to nested @ref sofab_object_descr_t (may be NULL).
 * @param nested_count  Number of entries in @p nested_list.
 * @param default_image Pointer to the prefix default image, or @c NULL (tag 0,
 *                      `default_id` option all-zero or a sequence).
 * @param obj           The union object type.
 * @param tfield        The tag member, a @c sofab_object_descr_id_t declared
 *                      @b first in @p obj (at offset 0).
 */
/*! @cond INTERNAL */
/* A union is a sequence on the wire, so the walk that reads it needs sequence
 * support and has no switch of its own: where sequences are compiled out a union
 * descriptor cannot be walked at all, and building one is a mistake the macro
 * reports here instead of silently degrading to a plain struct -- which no union
 * survives, since every overlaid option would be initialised, compared and
 * encoded. */
#if defined(SOFAB_DISABLE_SEQUENCE_SUPPORT)
#  define _SOFAB_OBJECT_UNION_BIT (0u * sizeof(char[ \
      SOFAB_OBJECT_DESCR_UNION_needs_sequence_support_but_SOFAB_DISABLE_SEQUENCE_SUPPORT_is_defined \
          ? 1 : -1]))
#else
#  define _SOFAB_OBJECT_UNION_BIT SOFAB_OBJECT_UNION
#endif
/* Without default values a fresh union always holds tag 0, so an image -- another
 * `default_id`, or a default of that option -- is refused. Only a literal NULL
 * gives the conditional the type of its other operand and passes. */
#if defined(SOFAB_DISABLE_OBJECT_DEFAULTS)
#  define _SOFAB_OBJECT_UNION_IMAGE_CHECK(image) \
    _SOFAB_OBJECT_NO_DEFAULTS(sizeof(*(1 ? (int (*)[2])0 : (image))) == sizeof(int[2]))
#else
#  define _SOFAB_OBJECT_UNION_IMAGE_CHECK(image) 0u
#endif
/*! @endcond */
#define SOFAB_OBJECT_DESCR_UNION(field_list, field_count, nested_list, nested_count, default_image, obj, tfield) \
    { (field_list), (nested_list), (const void *)(default_image), \
      SOFAB_OBJECT_DESCR_COUNT_WORD(field_count, 0u), (nested_count), \
      (uint8_t)(_SOFAB_OBJECT_UNION_BIT \
                | _SOFAB_OBJECT_UNION_IMAGE_CHECK(default_image) \
                | 0u * sizeof(struct { int tag_member_must_have_the_width_of_sofab_object_descr_id_t \
                        : sizeof(((obj *)0)->tfield) == sizeof(sofab_object_descr_id_t) ? 1 : -1; }) \
                | SOFAB_OBJECT_ASSERT_LEN_FIRST(obj, tfield)) }

/* types **********************************************************************/
/*!
 * @brief Description of a single field within a SofaBuffer object.
 */
typedef struct
{
    const sofab_object_descr_id_t id;		/*!< Field ID (width per SOFAB_OBJECT_DESCR_PROFILE) */
    const sofab_object_descr_offset_t offset;	/*!< Offset within the object structure (width per profile) */
    const sofab_object_descr_size_t size;		/*!< Size of the field in bytes; of the default image, for a wrapper array that has one (width per profile) */
    const uint8_t nested_idx;		/*!< SEQUENCE: index into the nested object descriptor list; a default image is the entry after it. BLOB/ARRAY: byte width of the companion length member (0 = not sized), see @ref SOFAB_OBJECT_FIELD_BLOB_SIZED / @ref SOFAB_OBJECT_FIELD_ARRAY_SIZED */
    const uint8_t type : 4;			/*!< Field type (4bit for types: 0x0..0xC) */
    const uint8_t element_size : 4;	/*!< Size of individual elements for arrays (4bit for type length: 1..8). SEQUENCE: 1 when it has a default image, see @ref SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE, else 0 */
} sofab_object_descr_field_t;

/*!
 * @brief Description of a SofaBuffer object structure.
 */
typedef struct sofab_object_descr
{
    const sofab_object_descr_field_t *const field_list;     /*!< Pointer to list of field descriptors */
    const struct sofab_object_descr *const *nested_list;    /*!< Pointer to list of nested object descriptors, and default images of wrapper arrays */
    const void *const default_values;                       /*!< Pointer to default values for fields (optional, may be NULL) */
    /*!
     * Field count and, for an object that is not a wrapper-array holder, the
     * byte extent of @ref default_values -- two things in one 16-bit slot,
     * which is what keeps this descriptor 16 bytes wide on a 32-bit target.
     *
     * - **Holder** (@ref SOFAB_OBJECT_SEQ_HOLDER): all 16 bits are the element
     *   slot count, so a wrapper array keeps its full capacity (a
     *   300-element `array<string>` is 300 slots). A holder never carries a
     *   default image, so there is no extent to store for it.
     * - **Object** (message, struct, union): the low 8 bits are the field count
     *   (@ref SOFAB_OBJECT_DESCR_FIELD_COUNT_MAX) and the high 8 bits are how
     *   many bytes of the object @ref default_values describes, counted from
     *   offset 0 (@ref SOFAB_OBJECT_DESCR_EXTENT_MAX, 0 = the whole object).
     *   Both ceilings are asserted by the descriptor macros, as is a holder's
     *   slot count (@ref SOFAB_OBJECT_DESCR_SLOT_COUNT_MAX).
     *
     * Read it through @c _field_count() and @c _default_extent(), never
     * directly.
     */
    const uint16_t count_extent;
    const uint8_t nested_count;                             /*!< Number of entries in @ref nested_list */
    const uint8_t fixed_seq;                                /*!< Wrapper-array holder marker: bit 0 (@ref SOFAB_OBJECT_SEQ_HOLDER) flags the holder — reject an unmatched (over-index) element id instead of skipping it, unless §7.3 already skips it on a contradicting wire type/subtype; the bits above @ref SOFAB_OBJECT_SEQ_LEN_SHIFT carry the byte width of the companion element-count member (0 = un-sized, see @ref SOFAB_OBJECT_DESCR_SEQ_SIZED) */
} sofab_object_descr_t;

/*!
 * @brief Decoder state for a SofaBuffer object.
 */
typedef struct
{
    const sofab_object_descr_t *info;      /*!< Pointer to object descriptor */
    uint8_t *dst;                          /*!< Destination buffer for decoded data */
    sofab_istream_decoder_t decoder;       /*!< Decoder state */
    uint8_t depth;                         /*!< Decoder depth */
} sofab_object_decoder_t;

/* prototypes *****************************************************************/

/*!
 * @brief Initializes an object structure with default values.
 *
 * This function populates the provided object structure with default values
 * as specified in the object descriptor. If no default values are provided,
 * the object is zero-initialized.
 *
 * @param info      Pointer to the object descriptor.
 * @param obj       Pointer to the object structure to initialize.
 * @return          SOFAB_RET_OK on success, or an error code on failure.
 */
extern sofab_ret_t sofab_object_init (
    const sofab_object_descr_t *info,
    void *obj);

/*!
 * @brief Encodes an object with the given descriptor into the output stream.
 *
 * The output stream context must be initialized prior to calling this function.
 * Fields equal to their default (the matching member of the descriptor's
 * default-values object, or zero when none is set) are skipped. Nested objects
 * are written as sequences.
 *
 * The skip rule covers a nested-object **field** too (MESSAGE_SPEC §2): one whose
 * every child equals its default is omitted entirely rather than framed as an
 * empty sequence, so an all-default object encodes to zero bytes. The comparison
 * is per child field, recursively, against the nested descriptor's declared
 * defaults — never a raw byte image — so struct padding cannot influence it and a
 * non-zero nested default is handled like any other. Absence reconstructs exactly
 * that default (@ref sofab_object_init), so the omission is value-preserving.
 *
 * Inside a **wrapper-array holder** (@ref SOFAB_OBJECT_DESCR_SEQ) the fields are
 * the array's element slots and the rule becomes **positional** (MESSAGE_SPEC
 * §2/§5.1): a wrapper carries no length, so the decoded length is *highest present
 * id + 1* and nothing that carries it may be elided.
 * - An element at an **interior** index equal to its default is **omitted**,
 *   leaving an id gap — a leaf is not written and a sequence-form element is not
 *   framed either. Both kinds obey one rule; there is no trailing-run elision and
 *   no fill-to-N.
 * - The element at the **last** index is **always written**: a leaf as its
 *   (default) value, a sequence element as an empty frame.
 *
 * **What "last index" means here.** It is the array's `length - 1`, and where the
 * length comes from is the holder descriptor's business:
 * - @ref SOFAB_OBJECT_DESCR_SEQ_SIZED carries an element-count member, so the
 *   length is that member (clamped to the capacity). Slots at or past it are not
 *   walked at all; the slot at `length - 1` is the one that is always written; a
 *   length of 0 writes nothing, and the field-level ≠-default test above omits the
 *   whole wrapper (the canonical encoding of the empty array, §2). All of
 *   @c 0 … @c N are expressible, as on every other target.
 * - a plain @ref SOFAB_OBJECT_DESCR_SEQ has no length member, so the value it
 *   holds occupies every slot and the length is @c field_count: the last index is
 *   @c field_count @c - @c 1 unconditionally. An all-default holder is the one
 *   exception — indistinguishable from the empty array there — and is omitted
 *   whole by the same field-level test. Lengths @c 1 … @c N-1 are not
 *   representable in that form.
 *
 * A compact scalar array encodes **every** element it holds (§3): its element
 * count is the length member of @ref SOFAB_OBJECT_FIELD_ARRAY_SIZED, or the full
 * capacity for a plain @ref SOFAB_OBJECT_FIELD_ARRAY. A trailing element equal to
 * the element default is *not* dropped — `[1,2,3,0,0]` and `[1,2,3]` are different
 * values.
 *
 * This descriptor-driven encoder uses none of the output stream's hold-back
 * framing (@c sofab_ostream_write_sequence_begin_lazy): it tests a field against
 * its default *before* opening anything, so it is canonical at every nesting
 * depth and no @c SOFAB_LAZY_SEQ_DEPTH window applies to it.
 *
 * @param ctx       Pointer to the output stream context.
 * @param info      Pointer to the object descriptor.
 * @param src       Pointer to the source object to serialize.
 *
 * @return SOFAB_RET_OK on success, otherwise an sofab_ret_t error code
 *         (e.g. SOFAB_RET_E_ARGUMENT for an unsupported descriptor field type,
 *         or a write error propagated from the output stream).
 */
extern sofab_ret_t sofab_object_encode (
    sofab_ostream_t *ctx,
    const sofab_object_descr_t *info,
    const void *src);

 /*!
 * @brief Field callback invoked during object decoding.
 *
 * Use this function as the field callback when initializing an input stream
 * for decoding objects with @ref sofab_istream_init. The @p usrptr must point
 * to a @ref sofab_object_decoder_t whose @c info and @c dst describe the target
 * object; for nested objects the decoder must be the first element of an array
 * with one slot per supported nesting level (see @c depth). The callback binds
 * the appropriate read for each known field ID. An unknown field ID is ignored
 * (skipped) for a normal message descriptor, but for a fixed-capacity
 * sequence-holder descriptor (see @ref SOFAB_OBJECT_DESCR_SEQ) it is an
 * over-index element and rejects the message via @ref sofab_istream_invalidate —
 * unless its header contradicts the declared element type, in which case §7.3
 * skips it first and no element, and therefore no element index, ever exists.
 *
 * Inside a **sized** holder (@ref SOFAB_OBJECT_DESCR_SEQ_SIZED) a matched element
 * id also raises the companion element-count member to @c id @c + @c 1, so that
 * when the wrapper closes it holds *highest present id + 1* — the array's length
 * per MESSAGE_SPEC §5.1, stored back exactly as a sized blob stores its received
 * byte length. The §7.4 reset below re-zeroes the member whenever the wrapper
 * re-opens, so a replaced array reports its own length and not the previous one's.
 *
 * **Only a bound element counts.** An element whose header wire type contradicts
 * the declared one is skipped "exactly as a field with an unknown id is skipped"
 * (§7.3) — and an unknown id leaves nothing behind, so it does **not** occupy its
 * id and does **not** count toward the length: the slot is reconstructed from the
 * element default and the array is byte-for-byte what it would have been had the
 * element never arrived. The ids §5.1 counts are the ones consumed as elements,
 * not the ones that merely appeared on the wire. A well-typed but **empty**
 * element — an empty frame, an empty string — is bound and does count; that is a
 * present element and not the same thing at all.
 *
 * @warning **Initialize @c dst with @ref sofab_object_init before every message.**
 * Decoding writes only the fields the wire actually carries; a field the sender
 * omitted because it equals its default is not written, so whatever the
 * destination already held stays. Re-using one object for a second message
 * therefore keeps stale values unless it is re-initialized first. This applies to
 * a @b sequence field as much as to a leaf one: MESSAGE_SPEC §2 omits an
 * all-default sequence field outright, and the §7.4 wrapper-replace reset inside
 * this callback only runs when a wrapper actually opens on the wire.
 *
 * @param ctx     Pointer to the active input stream context.
 * @param id      Field ID reported by the decoder.
 * @param size    Size of the field value in bytes (unused; kept for the callback signature).
 * @param count   Number of array elements (unused; kept for the callback signature).
 * @param usrptr  Pointer to the @ref sofab_object_decoder_t driving this object.
 */
extern void sofab_object_field_cb (
    sofab_istream_t *ctx,
    sofab_id_t id,
    size_t size,
    size_t count,
    void *usrptr);

#ifdef __cplusplus
}
#endif

/** @} */ // end of defgroup

#endif /* SOFAB_OBJECT_H */
