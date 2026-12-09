/*
 * SPDX-License-Identifier: MIT
 *
 * Copyright 2017 Philippe Proulx <pproulx@efficios.com>
 */

#include <babeltrace2/babeltrace.h>

#include "cpp-common/bt2/plugin-so-dev.hpp"

#include "counter/counter.hpp"
#include "dummy/dummy.hpp"
#include "muxer/comp.hpp"
#include "muxer/msg-iter.hpp"
#include "trimmer/comp.hpp"

#ifndef BT_BUILT_IN_PLUGINS
BT_PLUGIN_MODULE();
#endif

BT_PLUGIN(utils);
BT_PLUGIN_DESCRIPTION("Common graph utilities");
BT_PLUGIN_AUTHOR("EfficiOS <https://www.efficios.com/>");
BT_PLUGIN_LICENSE("MIT");
BT_PLUGIN_VERSION(2, 1, 0, NULL);

/* sink.utils.dummy */
BT_CPP_PLUGIN_SINK_COMPONENT_CLASS(dummy, bt2dummy::Comp);

/* sink.utils.counter */
BT_CPP_PLUGIN_SINK_COMPONENT_CLASS(counter, bt2counter::Counter);

/* flt.utils.trimmer */
BT_CPP_PLUGIN_FILTER_COMPONENT_CLASS(trimmer, bt2trimmer::Comp);

/* flt.utils.muxer */
BT_CPP_PLUGIN_FILTER_COMPONENT_CLASS(muxer, bt2mux::Comp);
