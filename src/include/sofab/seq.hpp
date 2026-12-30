/*!
 * @file seq.hpp
 * @brief SofaBuffers C++ - wrapper-array collectors for object and row elements.
 *
 * This is the **static-helper layer** of the C++ API: code whose shape is the
 * same for every schema, so it is written once here instead of being emitted
 * into every generated header. Nothing here knows a schema. A `count`, a
 * capacity or an element width arrives as a template argument or a member, i.e.
 * as an ordinary runtime value — exactly the way @ref sofab::StringSeq already
 * takes its `cap` and `elemMax`.
 *
 * What lives here is the collector for the element kinds the four
 * string/blob collectors in `sofab.hpp` do not cover: a struct/union element,
 * a row of native scalars (a matrix), and a row the stream cannot read on its
 * own — one that is itself a wrapper sequence, or an enum/boolean row that binds
 * through a view — whose read the caller hands in (@ref sofab::FixedRowSeq /
 * @ref sofab::RowSeq). Their placement rule is the shared one — MESSAGE_SPEC
 * §5.1 makes an element's child id its array index — and it is the rule an
 * appending collector gets wrong, so it is spelled out once, on
 * @ref sofab::FixedMessageSeq, and referred to from the others.
 *
 * Include `sofab/sofab.hpp`; it pulls this in. Including this header alone
 * works too and means the same thing.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef SOFAB_SEQ_HPP
#define SOFAB_SEQ_HPP

/**
 * @defgroup cpp_api C++ API
 * @{
 */

/* includes *******************************************************************/
#include "sofab/sofab.hpp"

#include <cstddef>
#include <new>
#include <type_traits>

/* types **********************************************************************/
namespace sofab
{
    /*!
     * @brief Wire type an element of type @p Elem arrives with, or -1 for none.
     *
     * MESSAGE_SPEC §7.3 bounds an element by the wire type its @b declared type
     * implies, and the collectors below must apply that check before they touch
     * the destination — one step earlier than @ref IStreamImpl::read or
     * @ref IStreamImpl::readArray would settle it for themselves. The two must
     * not be able to disagree, so the choice made here mirrors readArray's
     * exactly: a struct/union element is a nested sequence, and a native-scalar
     * row is the array wire type its element kind selects.
     *
     * -1 means the element type implies no single wire type; the check is then
     * left to the read, which still refuses to bind a contradicting field.
     *
     * @tparam Elem  Element type (an @ref IStreamMessage, or a row container).
     */
    template <typename Elem>
    inline constexpr int seq_elem_wire_v =
        [] () constexpr -> int
        {
            if constexpr (std::is_base_of_v<IStreamMessage, Elem>)
            {
                return static_cast<int>(Wire::SequenceStart);
            }
            else if constexpr (requires { typename Elem::value_type; })
            {
                using RowElem = typename Elem::value_type;
                if constexpr (std::is_same_v<RowElem, float> || std::is_same_v<RowElem, double>)
                {
                    return static_cast<int>(Wire::ArrayFixlen);
                }
                else if constexpr (std::is_integral_v<RowElem>)
                {
                    return static_cast<int>(
                        std::is_signed_v<RowElem> ? Wire::ArraySigned : Wire::ArrayUnsigned);
                }
                else
                {
                    return -1;
                }
            }
            else
            {
                return -1;
            }
        }();

    /*!
     * @brief Fixlen sub-type an element of type @p Elem arrives with, or -1.
     *
     * The companion to @ref seq_elem_wire_v for the one wire type that is not
     * self-describing: @c fp32 and @c fp64 rows share @ref Wire::ArrayFixlen, so
     * §7.3 only separates them at the sub-type. -1 wherever the wire type already
     * settles the element kind.
     *
     * @tparam Elem  Element type (an @ref IStreamMessage, or a row container).
     */
    template <typename Elem>
    inline constexpr int seq_elem_fix_v =
        [] () constexpr -> int
        {
            if constexpr (!std::is_base_of_v<IStreamMessage, Elem>
                          && requires { typename Elem::value_type; })
            {
                using RowElem = typename Elem::value_type;
                if constexpr (std::is_same_v<RowElem, float>)
                {
                    return static_cast<int>(Fix::Fp32);
                }
                else if constexpr (std::is_same_v<RowElem, double>)
                {
                    return static_cast<int>(Fix::Fp64);
                }
                else
                {
                    return -1;
                }
            }
            else
            {
                return -1;
            }
        }();

