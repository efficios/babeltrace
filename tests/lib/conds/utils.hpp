/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2020 Philippe Proulx <pproulx@efficios.com>
 */

#ifndef BABELTRACE_TESTS_LIB_CONDS_UTILS_HPP
#define BABELTRACE_TESTS_LIB_CONDS_UTILS_HPP

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <babeltrace2/babeltrace.h>

#include "common/assert.h"
#include "cpp-common/bt2/message-array.hpp"
#include "cpp-common/bt2/mip.hpp"
#include "cpp-common/bt2/self-message-iterator.hpp"
#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/bt2c/std-int.hpp"
#include "cpp-common/bt2s/span.hpp"
#include "cpp-common/vendor/fmt/core.h"

#include "../utils/fc.hpp"
#include "../utils/mip-version-range.hpp"
#include "../utils/run-in.hpp"

/*
 * Abstract condition trigger class.
 *
 * A derived class must provide operator()() which triggers a condition
 * of which the specific type (precondition or postcondition) and ID are
 * provided at construction time.
 */
class CondTrigger
{
public:
    using UP = std::unique_ptr<CondTrigger>;

    /*
     * Condition type.
     */
    enum class Type
    {
        Pre,
        Post,
    };

protected:
    /*
     * Builds a condition trigger having the type `type`, the condition
     * ID `condId` (_without_ any `pre:` or `post:` prefix), and the
     * optional name suffix `nameSuffix`.
     *
     * The concatenation of `condId` and, if it's set, `:` and
     * `*nameSuffix`, forms the name of the condition trigger. Get the
     * name of the created condition trigger with name().
     */
    explicit CondTrigger(Type type, const std::string& condId,
                         const std::string_view nameSuffix) noexcept;

public:
    virtual ~CondTrigger() = default;
    virtual void operator()() noexcept = 0;

    Type type() const noexcept
    {
        return _mType;
    }

    /*
     * Condition ID, including any `pre:` or `post:` prefix.
     */
    const std::string& condId() const noexcept
    {
        return _mCondId;
    }

    const std::string& name() const noexcept
    {
        return _mName;
    }

private:
    Type _mType;
    std::string _mCondId;
    std::string _mName;
};

/*
 * Simple condition trigger.
 *
 * Implements a condition trigger where a function provided at
 * construction time triggers a condition.
 */
class SimpleCondTrigger : public CondTrigger
{
public:
    explicit SimpleCondTrigger(std::function<void()> func, Type type, const std::string& condId,
                               const std::string_view nameSuffix = {});

    void operator()() noexcept override
    {
        _mFunc();
    }

private:
    std::function<void()> _mFunc;
};

/*
 * Creates a simple condition trigger, calling `func`.
 */
template <typename FuncT>
CondTrigger::UP makeSimpleTrigger(FuncT&& func, const CondTrigger::Type type,
                                  const std::string& condId, const std::string_view nameSuffix = {})
{
    return std::make_unique<SimpleCondTrigger>(std::forward<FuncT>(func), type, condId, nameSuffix);
}

/*
 * Run-in condition trigger.
 *
 * Implements a condition trigger of which the triggering function
 * happens in a graph or component class query context using the
 * runIn() API.
 */
template <typename RunInT>
class RunInCondTrigger : public CondTrigger
{
public:
    explicit RunInCondTrigger(RunInT runIn, const Type type, const std::string& condId,
                              const std::uint64_t graphMipVersion,
                              const std::string_view nameSuffix = {})
        : CondTrigger {type, condId, nameSuffix},
          _mRunIn {std::move(runIn)},
          _mGraphMipVersion {graphMipVersion}
    {
    }

    void operator()() noexcept override
    {
        runIn(_mRunIn, _mGraphMipVersion);
    }

private:
    RunInT _mRunIn;
    std::uint64_t _mGraphMipVersion;
};

using OnCompInitFunc = std::function<void(bt2::SelfComponent)>;

/*
 * A "run in" class that delegates the execution to stored callables.
 *
 * Use the makeRunInCompInitTrigger*() helpers below.
 */
