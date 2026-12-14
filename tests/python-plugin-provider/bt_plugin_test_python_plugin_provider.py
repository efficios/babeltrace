# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2019 EfficiOS Inc.
#

# pyright: strict

import bt2


class MyIter(bt2.UserMessageIterator):
    pass


@bt2.plugin_component_class
class MySource(bt2.UserSourceComponent, message_iterator_class=MyIter):
    pass


@bt2.plugin_component_class
class MyFilter(bt2.UserFilterComponent, message_iterator_class=MyIter):
    pass


@bt2.plugin_component_class
class MySink(bt2.UserSinkComponent):
    def _user_consume(self):
        pass


bt2.register_plugin(
    __name__,
    "sparkling",
    author="Philippe Proulx",
    description="A delicious plugin.",
    version=(1, 2, 3, "EXTRA"),
    license="MIT",
)