    /*!
     * @brief Room for one collector, for the array a message is reading.
     *
     * @ref IStreamImpl::readSequence keeps a pointer to its collector, and the
     * decoder uses it until the array ends, possibly several @c feed calls
     * later. A local variable is gone by then, and a @c static one is shared by
     * every decoder of the program, so two of them running at the same time
     * overwrite each other. The collector therefore belongs to the message that
     * is being read:
     *
     * ```cpp
     * struct Names : sofab::Message {
     *     using List = sofab::InlineVector<sofab::FixedString<16>, 3>;
     *     List names;
     *
     *     void deserialize(sofab::IStreamImpl &is, sofab::id id, size_t, size_t) noexcept override {
     *         if (id == 1) is.readSequence(state.use<sofab::FixedStringSeq<List>>(), names);
     *     }
     *
     * private:
     *     sofab::SeqState<sofab::FixedStringSeq<List>> state;
     * };
     * ```
     *
     * One is enough for all arrays of a message, because its fields arrive one
     * after the other: name the collector of each array, and the room is that of
     * the largest. An array of arrays needs one more per level, which goes into
     * the row read (@ref RowState).
     *
     * It holds nothing between two arrays, so a copy of the message copies
     * nothing of it.
     *
     * @tparam Collectors The collectors @ref use may be asked for.
     */
    template <typename... Collectors>
    class SeqState
    {
        static_assert(sizeof...(Collectors) > 0, "SeqState needs at least one collector type");

        struct Largest
        {
            static constexpr size_t size() noexcept
            {
                size_t n = 0;
                ((n = sizeof(Collectors) > n ? sizeof(Collectors) : n), ...);
                return n;
            }
        };

        alignas(Collectors...) std::byte room_[Largest::size()];

    public:
        /* Written out so that copying a message does not copy the room. */
        SeqState() noexcept {}
        SeqState(const SeqState &) noexcept {}
        SeqState &operator=(const SeqState &) noexcept { return *this; }

        /*!
         * @brief A fresh collector of type @p C, in place of the previous one.
         *
         * Call it where the array's field is read. The reference is valid until
         * the next call.
         *
         * @tparam C The collector: one of @p Collectors, or a type that needs no
         *           more room than they do.
         */
        template <typename C>
        [[nodiscard]] C &use() noexcept
        {
            static_assert(sizeof(C) <= sizeof(room_) && alignof(C) <= alignof(SeqState),
                "this collector is not among the ones the SeqState has room for");
            static_assert(std::is_trivially_destructible_v<C>,
                "a collector is replaced without being destroyed");
            return *::new (static_cast<void *>(room_)) C;
        }
    };

    /*!
     * @brief Base of a row read (the @c Reader of @ref FixedRowSeq and
     *        @ref RowSeq) whose row needs a collector of its own.
     *
     * The row read lives in the collector of the outer array, and with it the
     * @ref SeqState for the inner one, one level per nesting:
     *
     * ```cpp
     * struct ReadRow : sofab::RowState<sofab::FixedStringSeq<Row>> {
     *     static constexpr sofab::Wire wire() noexcept { return sofab::Wire::SequenceStart; }
     *     void operator()(sofab::IStreamImpl &is, Row &row, size_t) noexcept {
     *         is.readSequence(state.use<sofab::FixedStringSeq<Row>>(), row);
     *     }
     * };
     * ```
     *
     * The type also stands in for the row read where only the size counts, that
     * is in the collector list of the outer @ref SeqState:
     * `FixedRowSeq<Rows, RowState<FixedStringSeq<Row>>>` is as large as
     * `FixedRowSeq<Rows, ReadRow>`. A row read without a collector of its own is
     * represented by `RowState<>`. For that use only it has the two members a
     * reader must have; both are hidden by those of the derived type.
     *
     * @tparam Collectors The collectors the row read uses, or none.
     */
    template <typename... Collectors>
    struct RowState
    {
        SeqState<Collectors...> state; //!< Room for the inner array's collector.