class RunInCompInitDelegator final : public RunIn
{
public:
    static RunInCompInitDelegator makeOnCompInit(OnCompInitFunc func)
    {
        return RunInCompInitDelegator {std::move(func)};
    }

    void onCompInit(const bt2::SelfComponent self) override
    {
        _mOnCompInitFunc(self);
    }

private:
    explicit RunInCompInitDelegator(OnCompInitFunc onCompInitFunc)
        : _mOnCompInitFunc {std::move(onCompInitFunc)}
    {
    }

    OnCompInitFunc _mOnCompInitFunc;
};

/*
 * Creates a condition trigger, calling `func` in a component
 * initialization context.
 */
inline CondTrigger::UP makeRunInCompInitTrigger(OnCompInitFunc func, const CondTrigger::Type type,
                                                const std::string& condId,
                                                const std::uint64_t graphMipVersion,
                                                const std::string_view nameSuffix = {})
{
    return std::make_unique<RunInCondTrigger<RunInCompInitDelegator>>(
        RunInCompInitDelegator::makeOnCompInit(std::move(func)), type, condId, graphMipVersion,
        nameSuffix);
}

/*
 * Appends a "trigger" cause to the error of the current thread, then
 * calls `func`.
 *
 * Use this within a condition trigger to make the next API call fail
 * its `no-error` precondition: the precondition is tripped because the
 * current thread already has an error when the call is evaluated.
 */
template <typename FuncT>
void withCurrentThreadError(FuncT&& func) noexcept
{
    BT_CURRENT_THREAD_ERROR_APPEND_CAUSE_FROM_UNKNOWN("cond-trigger", "Trigger error.");
    func();
}

/*
 * List of condition triggers.
 */
using CondTriggers = std::vector<CondTrigger::UP>;

/*
 * Appends a simple precondition trigger which calls `func`
 * to `triggers`.
 *
 * Equivalent to calling makeSimpleTrigger() with
 * `CondTrigger::Type::Pre` and pushing the result, but avoids the
 * surrounding boilerplate at call sites.
 */
template <typename FuncT>
void addPreTrigger(CondTriggers& triggers, FuncT&& func, const std::string& condId,
                   const std::string_view nameSuffix = {})
{
    triggers.emplace_back(
        makeSimpleTrigger(std::forward<FuncT>(func), CondTrigger::Type::Pre, condId, nameSuffix));
}

/*
 * Appends a simple precondition trigger which appends an error cause to
 * the error of the current thread and then calls `tripFunc`, tripping
 * the `no-error` precondition of the target API.
 *
 * Use this instead of writing `withCurrentThreadError()` inside the
 * callable yourself.
 */
template <typename FuncT>
void addPreNoErrorTrigger(CondTriggers& triggers, FuncT tripFunc, const std::string& condId,
                          const std::string_view nameSuffix = {})
{
    addPreTrigger(
        triggers,
        [call = std::move(tripFunc)]() noexcept {
            withCurrentThreadError(call);
        },
        condId, nameSuffix);
}

/*
 * A "run in" class that delegates to a stored function executed once in
 * onMsgIterInit() context.
 *
 * Use makeRunInMsgIterInitTrigger() below.
 */
class RunInMsgIterInitDelegator final : public RunIn
{
public:
    using Func = std::function<void(bt2::SelfMessageIterator)>;

    static RunInMsgIterInitDelegator make(Func func)
    {
        return RunInMsgIterInitDelegator {std::move(func)};
    }

    void onMsgIterInit(const bt2::SelfMessageIterator self) override
    {
        BT_ASSERT(!_mBeenThere);
        _mBeenThere = true;
        _mFunc(self);
    }

private:
    explicit RunInMsgIterInitDelegator(Func func)
        : _mFunc {std::move(func)}
    {
    }

    Func _mFunc;
    bool _mBeenThere = false;
};

/*
 * A "run in" class that delegates to a stored function executed once in
 * onMsgIterNext() context.
 *
 * Use makeRunInMsgIterNextTrigger() below.
 */
