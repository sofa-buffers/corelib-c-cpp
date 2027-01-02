# ----------------------------------------
# Unity via FetchContent
# ----------------------------------------
include(FetchContent)

FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG        v2.7.0
)

FetchContent_MakeAvailable(unity)

# --- unity configuration ---
target_compile_options(unity
    PUBLIC
        -DUNITY_SUPPORT_64
        -DUNITY_INCLUDE_DOUBLE
)

# The hand-written Unity suites are max-only by design: their fixtures are sized
# to exercise the format, not to fit a narrowed descriptor. `fullscale_message_t`
# alone is 464 bytes, so under SOFAB_OBJECT_DESCR_SMALL (8-bit id/offset/size,
# ceiling 255) its fields cannot be described at all -- SOFAB_OBJECT_FIELD says so
# at compile time (SOFAB_OBJECT_ASSERT_FITS_PROFILE). Shrinking the fixtures to fit
# would be sizing the test to the narrowest profile rather than to the format, so
# SMALL builds the flag-tolerant vector runner instead, exactly as the reduced
# feature configs do (.github/workflows/ci.yml). MEDIUM and BIG build everything.
if(SOFAB_OBJECT_DESCR_PROFILE STREQUAL "SOFAB_OBJECT_DESCR_SMALL")
    message(STATUS
        "sofab: SOFAB_OBJECT_DESCR_SMALL -- skipping the max-only Unity suites "
        "(sofabtest, sofabtest_limits); sofab_vectortest covers this profile")
    set(SOFAB_SKIP_MAX_ONLY_TESTS ON)
endif()

if(NOT SOFAB_SKIP_MAX_ONLY_TESTS)
# --- test executable ---
add_executable(sofabtest
    main.c
    test_ostream.c
    test_istream.c
    test_object.c
    test_vectors.c
    test_utf8.c
)

target_compile_options(sofabtest
    PRIVATE -Wall -Wextra -Wpedantic -Werror -Wno-error=cpp
)

# The shared-vector harness reads assets/test_vectors.json from disk, so it is
# only wired in for hosted targets (host + QEMU-run Linux cross). Bare-metal
# "Generic" targets have no filesystem; there test_vectors.c compiles to a no-op
# and the JSON parser / engine are not linked at all.
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Generic")
    target_sources(sofabtest PRIVATE
        ../shared/sofab_test_json.c
        ../shared/sofab_test_vectors.c
    )
    target_include_directories(sofabtest PRIVATE ../shared)
    target_compile_definitions(sofabtest PRIVATE
        SOFAB_TEST_VECTORS=1
        SOFAB_TEST_VECTORS_PATH="${PROJECT_SOURCE_DIR}/assets/test_vectors.json"
    )
endif()

# --- add startup code and stubs for bare metal targets ---
if(CMAKE_SYSTEM_NAME STREQUAL "Generic")
    if(CMAKE_SYSTEM_PROCESSOR STREQUAL "avr")
        target_sources(sofabtest
            PRIVATE
                ../../utils/avr/sim.c)
        # For simavr (utils/avr/run-sim.c): an atmega2560 with 64 KB of RAM.
        target_link_options(sofabtest PRIVATE
            -Wl,--wrap=main,--defsym=__DATA_REGION_LENGTH__=0xfe00,--defsym=__stack=0xffff)

    elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "rl78")
        target_sources(sofabtest
            PRIVATE
                ../../utils/rl78/startup.c)

    elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "arm")
        target_sources(sofabtest
            PRIVATE
                ../../utils/cortex-m/startup.c
                ../../utils/cortex-m/newlib_stubs.c)
    endif()
endif()

# --- link libraries ---
target_link_libraries(sofabtest
    sofabuffers
    unity
)

# --- ctest registration ---
add_test(NAME test_c COMMAND sofabtest)
endif()  # NOT SOFAB_SKIP_MAX_ONLY_TESTS

# ----------------------------------------
# Standalone, feature-flag-tolerant conformance-vector runner
# ----------------------------------------
# The hand-written unit tests above are built only in the full "max"
# configuration. This separate runner links just the public library + JSON
# reader + shared vector engine, so it compiles under ANY combination of
# SOFAB_DISABLE_* flags and skips the vectors that need a disabled feature
# (each vector declares its "requires" capabilities). CI builds it across the
# feature matrix to exercise every configuration; build it on its own with
#   cmake --build <dir> --target sofab_vectortest
# It needs a filesystem to read the JSON, so it is hosted-targets only.
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Generic")
    add_executable(sofab_vectortest
        vectors_main.c
        ../shared/sofab_test_json.c
        ../shared/sofab_test_vectors.c
    )
    target_compile_options(sofab_vectortest
        PRIVATE -Wall -Wextra -Wpedantic -Werror -Wno-error=cpp
    )
    target_include_directories(sofab_vectortest PRIVATE ../shared)
    target_compile_definitions(sofab_vectortest PRIVATE
        SOFAB_TEST_VECTORS_PATH="${PROJECT_SOURCE_DIR}/assets/test_vectors.json"
    )
    target_link_libraries(sofab_vectortest sofabuffers)
    add_test(NAME test_vectors_c COMMAND sofab_vectortest)
