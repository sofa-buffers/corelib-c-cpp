# --- core library sources ---
# utf8.c holds the hand-written UTF-8 validator behind SOFAB_STRICT_UTF8; the
# whole file is #if SOFAB_STRICT_UTF8, so in this footprint corelib's default
# (strict OFF) build it compiles to nothing — it stays in the source list
# unconditionally and costs zero .text unless SOFAB_ENABLE_STRICT_UTF8 is set.
set(SOFAB_SOURCES
    ostream.c
    istream.c
    utf8.c
)

# The object descriptor API lives entirely in object.c; disabling it drops
# that API and shrinks the library to the bare stream corelib. Opt-out: the
# object API is built by default unless SOFAB_DISABLE_OBJECT_API is set.
option(SOFAB_DISABLE_OBJECT_API "Exclude the object descriptor API (object.c)" OFF)
if(NOT SOFAB_DISABLE_OBJECT_API)
    list(APPEND SOFAB_SOURCES object.c)
endif()

add_library(sofabuffers ${SOFAB_SOURCES})

# Namespaced alias for modern-CMake consumers (matches the Conan package name
# sofa-buffers-corelib-c-cpp). Additive: the sofabuffers target is unchanged.
add_library(sofa-buffers::corelib ALIAS sofabuffers)

# BUILD_INTERFACE points at the in-tree headers; INSTALL_INTERFACE at the
# headers copied under <prefix>/include so installed/packaged consumers resolve
# #include <sofab/...> correctly.
target_include_directories(sofabuffers PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_options(sofabuffers PRIVATE -Wall -Wextra -Wpedantic)
if(SOFAB_WERROR)
    target_compile_options(sofabuffers PRIVATE -Werror -Wno-error=cpp)
endif()

# --- optional feature toggles ---
# Each option drops a slice of the wire format to shrink the build. The matching
# SOFAB_DISABLE_* macro also appears in the *public* headers, so it is applied
# PUBLIC: it is baked into the installed INTERFACE and every downstream consumer
# (in-tree, find_package, Conan) compiles the headers with the same
# configuration. Without this the library and a consumer's headers could
# disagree on which fields exist. Default OFF keeps the full feature set.
#
# (SOFAB_DISABLE_OBJECT_API is handled above because it selects a source file
# rather than a header guard.)
foreach(_sofab_feature
        ARRAY_SUPPORT
        SEQUENCE_SUPPORT
        FIXLEN_SUPPORT
        FP64_SUPPORT
        INT64_SUPPORT
        INTEGER_OVERFLOW_CHECK)
    option(SOFAB_DISABLE_${_sofab_feature}
        "Exclude ${_sofab_feature} from the SofaBuffers wire format" OFF)
    if(SOFAB_DISABLE_${_sofab_feature})
        target_compile_definitions(sofabuffers PUBLIC SOFAB_DISABLE_${_sofab_feature})
    endif()
endforeach()

# The hold-back sequence openers are configured the same way and for the same
# reason, but declared here rather than in the loop above, because what this one
# does differs in kind from its six siblings:
#   - it removes an encoder mechanism, not a wire type. The bytes differ only for
#     a sequence field that turns out all-default, which this build frames empty
#     instead of omitting (MESSAGE_SPEC §2) -- well-formed, value-identical and
#     accepted by every decoder, just not canonical (CORELIB_PLAN §6);
#   - it changes the *layout* of sofab_ostream_t (the pending run and its counter
#     leave the struct), so a library and a consumer that disagree about it is a
#     silent ABI mismatch, not a missing declaration. PUBLIC is what makes that
#     impossible, which is why this must not be passed as a bare -D;
#   - the C++ wrapper rejects it outright with an #error: it is a footprint switch
#     for pure-C consumers, which encode through sofab_object_encode() and never
#     open a lazy sequence at all.
option(SOFAB_DISABLE_LAZY_SEQ_SUPPORT
    "Exclude the hold-back sequence openers and the pending run in sofab_ostream_t" OFF)
if(SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
    target_compile_definitions(sofabuffers PUBLIC SOFAB_DISABLE_LAZY_SEQ_SUPPORT)
endif()

# The encode-side bound refusal (sofab_object_encode refuses a string member that
# fills its char[maxlen + 1] storage without a terminator; the C++ wrapper reads
# the same macro as sofab::ENCODE_BOUNDS). A footprint switch for a caller that
# guarantees its values fit: it removes a check, not a wire construct. PUBLIC so
# the C++ wrapper's generated checks and object.c agree.
option(SOFAB_DISABLE_ENCODE_BOUNDS
    "Remove the encode-side refusal of an over-bound value" OFF)
if(SOFAB_DISABLE_ENCODE_BOUNDS)
    target_compile_definitions(sofabuffers PUBLIC SOFAB_DISABLE_ENCODE_BOUNDS)
endif()

# Wrapper arrays (string, blob, struct, union and array elements) in the object
# API. A footprint switch for a schema that has structs but no such array: it
# removes code from object.c only, the stream API and the C++ wrapper keep them.
# PUBLIC because the public header refuses a wrapper-array descriptor with it.
option(SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT
    "Exclude arrays of string, blob, struct, union and array from the object API" OFF)
if(SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT)
    target_compile_definitions(sofabuffers PUBLIC SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT)
endif()

# Only the default values of such arrays. PUBLIC for the same reason.
option(SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS
    "Exclude default values of arrays of string, blob and array from the object API" OFF)
if(SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS)
    target_compile_definitions(sofabuffers PUBLIC SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS)
endif()

# Every default value, of scalar fields and unions too. PUBLIC for the same reason.
option(SOFAB_DISABLE_OBJECT_DEFAULTS
    "Exclude default values from the object API: every field starts at zero or empty" OFF)
if(SOFAB_DISABLE_OBJECT_DEFAULTS)
    target_compile_definitions(sofabuffers PUBLIC SOFAB_DISABLE_OBJECT_DEFAULTS)
endif()

# The object descriptor width profile is configured the same way, and for the
# same reason applied PUBLIC: SOFAB_OBJECT_DESCR_PROFILE selects the integer
# widths of sofab_object_descr_field_t in the *public* header, so the library and
# every consumer must agree on it. Left empty by default, which lets sofab.h pick
# its own default (MEDIUM) rather than this file restating it.
set(SOFAB_OBJECT_DESCR_PROFILE "" CACHE STRING
    "Object descriptor size profile: SOFAB_OBJECT_DESCR_SMALL, _MEDIUM or _BIG")
if(SOFAB_OBJECT_DESCR_PROFILE)
    target_compile_definitions(sofabuffers PUBLIC
        SOFAB_OBJECT_DESCR_PROFILE=${SOFAB_OBJECT_DESCR_PROFILE})
endif()

# Strict UTF-8 validation is opt-IN in this footprint corelib: CORELIB_PLAN §6.4
# lets constrained profiles default the check OFF (zero .text/.rodata cost), so
# unlike the SOFAB_DISABLE_* toggles above this one enables a check that is off by
# default. Turn it on with -DSOFAB_ENABLE_STRICT_UTF8=ON (conformance/fuzzer/CI
# builds do). Applied PUBLIC so downstream headers resolve SOFAB_STRICT_UTF8
# identically to the library. The legacy -DSOFAB_DISABLE_STRICT_UTF8 still forces
# it OFF at the preprocessor level (now also the default), so it stays harmless.
option(SOFAB_ENABLE_STRICT_UTF8 "Enable strict UTF-8 validation of string fields" OFF)
if(SOFAB_ENABLE_STRICT_UTF8)
    target_compile_definitions(sofabuffers PUBLIC SOFAB_ENABLE_STRICT_UTF8)
endif()

# The §7.3 skip counter is opt-IN for the same reason: it is a diagnostic no
# decode reads, and this corelib pays for nothing it does not need. Measured cost
# when ON is 16-24 bytes of .text (tools/footprint.sh), no .data/.bss. PUBLIC so
# downstream headers — in particular the C++ wrapper's skipped() — resolve
# SOFAB_SKIP_COUNTER exactly as the library did.
option(SOFAB_ENABLE_SKIP_COUNTER "Count fields skipped on a §7.3 type contradiction" OFF)
if(SOFAB_ENABLE_SKIP_COUNTER)
    target_compile_definitions(sofabuffers PUBLIC SOFAB_ENABLE_SKIP_COUNTER)
endif()

# Skipped under LTO: the archive then holds IR rather than machine code, and
# code generation is deferred to the link. GNU size reads a GCC member as a
# near-empty ELF and reports 32 bytes of .text for the whole file; a Clang
# member is LLVM bitcode, which it cannot read at all -- it exits non-zero and
# fails the build on the archive rule. Neither outcome is the footprint this
# command exists to display, so there is nothing to display in that
# configuration. (utils/ci/build-one.sh skips its own size step for the same
# reason.)
find_program(SIZE_EXECUTABLE NAMES size)
if(SIZE_EXECUTABLE AND NOT SOFAB_ENABLE_LTO)
    add_custom_command(TARGET sofabuffers POST_BUILD
        COMMAND "${SIZE_EXECUTABLE}" "$<TARGET_FILE:sofabuffers>"
        COMMENT "Displaying size of sofabuffers"
        VERBATIM
    )
endif()

# ----------------------------------------------------------------------------
# Install / export rules
# ----------------------------------------------------------------------------
# These make the library consumable via find_package() and drive the Conan
# recipe (see conanfile.py). Guarded so the
# rules stay out of the way when this project is embedded via add_subdirectory.
option(SOFAB_INSTALL "Generate install and CMake package-config rules" ON)
if(SOFAB_INSTALL)
    include(../cmake/sofab_install.cmake)
endif()