class RunInMsgIterNextDelegator final : public RunIn
{
public:
    using Func = std::function<void(bt2::SelfMessageIterator, bt2::ConstMessageArray&)>;

    static RunInMsgIterNextDelegator make(Func func)
    {
        return RunInMsgIterNextDelegator {std::move(func)};
    }

    void onMsgIterNext(const bt2::SelfMessageIterator self, bt2::ConstMessageArray& msgs) override
    {
        BT_ASSERT(!_mBeenThere);
        _mBeenThere = true;
        _mFunc(self, msgs);
    }

private:
    explicit RunInMsgIterNextDelegator(Func func)
        : _mFunc {std::move(func)}
    {
    }

    Func _mFunc;
    bool _mBeenThere = false;
};

/*
 * Creates a condition trigger which runs `func` once when the message
 * iterator of the underlying graph is initialized.
 */
inline CondTrigger::UP makeRunInMsgIterInitTrigger(RunInMsgIterInitDelegator::Func func,
                                                   const CondTrigger::Type type,
                                                   const std::string& condId,
                                                   const std::uint64_t graphMipVersion,
                                                   const std::string_view nameSuffix = {})
{
    return std::make_unique<RunInCondTrigger<RunInMsgIterInitDelegator>>(
        RunInMsgIterInitDelegator::make(std::move(func)), type, condId, graphMipVersion,
        nameSuffix);
}

/*
 * Creates a condition trigger which runs `func` once during a "next"
 * call on the message iterator of the underlying graph.
 */
inline CondTrigger::UP makeRunInMsgIterNextTrigger(RunInMsgIterNextDelegator::Func func,
                                                   const CondTrigger::Type type,
                                                   const std::string& condId,
                                                   const std::uint64_t graphMipVersion,
                                                   const std::string_view nameSuffix = {})
{
    return std::make_unique<RunInCondTrigger<RunInMsgIterNextDelegator>>(
        RunInMsgIterNextDelegator::make(std::move(func)), type, condId, graphMipVersion,
        nameSuffix);
}

/*
 * Returns the trigger name suffix for the MIP version `mipVersion`:
 * `mipN` where `N` is `mipVersion`, followed with `-` and
 * `extraNameSuffix` if not empty.
 */
inline std::string mipVersionNameSuffix(const std::uint64_t mipVersion,
                                        const std::string_view extraNameSuffix = {})
{
    if (extraNameSuffix.empty()) {
        return fmt::format("mip{}", mipVersion);
    }

    return fmt::format("mip{}-{}", mipVersion, extraNameSuffix);
}

/*
 * Adds, for each MIP version of `mipVersions`, a precondition trigger
 * which calls `func` in a component initialization context.
 *
 * The condition ID of each trigger is `condId` and the name suffix is
 * `mipVersionNameSuffix(N, extraNameSuffix)` where `N` is the MIP
 * version, ensuring a unique trigger name per MIP version.
 */
inline void addRunInCompInitTrigger(CondTriggers& triggers, const OnCompInitFunc& func,
                                    const std::string& condId,
                                    const MipVersionRange mipVersions = allMipVersions,
                                    const std::string_view extraNameSuffix = {})
{
    for (const auto mipVersion : mipVersions) {
        triggers.emplace_back(
            makeRunInCompInitTrigger(func, CondTrigger::Type::Pre, condId, mipVersion,
                                     mipVersionNameSuffix(mipVersion, extraNameSuffix)));
    }
}

/*
 * Like addRunInCompInitTrigger() above, but for all the supported MIP
 * versions, with the extra name suffix `extraNameSuffix`.
 */
inline void addRunInCompInitTrigger(CondTriggers& triggers, const OnCompInitFunc& func,
                                    const std::string& condId,
                                    const std::string_view extraNameSuffix)
{
    addRunInCompInitTrigger(triggers, func, condId, allMipVersions, extraNameSuffix);
}

/*
 * Adds, for each MIP version of `mipVersions`, a precondition trigger
 * which calls `func` once when the message iterator of the underlying
 * graph is initialized.
 *
 * The condition ID of each trigger is `condId` and the name suffix is
 * `mipVersionNameSuffix(N, extraNameSuffix)` where `N` is the MIP
 * version, ensuring a unique trigger name per MIP version.
 */
