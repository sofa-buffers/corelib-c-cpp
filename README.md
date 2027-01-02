<p align="center"><img src="assets/sofabuffers_logo.png" alt="SofaBuffers" height="140"></p>

# SofaBuffers

<b>Structured Objects For Anyone</b><br>
<i>... so optimized, feels amazing.</i>

[Would you like to know more?](https://github.com/sofa-buffers)

## SofaBuffers C/C++ library

[![CI](https://github.com/sofa-buffers/corelib-c-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/sofa-buffers/corelib-c-cpp/actions/workflows/ci.yml)
[![C coverage](https://img.shields.io/endpoint?url=https://raw.githubusercontent.com/sofa-buffers/corelib-c-cpp/badges/coverage-c.json)](https://github.com/sofa-buffers/corelib-c-cpp/actions/workflows/ci.yml)
[![Docs](https://img.shields.io/badge/docs-online-blue)](https://sofa-buffers.github.io/corelib-c-cpp/)

[GitHub repository](https://github.com/sofa-buffers/corelib-c-cpp)

A **small**, **heap-free**, **streaming** implementation of the SofaBuffers (*Sofab*)
serialization format in **C99**, with a header-only **C++20 wrapper**. Messages of any size
are written and read through small buffers, and the bytes are identical to every other
SofaBuffers library. It runs on everything from bare-metal microcontrollers upwards.

It can be used by hand or with the code that [`sofabgen`](https://github.com/sofa-buffers/generator) generates from a
schema. The wire format is specified in the [SofaBuffers documentation](https://github.com/sofa-buffers/documentation).

For servers and desktops there is [`corelib-cpp`](https://github.com/sofa-buffers/corelib-cpp), see
[Choosing between the two C/C++ corelibs](#choosing-between-the-two-cc-corelibs).

### Requirements

- A **C99** compiler. For the C++ wrapper: C++20 with GCC 11+ or Clang 14+.
- [CMake](https://cmake.org/) **3.10+**, unless you add the source files to your own build. The
  tests need 3.16+.

### Dependencies

**None.** The C core uses only the C standard headers, the C++ wrapper only the C++ standard
library. Its heap-free part also compiles with `-fno-exceptions -fno-rtti`.

### Built with the following compilers

| Target | Toolchain | CI |
| - | - | - |
| x86_64 | GCC and Clang, the oldest (GCC 11, Clang 14) and the newest | builds and runs all tests |
| AArch64, RISC-V 64 | GCC | builds, runs the tests in QEMU |
| MIPS, PowerPC (big endian) | GCC | builds, runs the tests in QEMU |
| Cortex-M0/M3/M7/M23/M55 | arm-none-eabi | builds |
| RISC-V 32 (rv32i, rv32imc, rv32ec) | riscv64-unknown-elf | builds |
| RL78 | LLVM for RL78 | builds |
| AVR / ATmega | avr-gcc | builds (ATmega8), runs the unit tests in simavr (ATmega2560) |

### Packaging

The package is `sofa-buffers-corelib-c-cpp`, the CMake target `sofa-buffers::corelib`.

**CMake** (`FetchContent`):

```cmake
include(FetchContent)
FetchContent_Declare(
  sofa-buffers-corelib-c-cpp
  GIT_REPOSITORY https://github.com/sofa-buffers/corelib-c-cpp.git
  GIT_TAG        <tag or branch>
)
FetchContent_MakeAvailable(sofa-buffers-corelib-c-cpp)
target_link_libraries(my_app PRIVATE sofa-buffers::corelib)
# Only for the C++ wrapper (<sofab/sofab.hpp>); needs CMake 3.12:
target_compile_features(my_app PRIVATE cxx_std_20)
```

**Conan**:

```cmake
find_package(sofa-buffers-corelib-c-cpp CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE sofa-buffers::corelib)
```

**Arduino / PlatformIO**: `library.properties` and `library.json` are included.

## Why this design

| Goal | How |
|------|-----|
| Streaming **out** | `sofab_ostream` writes into a small caller buffer and calls a flush callback when it fills. |
| Streaming **in** | `sofab_istream` takes chunks of any size and calls you for each field. |
| No unnecessary copies | A value is copied once, straight into the destination you name. |
| No allocation | Every context and buffer is provided by the caller. |
| Small footprint | Parts of the format can be switched off; from about 1 KB of flash, see [Footprint](#footprint). |
| Type safety | One function per type in C; the C++ wrapper resolves types at compile time. |
| C++ without surprises | No exceptions, no `std::iostream`; errors are kept in a `Result`. |
| Reserve-offset | `sofab_ostream_init` takes an offset that leaves room for a protocol header. |
| Cross-language compatibility | The shared conformance vectors run in the test suite, also on big-endian targets. |

## Usage

The examples use the C core. The C++ wrapper `sofab/sofab.hpp` has the same functions in
`sofab::OStreamInline`, `sofab::IStreamObject` and `sofab::IStreamInto`.

### Serialize

```c
#include "sofab/ostream.h"

uint8_t buf[64];
sofab_ostream_t os;
sofab_ostream_init(&os, buf, sizeof(buf), 0, NULL, NULL);

sofab_ostream_write_unsigned(&os, 1, 42);
sofab_ostream_write_signed(&os, 2, -7);
sofab_ostream_write_string(&os, 3, "hi");

size_t used = sofab_ostream_bytes_used(&os);   /* buf[0..used] holds the message */
```

### Serialize stream

```c
static void on_flush(sofab_ostream_t *os, const uint8_t *data, size_t len, void *usrptr)
{
    int fd = *(int *)usrptr;
    write(fd, data, len);   /* stream the chunk out; the buffer is then reused */
}

uint8_t scratch[16];
sofab_ostream_t os;
sofab_ostream_init(&os, scratch, sizeof(scratch), 0, on_flush, &fd);

for (uint32_t i = 0; i < 1000; i++)
    sofab_ostream_write_unsigned(&os, i, i);

sofab_ostream_flush(&os);   /* flush the final partial buffer */
```

### Deserialize

Name a destination for each field you need in the callback; other fields are skipped. So is a
field whose type on the wire is a different one.

```c
#include "sofab/istream.h"

struct my_msg { uint64_t a; int64_t b; char text[16]; };

static void on_field(sofab_istream_t *is, sofab_id_t id,
                     size_t size, size_t count, void *usrptr)
{
    struct my_msg *m = usrptr;
    (void)size; (void)count;
    switch (id)
    {
        case 1: sofab_istream_read_u64(is, &m->a); break;
        case 2: sofab_istream_read_i64(is, &m->b); break;
        case 3: sofab_istream_read_string(is, m->text, sizeof(m->text)); break;
    }
}

struct my_msg msg = {0};
sofab_istream_t is;
sofab_istream_init(&is, on_field, &msg);
sofab_istream_feed(&is, buf, used);
```

### Deserialize stream

```c
struct my_msg msg = {0};
sofab_istream_t is;
sofab_istream_init(&is, on_field, &msg);

for (size_t i = 0; i < used; i++)   /* feed whatever arrives — here one byte at a time */
    sofab_istream_feed(&is, &buf[i], 1);
/* a field split across feeds is buffered internally and resumed */
```

| Return value | C++ `Result` | Meaning |
|---|---|---|
| `SOFAB_RET_OK` | `ok()` | the bytes end at a field boundary |
| `SOFAB_RET_INCOMPLETE` | `incomplete()` | the bytes end inside a field or an open sequence; feed more, or treat it as truncation at the end of input |
| `SOFAB_RET_E_INVALID_MSG` | `invalid()` | malformed message, or a value larger than its destination or schema limit |
| – | `limitExceeded()` | a configured limit was exceeded |

There is no finish step. After an error, start again with `sofab_istream_init`.

### Code generator

**C** (`sofabgen --lang c`): a struct with `_init`, `_encode` and `_decode`, described by
constant tables.

```c
#include "message/point.h"   /* generated by: sofabgen --lang c */

/* encode */
message_Point_t out;
message_point_init(&out);              /* apply schema defaults */
out.x = 3; out.y = 4;
uint8_t buf[MESSAGE_POINT_MAX_SIZE];
size_t used;
message_point_encode(&out, buf, sizeof(buf), &used);

/* decode */
message_Point_t in;
message_point_init(&in);
message_point_decode(&in, buf, used);  /* in.x == 3, in.y == 4 */
```

**C++** (`sofabgen --lang cpp`):

```cpp
Point pt; pt.x = 3; pt.y = 4;
std::vector<uint8_t> wire = pt.encode();
Point got = Point::decode(wire.data(), wire.size());   // got.x == 3, got.y == 4
```

### Feature flags

Set these as CMake options, so that the library and your code get the same values. Savings are
listed under [Footprint](#footprint).

| Switch | Set with | Default | Effect |
| - | - | - | - |
| `SOFAB_DISABLE_FIXLEN_SUPPORT` | CMake option | off | Drop fixed-length fields: floats, strings, and blobs |
| `SOFAB_DISABLE_ARRAY_SUPPORT` | CMake option | off | Drop array fields (scalar arrays and fixed-length arrays) |
| `SOFAB_DISABLE_SEQUENCE_SUPPORT` | CMake option | off | Drop nested sequence framing |
| `SOFAB_DISABLE_LAZY_SEQ_SUPPORT` | CMake option | off | Drop the functions that leave out empty nested sequences (`..._begin_lazy`, `..._end_keep`). Only for C code that encodes with `sofab_object_encode()`, which does not need them. Changes the layout of `sofab_ostream_t`; not possible with the C++ wrapper |
| `SOFAB_DISABLE_FP64_SUPPORT` | CMake option | off | Drop 64-bit float (`fp64`); auto-defined where `double` is not 8 bytes |
| `SOFAB_DISABLE_INT64_SUPPORT` | CMake option | off | Narrow scalar varints from 64-bit to 32-bit (drops the `u64`/`i64` helpers) |
| `SOFAB_DISABLE_INTEGER_OVERFLOW_CHECK` | CMake option | off | Skip integer overflow checks when decoding (smaller/faster, less safe) |
| `SOFAB_DISABLE_ENCODE_BOUNDS` | CMake option | off | Do not refuse a string that fills its `char[maxlen + 1]` without a terminator when encoding. Blob lengths and array counts are limited to the capacity either way |
| `SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT` | CMake option | off | Drop arrays of `string`, `blob`, `struct`, `union` and `array` from the object API. Structs, unions and scalar arrays stay. A schema with such an array then does not compile. Together with `SOFAB_DISABLE_ARRAY_SUPPORT` it leaves structs and no arrays |
| `SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS` | CMake option | off | Drop default values of arrays of `string`, `blob` and `array` from the object API. The arrays stay and start empty. A schema with such a default then does not compile |
| `SOFAB_DISABLE_OBJECT_DEFAULTS` | CMake option | off | Drop all default values from the object API. Every field starts at 0, `false` or empty. A schema with another default then does not compile, nor does a union without an option 0 or with another `default_id` |
| `SOFAB_DISABLE_OBJECT_API` | CMake option | off | Exclude the descriptor-driven object API (`object.c`) and leave the bare stream corelib |

> **A build without a wire type rejects every message that contains it, even in a field you do
> not read** (`SOFAB_RET_E_INVALID_MSG`). This applies to `FIXLEN`, `ARRAY`, `SEQUENCE`,
> `FP64` and `INT64`. Use such a build only if you control both ends of the connection.
> Fields before the rejected one have already reached your callback.

`SOFAB_DISABLE_INT64_SUPPORT` also limits field ids to `UINT32_MAX >> 3` and changes the types
in public functions, so 32-bit and 64-bit builds are not ABI-compatible. The shared vectors
contain 64-bit values and do not decode in such a build.

Settings with a value:

| Switch | Set with | Default | Effect |
| - | - | - | - |
| `SOFAB_LAZY_SEQ_DEPTH` | macro only | `8` | How many empty nested sequences can be left out (1 to 255). A deeper one is written as an empty frame: two more bytes, the same value for every reader. 4 bytes of RAM per level and stream |
| `SOFAB_OBJECT_DESCR_PROFILE` | CMake cache variable | `SOFAB_OBJECT_DESCR_MEDIUM` | Integer width in the descriptor tables of your code: `_SMALL`, `_MEDIUM`, `_BIG` for 8, 16, 32 bits, see [Descriptor limits](#descriptor-limits) |
| `SOFAB_FIXLEN_MAX`, `SOFAB_ARRAY_MAX` | macro only | 2,147,483,647; 65,535 where `size_t` has 16 bits | Longest string, blob or array the build reads and writes |
| `SOFAB_CPP_HAVE_HOSTED` | macro only | `__STDC_HOSTED__` | Whether the C++ wrapper offers `std::string`, `std::vector`, `sofab::OStream` and `std::function`. Off with `-ffreestanding` |

Additional functions, off by default:

| Switch | Set with | Effect |
| - | - | - |
| `SOFAB_ENABLE_STRICT_UTF8` | CMake option | Check strings: `SOFAB_RET_E_ARGUMENT` on encode, `SOFAB_RET_E_INVALID_MSG` on decode |
| `SOFAB_ENABLE_SKIP_COUNTER` | CMake option | Count fields skipped because of a different type, see `sofab_istream_skipped()` |

**The default build does not check strings.** It reads and writes strings that are not valid
UTF-8 and that other SofaBuffers libraries reject. Use a blob for bytes that are not text.

### Descriptor limits

The descriptor tables have fixed integer widths. Exceeding one of these limits is a compile
error that names the cause.

| Limit | `_SMALL` | `_MEDIUM` (default) | `_BIG` | Over it, the build fails with |
| - | -: | -: | -: | - |
| Field or element id | 255 | 65&nbsp;535 | 2&nbsp;147&nbsp;483&nbsp;647 | `field_exceeds_the_SOFAB_OBJECT_DESCR_PROFILE_id_offset_or_size_ceiling` |
| Bytes in one member (`offset`, `size`) | 255 | 65&nbsp;535 | 4&nbsp;294&nbsp;967&nbsp;295 | same |
| Fields of one message, struct or union | 255 | 255 | 255 | `an_object_may_not_declare_more_than_255_fields` |
| Prefix default image | 255&nbsp;B | 255&nbsp;B | 255&nbsp;B | `a_prefix_default_image_may_not_exceed_255_bytes` |
| Elements of a wrapper array | – | – | 65&nbsp;535 | `a_wrapper_array_may_not_declare_more_than_65535_slots` |
| Sequence nesting depth | 255 | 255 | 255 | rejected by `sofabgen` (`MAX_DEPTH`) |
| `sizeof(sofab_object_descr_field_t)`, 32-bit target | 5&nbsp;B | 8&nbsp;B | 16&nbsp;B | |
| `sizeof(sofab_object_descr_t)`, 32-bit target | 16&nbsp;B | 16&nbsp;B | 16&nbsp;B | |

What that means for a field in the schema:

| Schema field | `_SMALL` | `_MEDIUM` | `_BIG` |
| - | -: | -: | -: |
| `string`, `maxlen` | 254 | 65&nbsp;534 | 2&nbsp;147&nbsp;483&nbsp;647 |
| `blob`, `maxlen` | 255 | 65&nbsp;535 | 2&nbsp;147&nbsp;483&nbsp;647 |
| array of `u8` / `i8` / `boolean`, `count` | 255 | 65&nbsp;535 | 2&nbsp;147&nbsp;483&nbsp;647 |
| array of `u16` / `i16`, `count` | 127 | 32&nbsp;767 | 2&nbsp;147&nbsp;483&nbsp;647 |
| array of `u32` / `i32` / `fp32`, `count` | 63 | 16&nbsp;383 | 1&nbsp;073&nbsp;741&nbsp;823 |
| array of `u64` / `i64` / `fp64`, `count` | 31 | 8&nbsp;191 | 536&nbsp;870&nbsp;911 |
| array of `string`, `maxlen: 24`, `count` | 10 | 2&nbsp;621 | 65&nbsp;535 |
| array of `blob`, `maxlen: 1`, `count` (smallest element) | 127 | 32&nbsp;766 | 65&nbsp;535 |
| union options | 255 | 255 | 255 |

An array of strings, blobs, structs or arrays needs one table entry per element, and decoding
searches this table for each element.

### Sequence framing and the hold-back window

Open a nested message with `sofab_ostream_write_sequence_begin_lazy()`, or
`OStream::sequenceBeginLazy` in C++. The closer depends on the position in the schema, not on
the value:

| Position | Closer | A sequence without content |
|---|---|---|
| `struct` / `union` field, array field | `..._sequence_end()` | is not written |
| `struct`, `union` or array **inside** an array | `..._sequence_end_keep()` | is written as an empty frame |

This works for up to `SOFAB_LAZY_SEQ_DEPTH` nested sequences. `sofab_object_encode()` has no
such limit.

## Memory handling

| Buffer | Owner | Must stay valid |
|---|---|---|
| Output buffer | caller | until the message is read or flushed |
| Bytes handed to the flush callback | caller | until it returns |
| Input chunk | caller | during the `feed` call |
| Destination of a read | caller | until the decode is finished; **it must not move** |

- **Output buffer.** The library never allocates or grows it. Without a callback, a full
  buffer returns `SOFAB_RET_E_BUFFER_FULL`. A callback only ever receives memory inside the
  installed buffer.
- **`MIN_OUTPUT_BUFFER` is `1`** (`SOFAB_MIN_OUTPUT_BUFFER`). It applies to
  `buflen - offset` of a buffer installed with a callback. Without one there is no minimum.
- **A read only names the destination.** The bytes are written by this or a later `feed`, so a
  `std::string` must have its size before the read.
- **No wire value decides an allocation in the codec.** The C core never allocates, and there
  is no library-owned buffer for a field cut by a chunk boundary. In C++, only
  `OStream(buflen)` and destinations of type `std::string` or `std::vector` use the heap.
- **NaN** is always written as `0x7FC00000` (`float`) or `0x7FF8000000000000` (`double`). Its
  sign and payload are lost.

In C, every destination has a size, which is the limit. In C++, pass a limit for growable
destinations:

```cpp
void deserialize(sofab::IStreamImpl &is, sofab::id id, size_t size, size_t count) noexcept override
{
    // the schema declares a maxlen/count -> the plain read takes it, and its
    // violation is InvalidMessage (MESSAGE_SPEC §7.1). A receiver cap must not
    // reach a field the schema already bounds (§6.2.1).
    if (id == 1) is.readString(name, size, SCHEMA_MAXLEN);

    // the schema declares nothing -> the …Capped read takes the receiver cap,
    // and its breach is LimitExceeded: well-formed bytes this deployment
    // declines to hold.
    if (id == 2) is.readStringCapped(note, size, SOFAB_MAX_DYN_STRING_LEN);
    if (id == 3) is.readArrayCapped(vals, count, SOFAB_MAX_DYN_ARRAY_COUNT);

    // an inline destination publishes a capacity of its own, which is a ceiling
    // the sender cannot move, so it needs neither.
    if (id == 4) is.readString(tag, size);      // tag is a FixedString<N>
}
```

| Exceeded | Result |
| - | - |
| `maxlen` or `count` of the schema, passed to `readString`, `readBlob`, `readArray` | `InvalidMessage` |
| the configured limit, passed to `readStringCapped`, `readBlobCapped`, `readArrayCapped` | `LimitExceeded` |
| the size of the destination, or no limit given for a growable one | `InvalidArgument` |

A collector for an array of strings, blobs or messages has members for both:

```cpp
seq.cap = -1;                                                   // the schema declares no count ...
seq.dynCap     = sofab::DynCap{SOFAB_MAX_DYN_ARRAY_COUNT};      // ... so this bounds the element index
seq.dynElemMax = sofab::DynCap{SOFAB_MAX_DYN_STRING_LEN};       // and this the element length
```

## Build & test

```sh
cmake -S . -B build
cmake --build build --parallel $(nproc)
ctest --test-dir build --output-on-failure
```

The shared conformance vectors are in [`assets/test_vectors.json`](assets/test_vectors.json).
This repository is their source for all SofaBuffers libraries; the format is described in
[`assets/test_vectors_README.md`](assets/test_vectors_README.md), the generator is in
[`test/vectorgen`](test/vectorgen).

With features switched off, only the vectors that fit the build run:

```sh
cmake -S . -B build -DSOFAB_ENABLE_CPP=OFF -DSOFAB_DISABLE_INT64_SUPPORT=ON
cmake --build build --target sofab_vectortest   # the unit tests are max-only
./build/test/c/sofab_vectortest
```

### Useful CMake options

| Option | Default | Description |
| - | - | - |
| `SOFAB_BUILD_TESTS` | `ON`, `OFF` when embedded | Build the C/C++ test suites (off for a package build — it skips the Unity/Catch2 `FetchContent`) |
| `SOFAB_ENABLE_CPP` | `ON` | Build the C++ tests |
| `SOFAB_ENABLE_CPP_SMOKE` | `OFF` | Build the Catch2-free C++ wrapper smoke test (for reduced configs) |
| `SOFAB_ENABLE_BENCH` | `ON`, `OFF` when embedded | Build the benchmarks (`bench_c`/`bench_cpp`, `perf_c`/`perf_cpp`) |
| `SOFAB_WERROR` | `ON` when building the tests | Treat warnings in the library as errors; `OFF` for consumers, so a newer compiler cannot break their build |
| `SOFAB_ENABLE_COVERAGE` | `OFF` | Enable code coverage instrumentation (`-O0 -g --coverage`) |
| `SOFAB_ENABLE_FUZZ` | `OFF` | Enable fuzzing instrumentation (sanitizers) |
| `SOFAB_ENABLE_LTO` | `OFF` | Build with LTO and strict aliasing (`-O3 -flto -fstrict-aliasing`) |
| `SOFAB_ENABLE_DOXYGEN` | `OFF` | Build the `doc` target (API documentation) |
| `SOFAB_ENABLE_VECTORGEN` | `OFF` | Build the JSON test-vector generator (see `test/vectorgen`) |
| `SOFAB_INSTALL` | `ON` | Generate the install and CMake package-config rules (turn off when embedding via `add_subdirectory`) |

## Benchmarks

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel $(nproc)
cmake --build build --target run_bench            # throughput in MB/s, C and C++
cmake --build build --target run_perf             # CPU cycles per operation
cmake --build build --target run_bench_callgrind  # instructions per operation (needs valgrind)
```

Workloads and output format are the same for every SofaBuffers library ([BENCH_SPEC](https://github.com/sofa-buffers/documentation/blob/main/BENCH_SPEC.md)). The
instruction counts do not depend on the machine's speed; the other two do.
The `blob 1MB` rows mostly measure memory bandwidth. Compare them with each other only.

Results for all languages are in the [arena](https://github.com/sofa-buffers/arena).

### Footprint

Size of the C library (`.text`, compiled with `-Os`), measured by
[`tools/footprint.sh`](tools/footprint.sh). It has no static RAM: `.data` and `.bss` are 0.

| Architecture | Full | Full, strings checked | Minimal | Minimal, without object API |
| - | -: | -: | -: | -: |
| ARMv6-m | 3.7 KB | 3.9 KB | 1.1 KB | 0.7 KB |
| ARMv7-m+fp.dp | 3.6 KB | 3.8 KB | 1.1 KB | 0.7 KB |
| RV32IMC | 4.7 KB | 5.0 KB | 1.4 KB | 0.9 KB |
| atmega8 | 7.0 KB | 7.4 KB | 2.4 KB | 1.6 KB |

*Minimal* is without fixed-length fields, arrays, sequences and integer overflow checks, with
the `SMALL` descriptor profile. The AVR figures need `-mcall-prologues`, which the CMake build
sets; without it the full build is about 820 bytes larger.

#### What each switch is worth

Each row is the full build on ARMv6-m with one switch changed. Savings overlap, so they do not
add up.

| Switch | `.text` | delta |
| - | -: | -: |
| *(full, the baseline)* | 3786&nbsp;B | — |
| `SOFAB_DISABLE_OBJECT_API` | 2078&nbsp;B | **−1708&nbsp;B** |
| `SOFAB_DISABLE_SEQUENCE_SUPPORT` | 2766&nbsp;B | **−1020&nbsp;B** |
| `SOFAB_DISABLE_ARRAY_SUPPORT` | 2996&nbsp;B | −790&nbsp;B |
| `SOFAB_DISABLE_FIXLEN_SUPPORT` | 3012&nbsp;B | −774&nbsp;B |
| `SOFAB_DISABLE_OBJECT_SEQ_ARRAY_SUPPORT` | 3484&nbsp;B | −302&nbsp;B |
| `SOFAB_DISABLE_INT64_SUPPORT` | 3484&nbsp;B | −302&nbsp;B |
| `SOFAB_DISABLE_OBJECT_DEFAULTS` | 3572&nbsp;B | −214&nbsp;B |
| `SOFAB_DISABLE_LAZY_SEQ_SUPPORT` | 3614&nbsp;B | −172&nbsp;B |
| `SOFAB_DISABLE_FP64_SUPPORT` | 3706&nbsp;B | −80&nbsp;B |
| `SOFAB_DISABLE_OBJECT_SEQ_ARRAY_DEFAULTS` | 3712&nbsp;B | −74&nbsp;B |
| `SOFAB_DISABLE_INTEGER_OVERFLOW_CHECK` | 3730&nbsp;B | −56&nbsp;B |
| `SOFAB_OBJECT_DESCR_PROFILE=…_BIG` | 3790&nbsp;B | +4&nbsp;B |
| `SOFAB_OBJECT_DESCR_PROFILE=…_SMALL` | 3792&nbsp;B | +6&nbsp;B |
| `SOFAB_ENABLE_SKIP_COUNTER` | 3804&nbsp;B | +18&nbsp;B |
| `SOFAB_ENABLE_STRICT_UTF8` | 4044&nbsp;B | +258&nbsp;B |

#### The C++ wrapper on bare metal

The wrapper adds nothing to the library; its code is generated in each of your source files.
For one message with seven numbers and a string, on ARMv6-m
([`tools/footprint-tu.sh`](tools/footprint-tu.sh)):

| Consumer translation unit | `.text` | over the C API |
| - | -: | -: |
| C API directly | 440&nbsp;B | — |
| C++ wrapper, freestanding | 962&nbsp;B | +522&nbsp;B |
| C++ wrapper, hosted | 1180&nbsp;B | +740&nbsp;B |
| C++ wrapper, hosted, RTTI on | 1447&nbsp;B | +1007&nbsp;B |

The GCC packages for AVR and RISC-V come without C++ headers, so the wrapper cannot be used
there.

### Choosing between the two C/C++ corelibs

Both have the same wire format and nearly the same C++ API.

| | `corelib-c-cpp` (this library) | [`corelib-cpp`](https://github.com/sofa-buffers/corelib-cpp) |
| - | - | - |
| Use it for | microcontrollers, and C | servers and desktops |
| Implementation | C99 core with a C++20 wrapper | C++20, header-only |
| Built for | small code and little RAM | speed |
| Wire format | parts can be switched off | always complete |
| Destination of a read | must not move until the decode is finished; give a `std::string` its size first | filled during the `feed` call; `std::string` is resized |
| Strings checked | off by default | on by default |

#### What the speed difference actually is

Instructions per operation, compiled with `-O3`; lower is better:

| Workload | C (this library) | C++ wrapper (this library) | corelib-cpp |
|---|--:|--:|--:|
| encode: u64 array (1000) | 126,002 | 126,031 | **35,033** |
| encode: typical message | 1,053 | 1,131 | **203** |
| encode: blob 1MB one-shot | 10,000,185 | 10,000,214 | **1,000,065** |
| encode: blob 1MB streaming | 10,004,842 | 10,009,813 | **115,646** |
| encode: composite | 17,546 | 17,883 | **11,361** |
| decode: u64 array (1000) | 253,506 | 253,510 | **41,863** |
| decode: typical message | 2,167 | 2,169 | **1,409** |
| decode: blob 1MB | 17,011,315 | 17,011,322 | **313,682** |
| decode: composite | 26,532 | 30,900 | **25,391** |
| decode: composite skip-all | 20,763 | 20,766 | **13,251** |
