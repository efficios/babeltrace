/*
 * Copyright (c) 2026 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_VISIT_HPP
#define BABELTRACE_CPP_COMMON_BT2_VISIT_HPP

#include <tuple>
#include <type_traits>
#include <utility>

#include "common/common.h"

namespace bt2 {
namespace internal {

/*
 * Visiting traits of the class hierarchy of which the root class wraps
 * the libbabeltrace2 type `LibObjT` (without `const`).
 *
 * The primary template isn't defined. Make a class hierarchy
 * visitable with bt2::visit() by specializing this template for its
 * libbabeltrace2 type in the header of the hierarchy (for example,
 * `value.hpp` specializes it for `bt_value`).
 *
 * A specialization contains:
 *
 * `FinalObjs<LibObjT>`:
 *     An `std::tuple` of all the final classes of the hierarchy, having
 *     the constness of `LibObjT`.
 *
 * `dispatch(obj, func)`:
 *     Calls `func` with `obj`, a wrapper of the root class of the
 *     hierarchy, as an instance of its final class, and returns what
 *     `func` returns.
 *
 * Any class of the hierarchy of which an instance may wrap an object
 * of a given final class must be implicitly convertible from that final
 * class, either because the final class derives from it or through a
 * non-explicit converting constructor. Otherwise, bt2::visit() doesn't
 * require a function for that final class, and visiting such an object
 * aborts.
 */
template <typename LibObjT>
struct VisitTraits;

/*
 * `type` is the type which calling a `const FuncT&` with the first
 * class of `FinalObjsT` which is implicitly convertible to `ObjT`
 * returns.
 */
template <typename ObjT, typename FuncT, typename FinalObjsT>
struct VisitRes;

template <typename ObjT, typename FuncT, typename FinalObjT, typename... FinalObjTs>
struct VisitRes<ObjT, FuncT, std::tuple<FinalObjT, FinalObjTs...>> final
{
    using type =
        typename std::conditional_t<std::is_convertible_v<FinalObjT, ObjT>,
                                    std::invoke_result<const FuncT&, FinalObjT>,
                                    VisitRes<ObjT, FuncT, std::tuple<FinalObjTs...>>>::type;
};

/*
 * Functor which VisitTraits::dispatch() calls with a final
 * class instance.
 *
 * Calls the wrapped function object when `FinalObjT` is implicitly
 * convertible to `ObjT` (the static type of the visited object),
 * making sure it returns `ResT`.
 *
 * The wrapped function object must remain alive as long as the
 * dispatcher exists.
 */
template <typename ObjT, typename FuncT, typename ResT>
class VisitDispatcher final
{
public:
    explicit VisitDispatcher(const FuncT& func) noexcept
        : _mFunc {&func}
    {
    }

    template <typename FinalObjT>
    ResT operator()(const FinalObjT finalObj) const
    {
        if constexpr (std::is_convertible_v<FinalObjT, ObjT>) {
            static_assert(std::is_same_v<std::invoke_result_t<const FuncT&, FinalObjT>, ResT>,
                          "All the visiting functions must return the same type");
            return (*_mFunc)(finalObj);
        } else {
            /*
             * Unreachable: the final class of the object is
             * implicitly convertible to `ObjT`.
             */
            bt_common_abort();
        }
    }

private:
    const FuncT *_mFunc;
};

} /* namespace internal */