inline void addRunInMsgIterInitTrigger(CondTriggers& triggers,
                                       const RunInMsgIterInitDelegator::Func& func,
                                       const std::string& condId,
                                       const MipVersionRange mipVersions = allMipVersions,
                                       const std::string_view extraNameSuffix = {})
{
    for (const auto mipVersion : mipVersions) {
        triggers.emplace_back(
            makeRunInMsgIterInitTrigger(func, CondTrigger::Type::Pre, condId, mipVersion,
                                        mipVersionNameSuffix(mipVersion, extraNameSuffix)));
    }
}

namespace internal {

/*
 * Adds, for each MIP version of `mipVersions`, a condition trigger of
 * type `type` which calls `func` once during a "next" call on the
 * message iterator of the underlying graph.
 *
 * The condition ID of each trigger is `condId` and the name suffix is
 * `mipVersionNameSuffix(N, extraNameSuffix)` where `N` is the MIP
 * version, ensuring a unique trigger name per MIP version.
 */
inline void addRunInMsgIterNextTrigger(CondTriggers& triggers, const CondTrigger::Type type,
                                       const RunInMsgIterNextDelegator::Func& func,
                                       const std::string& condId, const MipVersionRange mipVersions,
                                       const std::string_view extraNameSuffix)
{
    for (const auto mipVersion : mipVersions) {
        triggers.emplace_back(makeRunInMsgIterNextTrigger(
            func, type, condId, mipVersion, mipVersionNameSuffix(mipVersion, extraNameSuffix)));
    }
}

} /* namespace internal */

/*
 * Adds, for each MIP version of `mipVersions`, a precondition trigger
 * which calls `func` once during a "next" call on the message iterator
 * of the underlying graph.
 *
 * The condition ID of each trigger is `condId` and the name suffix is
 * `mipVersionNameSuffix(N, extraNameSuffix)` where `N` is the MIP
 * version, ensuring a unique trigger name per MIP version.
 */
inline void addRunInMsgIterNextTrigger(CondTriggers& triggers,
                                       const RunInMsgIterNextDelegator::Func& func,
                                       const std::string& condId,
                                       const MipVersionRange mipVersions = allMipVersions,
                                       const std::string_view extraNameSuffix = {})
{
    internal::addRunInMsgIterNextTrigger(triggers, CondTrigger::Type::Pre, func, condId,
                                         mipVersions, extraNameSuffix);
}

/*
 * Postcondition version of addRunInMsgIterNextTrigger().
 */
inline void addRunInMsgIterNextPostTrigger(CondTriggers& triggers,
                                           const RunInMsgIterNextDelegator::Func& func,
                                           const std::string& condId,
                                           const MipVersionRange mipVersions = allMipVersions,
                                           const std::string_view extraNameSuffix = {})
{
    internal::addRunInMsgIterNextTrigger(triggers, CondTrigger::Type::Post, func, condId,
                                         mipVersions, extraNameSuffix);
}

/*
 * Returns a dummy field location to use as a selector/length location.
 */
inline bt2::ConstFieldLocation::Shared createDummyFieldLoc(const bt2::TraceClass traceCls)
{
    const char * const items[] = {"dummy"};

    return traceCls.createFieldLocation(bt2::ConstFieldLocation::Scope::PacketContext,
                                        bt2s::span<const char * const> {items, 1});
}

/*
 * Returns an option field class having a boolean selector and a dummy
 * content field class, created from `traceCls`.
 *
 * The option field class uses a dummy content field class and selector
 * field path or location.
 */
inline bt2::OptionWithBoolSelectorFieldClass::Shared
createBoolSelOptionFc(const bt2::TraceClass traceCls)
{
    const auto contentFc = traceCls.createUnsignedIntegerFieldClass();

    if (traceCls.graphMipVersion() == 0) {
        return traceCls.createOptionWithBoolSelectorFieldClass(*contentFc,
                                                               *traceCls.createBoolFieldClass());
    }

    return traceCls.createOptionWithBoolSelectorFieldLocationFieldClass(
        *contentFc, *createDummyFieldLoc(traceCls));
}