        /*! @cond */
        static constexpr Wire wire() noexcept { return Wire::SequenceStart; }
        template <typename Row>
        void operator()(IStreamImpl &, Row &, size_t) noexcept {}
        /*! @endcond */
    };

    /*! @brief Stands in for a row read that needs no collector. */
    template <>
    struct RowState<>
    {
        /*! @cond */
        static constexpr Wire wire() noexcept { return Wire::SequenceStart; }
        template <typename Row>
        void operator()(IStreamImpl &, Row &, size_t) noexcept {}
        /*! @endcond */
    };

    /*!
     * @brief Collects a struct/union or nested-array wrapper sequence into
     *        inline storage.
     *
     * The object counterpart of @ref FixedStringSeq: same placement rule, same
     * bound, filling elements that are messages (a struct or union) or rows of
     * native scalars (a matrix) rather than @ref FixedString slots. Bind it the
     * way its four siblings are bound, through
     * @ref IStreamImpl::readSequence.
     *
     * **An element is placed at its index id, never appended.** MESSAGE_SPEC
     * §5.1 makes the element's child id the array index, and the ids may have
     * gaps: an @b interior element equal to the element default is left off the
     * wire by a conformant encoder (§2), so the container is grown with default
     * elements up to the id and the value stored there. Appending instead would
     * silently @b shorten the array by every gap — elements at id 0 and id 2 are
     * the 3-element array `[a, default, c]`, not `[a, c]` — and would turn a
     * reopened element id into a second element instead of continuing the first
     * (§7.4). The array's last element is always on the wire, so the decoded
     * length (highest present id + 1) is exact; the schema `count` is a
     * @b capacity and never adds an element the wire did not carry.
     *
     * An index at or past the fixed capacity N is a schema-bound violation
     * (§5.1/§7) and is rejected with @ref IStreamImpl::invalidate, @b before the
     * fill loop. That also bounds an over-index amplification: @ref InlineVector
     * reuses its last slot once full, so an unguarded fill loop would spin
     * forever on such an index (issue #126), and no announced index can make the
     * receiver reserve anything.
     *
     * An element whose wire type contradicts the declared one is skipped exactly
     * like an unknown id (§7.3), which means it must leave the container
     * untouched — so that decision, too, comes before the fill.
     *
     * Inline storage never reallocates, so an element bound earlier stays
     * address-stable while later slots grow, which the deferred C decoder relies
     * on.
     *
     * @tparam Container Inline vector of messages, or of rows.
     */
    template <typename Container>
    struct FixedMessageSeq : IStreamMessage
    {
        /*! @brief Element type: an @ref IStreamMessage, or a row container. */
        using Elem = typename Container::value_type;

        /*! @brief Declared element wire type, or -1 (@ref seq_elem_wire_v). */
        static constexpr int elemWire = seq_elem_wire_v<Elem>;
        /*! @brief Declared element fixlen sub-type, or -1 (@ref seq_elem_fix_v). */
        static constexpr int elemFix = seq_elem_fix_v<Elem>;

        static_assert(fixed_capacity_v<Container> >= 0,
            "FixedMessageSeq needs a heap-free container: its capacity IS the "
            "schema bound this collector applies. Use sofab::MessageSeq, with an "
            "explicit cap, for a growable one.");

        Container *out = nullptr;  //!< Destination, bound by @ref IStreamImpl::readSequence.