endif()

# ----------------------------------------
# Constrained-ceiling suite (§6.2 / issue #150)
# ----------------------------------------
# SOFAB_FIXLEN_MAX / SOFAB_ARRAY_MAX drop to 65,535 where size_t is 16 bits, and
# the checks that read them live inside the library — so the lowered ceiling
# cannot be exercised by linking against `sofabuffers`, which was compiled with
# the wide one. This target therefore recompiles the library sources with the
# ceilings pinned to the constrained values, which is what lets a 64-bit host run
# the 16-bit profile's decode and encode behaviour. Nothing else in the build is
# affected: the shipped library keeps its own ceilings.
#
# The sources are listed here rather than reused from src/CMakeLists.txt because
# that file builds a *target*, not a source list. It is the same three files the
# stream codec is made of (object.c is not linked — this suite drives the stream
# API directly); if a fourth ever joins them and this list is not updated, the
# link fails loudly rather than silently testing less.
#
# Hosted-only (it has to run) and full-configuration-only (it writes blobs and
# arrays, which a reduced profile removes).
if(NOT SOFAB_SKIP_MAX_ONLY_TESTS
   AND NOT CMAKE_SYSTEM_NAME STREQUAL "Generic"
   AND NOT SOFAB_DISABLE_FIXLEN_SUPPORT
   AND NOT SOFAB_DISABLE_ARRAY_SUPPORT)
    add_executable(sofabtest_limits
        test_limits.c
        ${PROJECT_SOURCE_DIR}/src/istream.c
        ${PROJECT_SOURCE_DIR}/src/ostream.c
        ${PROJECT_SOURCE_DIR}/src/utf8.c
    )
    target_compile_options(sofabtest_limits
        PRIVATE -Wall -Wextra -Wpedantic -Werror -Wno-error=cpp
    )
    target_include_directories(sofabtest_limits
        PRIVATE ${PROJECT_SOURCE_DIR}/src/include)
    # Inherit whatever feature configuration the library was configured with, so
    # this suite tracks the surrounding build (notably SOFAB_ENABLE_STRICT_UTF8 in
    # the full-strict configuration) and differs from it in the ceilings alone.
    target_compile_definitions(sofabtest_limits PRIVATE
        $<TARGET_PROPERTY:sofabuffers,INTERFACE_COMPILE_DEFINITIONS>
        SOFAB_FIXLEN_MAX=65535
        SOFAB_ARRAY_MAX=65535
    )
    target_link_libraries(sofabtest_limits unity)
    add_test(NAME test_limits_c COMMAND sofabtest_limits)
endif()

