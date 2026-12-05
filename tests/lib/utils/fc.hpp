/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Copyright (C) 2026 EfficiOS Inc.
 */

#ifndef BABELTRACE_TESTS_LIB_UTILS_FC_HPP
#define BABELTRACE_TESTS_LIB_UTILS_FC_HPP

#include <initializer_list>

#include "cpp-common/bt2/field-class.hpp"
#include "cpp-common/bt2/trace-ir.hpp"

/*
 * The following functions create, from a trace class, a field class
 * which exists with all MIP versions, using the libbabeltrace2 function
 * which the graph MIP version of the trace class requires.
 */

/*
 * Returns a variant field class without a selector having the options
 * `options`, created from `traceCls`.
 */
inline bt2::VariantWithoutSelectorFieldClass::Shared createVariantFc(
    const bt2::TraceClass traceCls,
    const std::initializer_list<bt2::VariantWithoutSelectorFieldClass::NewOption> options = {})
{
    return traceCls.graphMipVersion() == 0 ?
               traceCls.createVariantFieldClass(options) :
               traceCls.createVariantWithoutSelectorFieldLocationFieldClass(options);
}

/*
 * Returns an option field class without a selector field, having the
 * optional field class `optionalFc`, created from `traceCls`.
 */
inline bt2::OptionFieldClass::Shared createOptionWithoutSelFc(const bt2::TraceClass traceCls,
                                                              const bt2::FieldClass optionalFc)
{
    return traceCls.graphMipVersion() == 0 ?
               traceCls.createOptionFieldClass(optionalFc) :
               traceCls.createOptionWithoutSelectorFieldLocationFieldClass(optionalFc);
}

/*
 * Returns a dynamic array field class without a length field, having
 * the element field class `elemFc`, created from `traceCls`.
 */
inline bt2::ArrayFieldClass::Shared createDynArrayWithoutLenFc(const bt2::TraceClass traceCls,
                                                               const bt2::FieldClass elemFc)
{
    return traceCls.graphMipVersion() == 0 ?
               traceCls.createDynamicArrayFieldClass(elemFc) :
               traceCls.createDynamicArrayWithoutLengthFieldLocationFieldClass(elemFc);
}

#endif /* BABELTRACE_TESTS_LIB_UTILS_FC_HPP */