        void deserialize(IStreamImpl &is, sofab_id_t id, size_t, size_t count) noexcept override
        {
            /* §7.3 first: an element whose wire type contradicts the declared one
             * is not this array's element at all. It is skipped like an unknown
             * id, which means the destination must be left exactly as it was --
             * so this comes before the fill below, and an id that is not an index
             * cannot breach the index bound either. */
            if constexpr (elemWire >= 0)
            {
                if (static_cast<int>(is.wire()) != elemWire) return;
            }
            if constexpr (elemFix >= 0)
            {
                if (static_cast<int>(is.fixType()) != elemFix) return;
            }
            if (static_cast<size_t>(id) >= static_cast<size_t>(fixed_capacity_v<Container>))
            {
                is.invalidate();
                return;
            }
            while (out->size() <= static_cast<size_t>(id)) (void)out->emplace_back();
            Elem &elem = (*out)[static_cast<size_t>(id)];
            if constexpr (std::is_base_of_v<IStreamMessage, Elem>)
            {
                is.read(elem); /* the element's own sub-sequence */
            }
            else
            {
                /* A native-scalar row goes through readArray rather than a bare
                 * resize() + read(): readArray owns the row's tag check, sizes the
                 * row from the wire count and refuses a count the row cannot hold
                 * instead of truncating into it (§7.1). A heap-free row's capacity
                 * IS the schema `count` it was generated for, so it is passed as
                 * the bound: a count past it is INVALID (§7.1), where leaving the
                 * bound out would report the same row as a too-short destination
                 * (InvalidArgument, §6.6.3). */
                is.readArray(elem, count, fixed_capacity_v<Elem>);
            }
        }
    };

    /*!
     * @brief Collects a struct/union or nested-array wrapper sequence into a
     *        growable container.
     *
     * The heap counterpart of @ref FixedMessageSeq, for the `allow_dynamic`
     * storage mode, and the object counterpart of @ref StringSeq: the schema's
     * `count` still binds, it just is not the container's capacity any more, so
     * it is carried in @ref cap. Placement, gap fill and the §7.3 skip are
     * @ref FixedMessageSeq's, unchanged and documented there; only the bound
     * moves. Named to match `sofab::MessageSeq` in corelib-cpp so both C++
     * outputs read alike — the generator emits one call site for the two.
     *
     * A growable row is bounded by the wire count alone: unlike an inline row it
     * publishes no capacity, and the schema `count` of the inner array is not
     * something the outer collector is told.
     *
     * Growing the container may reallocate it, which the deferred decoder would
     * not survive if it moved a destination already bound. It cannot: an element
     * is placed only when its own child field opens, i.e. once the element before
     * it has closed and every target inside it has been filled. That is the same
     * reasoning @c read(std::vector<std::string>&) relies on; @ref
     * FixedMessageSeq does not need it at all, since inline storage never moves.
     *
     * @tparam Container Growable container of messages, or of rows.
     */
    template <typename Container>
    struct MessageSeq : IStreamMessage
    {
        /*! @brief Element type: an @ref IStreamMessage, or a row container. */
        using Elem = typename Container::value_type;

        /*! @brief Declared element wire type, or -1 (@ref seq_elem_wire_v). */
        static constexpr int elemWire = seq_elem_wire_v<Elem>;
        /*! @brief Declared element fixlen sub-type, or -1 (@ref seq_elem_fix_v). */
        static constexpr int elemFix = seq_elem_fix_v<Elem>;

        Container *out = nullptr;  //!< Destination, bound by @ref IStreamImpl::readSequence.
        long cap = -1;             //!< Schema `count` N, or -1 when the schema declares none.
        DynCap dynCap{};           //!< §6.2.1 receiver cap on the index; required where @ref cap is -1.
        long elemCount = -1;       //!< A ROW element's own schema `count`, or -1. Ignored for message elements.
        DynCap dynElemCount{};     //!< §6.2.1 receiver cap on a row's element count; required where @ref elemCount is -1.