/*
 * Types and operations specific to the integer
 * signedness `SignednessV`.
 *
 * This is meant to help write triggers which are identical for
 * unsigned and signed integers, except for the signedness.
 *
 * Example:
 *
 *     template <bt2c::Signedness SignednessV>
 *     bt2::FieldClass::Shared createFc(const bt2::TraceClass traceCls)
 *     {
 *         using Funcs = SignednessFuncs<SignednessV>;
 *
 *         const auto selFc = Funcs::createFc(traceCls);
 *
 *         return Funcs::createVarFc(traceCls, *selFc);
 *     }
 */
template <bt2c::Signedness SignednessV>
struct SignednessFuncs final
{
private:
    static constexpr auto _isUnsigned = SignednessV == bt2c::Signedness::Unsigned;

    using _IntFc = std::conditional_t<_isUnsigned, bt2::UnsignedIntegerFieldClass,
                                      bt2::SignedIntegerFieldClass>;

public:
    /* `SignednessFuncs` type for the other signedness */
    using Opposite =
        SignednessFuncs<_isUnsigned ? bt2c::Signedness::Signed : bt2c::Signedness::Unsigned>;

    /* Integer range set type */
    using RangeSet =
        std::conditional_t<_isUnsigned, bt2::UnsignedIntegerRangeSet, bt2::SignedIntegerRangeSet>;

    /* Constant version of `RangeSet` */
    using ConstRangeSet = std::conditional_t<_isUnsigned, bt2::ConstUnsignedIntegerRangeSet,
                                             bt2::ConstSignedIntegerRangeSet>;

    /*
     * Name of the signedness (`unsigned` or `signed`), as found in
     * libbabeltrace2 function names and condition IDs.
     */
    static constexpr auto name = _isUnsigned ? "unsigned" : "signed";

    /*
     * Unsigned or signed (depending on `SignednessV`) version of
     * bt_field_class_variant_with_selector_field_integer_*_append_option().
     */
    static inline const auto variantFcAppendOption = std::invoke([] {
        if constexpr (_isUnsigned) {
            return bt_field_class_variant_with_selector_field_integer_unsigned_append_option;
        } else {
            return bt_field_class_variant_with_selector_field_integer_signed_append_option;
        }
    });

    /*
     * Unsigned or signed (depending on `SignednessV`) version of
     * bt_field_class_variant_with_selector_field_integer_*_borrow_option_by_name_const().
     */
    static inline const auto variantFcBorrowOptionByNameConst = std::invoke([] {
        if constexpr (_isUnsigned) {
            return bt_field_class_variant_with_selector_field_integer_unsigned_borrow_option_by_name_const;
        } else {
            return bt_field_class_variant_with_selector_field_integer_signed_borrow_option_by_name_const;
        }
    });

    /*
     * Unsigned or signed (depending on `SignednessV`) version of
     * bt_field_class_variant_with_selector_field_integer_*_borrow_option_by_index_const().
     */
    static inline const auto variantFcBorrowOptionByIndexConst = std::invoke([] {
        if constexpr (_isUnsigned) {
            return bt_field_class_variant_with_selector_field_integer_unsigned_borrow_option_by_index_const;
        } else {
            return bt_field_class_variant_with_selector_field_integer_signed_borrow_option_by_index_const;
        }
    });

    /*
     * Unsigned or signed (depending on `SignednessV`) version of
     * bt_field_class_variant_with_selector_field_location_integer_*_create().
     */
    static inline const auto variantFcWithFieldLocCreate = std::invoke([] {
        if constexpr (_isUnsigned) {
            return bt_field_class_variant_with_selector_field_location_integer_unsigned_create;
        } else {
            return bt_field_class_variant_with_selector_field_location_integer_signed_create;
        }
    });

