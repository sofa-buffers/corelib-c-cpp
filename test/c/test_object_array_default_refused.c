/*!
 * @file test_object_array_default_refused.c
 * @brief SofaBuffers C - a wrapper array with a default, in a build without them.
 *
 * Not linked into a test: with SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS this file must
 * NOT compile, and without the switch it must (ctest test_array_default_refused,
 * test_array_default_accepted).
 *
 * SPDX-License-Identifier: MIT
 */

#include "sofab/object.h"

typedef struct { uint8_t len; char s[4][8]; } names_t;
typedef struct { names_t names; } msg_t;
static const struct { uint8_t len; char s[1][8]; } names_default = { 1, { "a" } };
extern const sofab_object_descr_t names_holder;

const sofab_object_descr_t *const msg_nested[] = {
    &names_holder, SOFAB_OBJECT_DEFAULT_IMAGE(names_default) };
const sofab_object_descr_field_t msg_fields[] = {
    SOFAB_OBJECT_FIELD_SEQUENCE_WITH_IMAGE(0, msg_t, names, 0, names_default),
};