        void deserialize(IStreamImpl &is, sofab_id_t id, size_t, size_t count) noexcept override
        {
            if constexpr (elemWire >= 0)
            {
                if (static_cast<int>(is.wire()) != elemWire) return; /* §7.3 */
            }
            if constexpr (elemFix >= 0)
            {
                if (static_cast<int>(is.fixType()) != elemFix) return; /* §7.3 */
            }
            /* §5.1/§7, decided from the id alone and before the container grows --
             * which is what keeps an announced index near 2^31 from becoming an
             * allocation. A wrapper array's length is highest present id + 1
             * (MESSAGE_SPEC §5.1), so that is what the bound is applied to. Where
             * the schema declares no `count`, dynCap does (§6.2.1) -- there is no
             * capacity here to refuse with, exactly as in @ref StringSeq. */
            if (seqRefuse(is, static_cast<size_t>(id) + 1, cap, dynCap))
            {
                return;
            }
            while (out->size() <= static_cast<size_t>(id)) (void)out->emplace_back();
            Elem &elem = (*out)[static_cast<size_t>(id)];
            if constexpr (std::is_base_of_v<IStreamMessage, Elem>)
            {
                is.read(elem);
            }
            else
            {
                /* A growable row publishes no capacity of its own, so the ceiling
                 * has to be stated here -- @ref elemCount for the row's schema
                 * `count`, @ref dynElemCount for the §6.2.1 receiver cap where the
                 * schema declares none. An inline row needs neither: its capacity
                 * IS a ceiling the sender cannot move.
                 *
                 * Neither stated, on a growable row, is not "unlimited": the read
                 * refuses it as Error::InvalidArgument rather than sizing the row
                 * from a count the SENDER chose. */
                if (elemCount >= 0)
                {
                    is.readArray(elem, count, elemCount);
                }
                else if (dynElemCount.stated())
                {
                    is.readArrayCapped(elem, count, dynElemCount.value());
                }
                else
                {
                    is.readArray(elem, count);
                }
            }
        }
    };

    /*!
     * @brief Collects a wrapper sequence of rows the stream cannot read on its
     *        own, into inline storage.
     *
     * @ref FixedMessageSeq reads a struct/union element or a row of native
     * scalars itself. A row that is itself a wrapper sequence
     * (`array<array<string>>`, `array<array<struct>>`, deeper) is neither, and an
     * `enum` or `boolean` row has to bind through a view of its elements. For
     * those the row read is the caller's: @p Reader. It is the only part of a row
     * collector that differs between schemas; the rest is
     * @ref FixedMessageSeq's rule, unchanged and in the same order — the §7.3
     * skip first, then the index bound against the inline capacity, then the
     * placement at the index id (see @ref FixedMessageSeq for why each comes
     * where it does).
     *
     * @tparam Container Inline vector of rows.
     * @tparam Reader    The row read, one level down. A default-constructible
     *                   type with
     *                   - `static constexpr Wire wire()`, the wire type a row of
     *                     this schema arrives with — @ref Wire::SequenceStart for
     *                     a row that is a wrapper sequence, the array wire type of
     *                     the backing integer for an enum or boolean row; and
     *                   - `void operator()(IStreamImpl &, Elem &, size_t count)`,
     *                     binding the row that was placed; @p count is the
     *                     element count the stream announced for it, as
     *                     @ref IStreamImpl::readArray takes it. A row that is
     *                     read through a collector derives from @ref RowState.
     *
     *                   `wire()` is a function rather than a constant because a
     *                   local class — which is where generated code declares the
     *                   reader, next to the field it reads — may not have static
     *                   data members.
     */
    template <typename Container, typename Reader>
    struct FixedRowSeq : IStreamMessage
    {
        /*! @brief Row type: the container's element. */
        using Elem = typename Container::value_type;

        /*! @brief Declared row wire type (§7.3), from @p Reader. */
        static constexpr int elemWire = static_cast<int>(Reader::wire());

        static_assert(fixed_capacity_v<Container> >= 0,
            "FixedRowSeq needs a heap-free container: its capacity IS the "
            "schema bound this collector applies. Use sofab::RowSeq, with an "
            "explicit cap, for a growable one.");

        Container *out = nullptr;            //!< Destination, bound by @ref IStreamImpl::readSequence.
        [[no_unique_address]] Reader readRow{}; //!< The row read.