    /*
     * Unsigned or signed (depending on `SignednessV`) version of
     * bt_field_class_option_with_selector_field_integer_*_create().
     */
    static inline const auto optionFcCreate = std::invoke([] {
        if constexpr (_isUnsigned) {
            return bt_field_class_option_with_selector_field_integer_unsigned_create;
        } else {
            return bt_field_class_option_with_selector_field_integer_signed_create;
        }
    });

    /*
     * Unsigned or signed (depending on `SignednessV`) version of
     * bt_field_class_option_with_selector_field_location_integer_*_create().
     */
    static inline const auto optionFcWithFieldLocCreate = std::invoke([] {
        if constexpr (_isUnsigned) {
            return bt_field_class_option_with_selector_field_location_integer_unsigned_create;
        } else {
            return bt_field_class_option_with_selector_field_location_integer_signed_create;
        }
    });

    /* Creates and returns an integer field class from `traceCls` */
    static auto createFc(const bt2::TraceClass traceCls)
    {
        if constexpr (_isUnsigned) {
            return traceCls.createUnsignedIntegerFieldClass();
        } else {
            return traceCls.createSignedIntegerFieldClass();
        }
    }

    /*
     * Creates and returns, from `traceCls`, a variant field class
     * having the integer selector field class `selFc` (MIP 0).
     */
    static auto createVarFc(const bt2::TraceClass traceCls, const _IntFc selFc)
    {
        if constexpr (_isUnsigned) {
            return traceCls.createVariantWithUnsignedIntegerSelectorFieldClass(selFc);
        } else {
            return traceCls.createVariantWithSignedIntegerSelectorFieldClass(selFc);
        }
    }

    /*
     * Creates and returns, from `traceCls`, a variant field class
     * having the integer selector field location `selFieldLoc`
     * (MIP 1+).
     */
    static auto createVarFc(const bt2::TraceClass traceCls,
                            const bt2::ConstFieldLocation selFieldLoc)
    {
        if constexpr (_isUnsigned) {
            return traceCls.createVariantWithUnsignedIntegerSelectorFieldLocationFieldClass(
                selFieldLoc);
        } else {
            return traceCls.createVariantWithSignedIntegerSelectorFieldLocationFieldClass(
                selFieldLoc);
        }
    }

    /*
     * Creates and returns, from `traceCls`, an option field class
     * having the optional field class `optionalFc`, the integer
     * selector field class `selFc`, and the selector ranges `ranges`
     * (MIP 0).
     */
    static auto createOptionFc(const bt2::TraceClass traceCls, const bt2::FieldClass optionalFc,
                               const _IntFc selFc, const ConstRangeSet ranges)
    {
        if constexpr (_isUnsigned) {
            return traceCls.createOptionWithUnsignedIntegerSelectorFieldClass(optionalFc, selFc,
                                                                              ranges);
        } else {
            return traceCls.createOptionWithSignedIntegerSelectorFieldClass(optionalFc, selFc,
                                                                            ranges);
        }
    }

    /*
     * Creates and returns, from `traceCls`, an option field class
     * having the optional field class `optionalFc`, the integer
     * selector field location `selFieldLoc`, and the selector ranges
     * `ranges` (MIP 1+).
     */
    static auto createOptionFc(const bt2::TraceClass traceCls, const bt2::FieldClass optionalFc,
                               const bt2::ConstFieldLocation selFieldLoc,
                               const ConstRangeSet ranges)
    {
        if constexpr (_isUnsigned) {
            return traceCls.createOptionWithUnsignedIntegerSelectorFieldLocationFieldClass(
                optionalFc, selFieldLoc, ranges);
        } else {
            return traceCls.createOptionWithSignedIntegerSelectorFieldLocationFieldClass(
                optionalFc, selFieldLoc, ranges);
        }
    }
};

/*
 * Returns a variant field class having an unsigned or signed (depending
 * on `SignednessV`) integer selector, created from `traceCls`.
 *
 * The variant field class uses a dummy selector field path or location.
 */