/*
 * Calls the function amongst `funcs` which best matches the final class
 * of `obj`, and returns what it returns.
 *
 * The _final class_ of a wrapper is the _most specific_ wrapper class
 * corresponding to the actual type of the wrapped libbabeltrace2 object
 * (for example `bt2::ConstStringValue` for a string value).
 *
 * Example:
 *
 *     const auto str = bt2::visit(
 *         val,
 *         [](const bt2::ConstStringValue strVal) {
 *             return std::string {strVal.value()};
 *         },
 *         [](const bt2::ConstSignedIntegerValue intVal) {
 *             return std::to_string(intVal.value());
 *         },
 *         [](const bt2::ConstValue) {
 *             return std::string {"(other)"};
 *         });
 *
 * This is a zero-overhead alternative to a `switch` statement on the
 * type of `obj` followed by explicit as*() conversions.
 *
 * `obj` may be an instance of any class of a visitable hierarchy, in
 * which case only the final classes which are implicitly convertible to
 * it need a matching function. Its `LibObj` type alias selects the
 * visiting traits (`bt2::internal::VisitTraits`).
 *
 * A final class is implicitly convertible to the class of `obj` when it
 * derives from it or when the latter has a non-explicit converting
 * constructor accepting it. For example,
 * `bt2::ConstUnsignedEnumerationFieldClass` doesn't derive from
 * `bt2::ConstEnumerationFieldClass`, but the latter has a converting
 * constructor accepting the former.
 *
 * Like with std::visit(), it's a compile-time error if (any of):
 *
 * • No function accepts one of those final classes.
 * • Two of them return different types.
 *
 * A function accepting a non-final class handles all the final classes
 * which are implicitly convertible to it and which don't have a more
 * specific function. As the default, use a function accepting the root
 * class, for example `bt2::ConstValue`.
 *
 * ┌───────────────────────────────────────────────────────────────────┐
 * │ IMPORTANT: Overload resolution prefers a derived-to-base          │
 * │ conversion to a converting constructor: when two functions accept │
 * │ classes to which a final class converts, one by derivation and    │
 * │ the other one by converting constructor, the former wins, even if │
 * │ the latter seems more specific.                                   │
 * └───────────────────────────────────────────────────────────────────┘
 *
 * The final class instances have the same constness as `obj`. Make sure
 * the parameter types of `funcs` match it (visit bt2::asConst(obj) to
 * get constant instances).
 *
 * ┌────────────────────────────────────────────────────────────────┐
 * │ IMPORTANT: Avoid unconstrained `auto` parameters: they're an   │
 * │ exact match for every final class, therefore taking precedence │
 * │ over any function accepting a non-final class.                 │
 * └────────────────────────────────────────────────────────────────┘
 *
 * To make another class hierarchy visitable, specialize
 * `bt2::internal::VisitTraits` for its libbabeltrace2 type in the
 * header of the hierarchy (see the comment of
 * `bt2::internal::VisitTraits`).
 *
 * Overload resolution only sees C++ types, therefore a function can
 * only target a given type of object if that type has its own
 * final class.
 */
template <typename ObjT, typename... FuncTs>
decltype(auto) visit(const ObjT obj, FuncTs&&...funcs)
{
    /*
     * Function object having the call operators of all the functions
     * of `funcs` so that calling it calls the one which best matches
     * its argument.
     *
     * For example, with two lambdas of which the closure types are
     * `Lambda1` (accepting a `ConstStringValue`) and `Lambda2`
     * (accepting a `ConstValue`), this would expand to:
     *
     *     struct OverloadedFuncs final : Lambda1, Lambda2
     *     {
     *         using Lambda1::operator();
     *         using Lambda2::operator();
     *     };
     *
     * Calling an instance with a `ConstStringValue` then calls
     * Lambda1::operator() (exact match) while calling it with
     * any other value calls Lambda2::operator() (implicit
     * derived-to-base conversion).
     */
    struct OverloadedFuncs final : std::decay_t<FuncTs>...
    {
        using std::decay_t<FuncTs>::operator()...;
    };

    /* Our actual functions in a single package */
    const OverloadedFuncs overloadedFuncs {std::forward<FuncTs>(funcs)...};

    /* Selected traits and result type */
    using LibObj = typename ObjT::LibObj;
    using Traits = internal::VisitTraits<std::remove_const_t<LibObj>>;
    using Res = typename internal::VisitRes<ObjT, OverloadedFuncs,
                                            typename Traits::template FinalObjs<LibObj>>::type;

    return Traits::dispatch(
        obj, internal::VisitDispatcher<ObjT, OverloadedFuncs, Res> {overloadedFuncs});
}

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_VISIT_HPP */