        void deserialize(IStreamImpl &is, sofab_id_t id, size_t, size_t count) noexcept override
        {
            if (static_cast<int>(is.wire()) != elemWire) return; /* §7.3 */
            if (static_cast<size_t>(id) >= static_cast<size_t>(fixed_capacity_v<Container>))
            {
                is.invalidate(); /* §5.1/§7 */
                return;
            }
            while (out->size() <= static_cast<size_t>(id)) (void)out->emplace_back();
            readRow(is, (*out)[static_cast<size_t>(id)], count);
        }
    };

    /*!
     * @brief The index bounds of a @ref RowSeq whose schema `count` is not a
     *        template argument: the schema `count` and the §6.2.1 receiver cap,
     *        as runtime members, exactly as @ref MessageSeq carries them.
     */
    template <long Count>
    struct RowSeqBounds
    {
        // A count given as a template argument needs no storage.
    };

    /*! @copydoc RowSeqBounds */
    template <>
    struct RowSeqBounds<-1>
    {
        long cap = -1;     //!< Schema `count` N, or -1 when the schema declares none.
        DynCap dynCap{};   //!< §6.2.1 receiver cap on the index; required where @ref cap is -1.
    };

    /*!
     * @brief Collects a wrapper sequence of rows the stream cannot read on its
     *        own, into a growable container.
     *
     * The heap counterpart of @ref FixedRowSeq, as @ref MessageSeq is of
     * @ref FixedMessageSeq. Named to match `sofab::RowSeq` in corelib-cpp. The
     * schema `count` arrives one of two ways:
     *
     * - as the template argument @p Count — the bound is then a constant, the
     *   collector stores no bound at all and a row at or past it is
     *   @ref Error::InvalidMessage. This is the generated layer's form: the
     *   footprint profile requires a `count` on every array level, so a receiver
     *   cap could never apply, and neither its storage nor its branch is paid for;
     * - or, with @p Count left at -1, as the runtime member `cap`, with the
     *   §6.2.1 receiver cap `dynCap` beside it for a schema-unbounded array —
     *   applied by @ref seqRefuse exactly as @ref MessageSeq applies them.
     *
     * A row is placed only once its own field opens, i.e. once every target in
     * the row before it has been filled, so growing the container cannot move a
     * destination the deferred decoder still has bound (see @ref MessageSeq).
     *
     * @tparam Container Growable container of rows.
     * @tparam Reader    The row read, as for @ref FixedRowSeq.
     * @tparam Count     Schema `count` N, or -1 to take the bounds as members.
     */
    template <typename Container, typename Reader, long Count = -1>
    struct RowSeq : IStreamMessage, RowSeqBounds<Count>
    {
        static_assert(Count >= -1, "Count is a schema count, or -1 for runtime bounds");

        /*! @brief Row type: the container's element. */
        using Elem = typename Container::value_type;

        /*! @brief Declared row wire type (§7.3), from @p Reader. */
        static constexpr int elemWire = static_cast<int>(Reader::wire());

        Container *out = nullptr;               //!< Destination, bound by @ref IStreamImpl::readSequence.
        [[no_unique_address]] Reader readRow{}; //!< The row read.

        void deserialize(IStreamImpl &is, sofab_id_t id, size_t, size_t count) noexcept override
        {
            if (static_cast<int>(is.wire()) != elemWire) return; /* §7.3 */
            if constexpr (Count >= 0)
            {
                if (static_cast<size_t>(id) >= static_cast<size_t>(Count))
                {
                    is.invalidate(); /* §5.1/§7 */
                    return;
                }
            }
            else if (seqRefuse(is, static_cast<size_t>(id) + 1, this->cap, this->dynCap))
            {
                return;
            }
            while (out->size() <= static_cast<size_t>(id)) (void)out->emplace_back();
            readRow(is, (*out)[static_cast<size_t>(id)], count);
        }
    };
};

/** @} */ // end of defgroup

#endif // SOFAB_SEQ_HPP