template <bt2c::Signedness SignednessV>
auto createIntSelVariantFc(const bt2::TraceClass traceCls)
{
    using Funcs = SignednessFuncs<SignednessV>;

    if (traceCls.graphMipVersion() == 0) {
        return Funcs::createVarFc(traceCls, *Funcs::createFc(traceCls));
    }

    return Funcs::createVarFc(traceCls, *createDummyFieldLoc(traceCls));
}

/*
 * Returns an option field class having an unsigned or signed (depending
 * on `SignednessV`) integer selector with the selector ranges `ranges`,
 * created from `traceCls`.
 *
 * The option field class uses a dummy content field class and selector
 * field path or location.
 */
template <bt2c::Signedness SignednessV>
auto createIntSelOptionFc(const bt2::TraceClass traceCls,
                          const typename SignednessFuncs<SignednessV>::ConstRangeSet ranges)
{
    using Funcs = SignednessFuncs<SignednessV>;

    const auto contentFc = traceCls.createUnsignedIntegerFieldClass();

    if (traceCls.graphMipVersion() == 0) {
        return Funcs::createOptionFc(traceCls, *contentFc, *Funcs::createFc(traceCls), ranges);
    }

    return Funcs::createOptionFc(traceCls, *contentFc, *createDummyFieldLoc(traceCls), ranges);
}

/*
 * Returns a variant field class having an unsigned integer selector
 * (see createIntSelVariantFc()).
 */
inline bt2::VariantWithUnsignedIntegerSelectorFieldClass::Shared
createUIntSelVariantFc(const bt2::TraceClass traceCls)
{
    return createIntSelVariantFc<bt2c::Signedness::Unsigned>(traceCls);
}

/*
 * Returns a variant field class having a signed integer selector (see
 * createIntSelVariantFc()).
 */
inline bt2::VariantWithSignedIntegerSelectorFieldClass::Shared
createSIntSelVariantFc(const bt2::TraceClass traceCls)
{
    return createIntSelVariantFc<bt2c::Signedness::Signed>(traceCls);
}

/*
 * Returns an option field class having an unsigned integer selector
 * with the selector ranges `ranges` (see createIntSelOptionFc()).
 */
inline bt2::OptionWithUnsignedIntegerSelectorFieldClass::Shared
createUIntSelOptionFc(const bt2::TraceClass traceCls,
                      const bt2::ConstUnsignedIntegerRangeSet ranges)
{
    return createIntSelOptionFc<bt2c::Signedness::Unsigned>(traceCls, ranges);
}

/*
 * Returns an option field class having a signed integer selector with
 * the selector ranges `ranges` (see createIntSelOptionFc()).
 */
inline bt2::OptionWithSignedIntegerSelectorFieldClass::Shared
createSIntSelOptionFc(const bt2::TraceClass traceCls, const bt2::ConstSignedIntegerRangeSet ranges)
{
    return createIntSelOptionFc<bt2c::Signedness::Signed>(traceCls, ranges);
}

/*
 * The entry point of a condition trigger program.
 *
 * Call this from your own main() with your list of condition triggers
 * `triggers`.
 *
 * Each condition trigger of `triggers` must have a unique name, as
 * returned by CondTrigger::name().
 *
 * This function uses `argc` and `argv` to respond to one of the
 * following commands:
 *
 * `list`:
 *     Prints a list of condition triggers as a JSON array of objects.
 *
 *     Each JSON object has:
 *
 *     `cond-id`:
 *         The condition ID of the trigger, as returned by
 *         CondTrigger:condId().
 *
 *     `name`:
 *         The condition ID name, as returned by CondTrigger::name().
 *
 * `run`:
 *     Runs the triggering function of the condition trigger at the
 *     index specified by the next command-line argument.
 *
 *     For example,
 *
 *         $ my-cond-trigger-program run 45
 *
 *     would run the function of the condition trigger `triggers[45]`.
 *
 *     The program is expected to abort through a libbabeltrace2
 *     condition failure.
 */
void condMain(const bt2s::span<const char * const> argv, const CondTriggers& triggers) noexcept;

#endif /* BABELTRACE_TESTS_LIB_CONDS_UTILS_HPP */