# ----------------------------------------
# Object API without wrapper arrays (SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT)
# ----------------------------------------
# Recompiles the library sources for the same reason sofabtest_limits does: the
# switch lives inside object.c, and sofabtest itself is full of wrapper arrays,
# which that build refuses to compile.
if(NOT SOFAB_SKIP_MAX_ONLY_TESTS
   AND NOT CMAKE_SYSTEM_NAME STREQUAL "Generic"
   AND NOT SOFAB_DISABLE_FIXLEN_SUPPORT
   AND NOT SOFAB_DISABLE_ARRAY_SUPPORT
   AND NOT SOFAB_DISABLE_SEQUENCE_SUPPORT)
    add_executable(sofabtest_no_seq_array
        test_object_no_seq_array.c
        ${PROJECT_SOURCE_DIR}/src/istream.c
        ${PROJECT_SOURCE_DIR}/src/ostream.c
        ${PROJECT_SOURCE_DIR}/src/utf8.c
        ${PROJECT_SOURCE_DIR}/src/object.c
    )
    target_compile_options(sofabtest_no_seq_array
        PRIVATE -Wall -Wextra -Wpedantic -Werror -Wno-error=cpp
    )
    target_include_directories(sofabtest_no_seq_array
        PRIVATE ${PROJECT_SOURCE_DIR}/src/include)
    target_compile_definitions(sofabtest_no_seq_array PRIVATE
        $<TARGET_PROPERTY:sofabuffers,INTERFACE_COMPILE_DEFINITIONS>
        SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT
    )
    target_link_libraries(sofabtest_no_seq_array unity)
    add_test(NAME test_no_seq_array_c COMMAND sofabtest_no_seq_array)

    # The same file with a wrapper-array descriptor in it must not compile, and
    # for that reason: the match is on the name of the assertion in object.h.
    if(NOT CMAKE_CROSSCOMPILING)
        add_test(NAME test_no_seq_array_refused
            COMMAND ${CMAKE_C_COMPILER} -std=c99 -fsyntax-only
                -DSOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT -DSOFAB_TEST_BUILD_A_HOLDER
                -I${PROJECT_SOURCE_DIR}/src/include
                -I$<TARGET_PROPERTY:unity,SOURCE_DIR>/src
                ${CMAKE_CURRENT_SOURCE_DIR}/test_object_no_seq_array.c)
        set_tests_properties(test_no_seq_array_refused PROPERTIES
            PASS_REGULAR_EXPRESSION "a_wrapper_array_needs_SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT_to_be_off")

        # The same for the default values alone: refused with the switch, and accepted
        # without it, so that the refusal is known to come from the switch.
        set(_array_default ${CMAKE_C_COMPILER} -std=c99 -fsyntax-only
            -I${PROJECT_SOURCE_DIR}/src/include
            ${CMAKE_CURRENT_SOURCE_DIR}/test_object_array_default_refused.c)
        add_test(NAME test_array_default_refused
            COMMAND ${_array_default} -DSOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS)
        set_tests_properties(test_array_default_refused PROPERTIES
            PASS_REGULAR_EXPRESSION "an_array_default_needs_SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS_to_be_off")
        add_test(NAME test_array_default_accepted COMMAND ${_array_default})
    endif()
endif()

# ----------------------------------------
# Object API without default values (SOFAB_DISABLE_OBJECT_DEFAULTS)
# ----------------------------------------
# Recompiles the library sources for the same reason: sofabtest is full of default
# images, which that build refuses to compile.
if(NOT SOFAB_SKIP_MAX_ONLY_TESTS
   AND NOT CMAKE_SYSTEM_NAME STREQUAL "Generic"
   AND NOT SOFAB_DISABLE_FIXLEN_SUPPORT
   AND NOT SOFAB_DISABLE_ARRAY_SUPPORT
   AND NOT SOFAB_DISABLE_SEQUENCE_SUPPORT)
    add_executable(sofabtest_no_defaults
        test_object_no_defaults.c
        ${PROJECT_SOURCE_DIR}/src/istream.c
        ${PROJECT_SOURCE_DIR}/src/ostream.c
        ${PROJECT_SOURCE_DIR}/src/utf8.c
        ${PROJECT_SOURCE_DIR}/src/object.c
    )
    target_compile_options(sofabtest_no_defaults
        PRIVATE -Wall -Wextra -Wpedantic -Werror -Wno-error=cpp
    )
    target_include_directories(sofabtest_no_defaults
        PRIVATE ${PROJECT_SOURCE_DIR}/src/include)
    target_compile_definitions(sofabtest_no_defaults PRIVATE
        $<TARGET_PROPERTY:sofabuffers,INTERFACE_COMPILE_DEFINITIONS>
        SOFAB_DISABLE_OBJECT_DEFAULTS
    )
    target_link_libraries(sofabtest_no_defaults unity)
    add_test(NAME test_no_defaults_c COMMAND sofabtest_no_defaults)

    # Each of the four descriptors that carry an image: refused with the switch, by
    # the name of the assertion in object.h, and accepted without it.
    if(NOT CMAKE_CROSSCOMPILING)
        foreach(_image RANGE 1 4)
            set(_default_image ${CMAKE_C_COMPILER} -std=c99 -fsyntax-only
                -DSOFAB_TEST_IMAGE=${_image} -I${PROJECT_SOURCE_DIR}/src/include
                ${CMAKE_CURRENT_SOURCE_DIR}/test_object_no_defaults.c)
            add_test(NAME test_default_refused_${_image}
                COMMAND ${_default_image} -DSOFAB_DISABLE_OBJECT_DEFAULTS)
            set_tests_properties(test_default_refused_${_image} PROPERTIES
                PASS_REGULAR_EXPRESSION "a_default_value_needs_SOFAB_DISABLE_OBJECT_DEFAULTS_to_be_off")
            add_test(NAME test_default_accepted_${_image} COMMAND ${_default_image})
        endforeach()
    endif()
endif()
