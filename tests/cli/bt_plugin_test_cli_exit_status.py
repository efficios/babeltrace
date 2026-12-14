# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2019 EfficiOS Inc.
#

# pyright: strict

import os
import time
import signal
import typing

import bt2

bt2.register_plugin(__name__, "test-exit-status")


# User data of the output port of a `StatusSrc` component.
class _PortData(typing.NamedTuple):
    # Value of the `case` parameter of the component
    case: str


class StatusIter(bt2.UserMessageIterator):
    def __init__(
        self,
        config: bt2.MessageIteratorConfiguration,
        output_port: bt2.UserComponentOutputPort,
    ):
        self.case = typing.cast(_PortData, output_port.user_data).case

    def __next__(self):
        if self.case == "STOP":
            raise bt2.Stop()
        if self.case == "INTERRUPTED":
            os.kill(os.getpid(), signal.SIGINT)

            # Wait until the graph is in the interrupted state.
            timeout_s = 10
            for _ in range(timeout_s * 10):
                if self._is_interrupted:
                    raise bt2.TryAgain()

                time.sleep(0.1)

            raise Exception(
                f"{self.__class__.__name__} was not interrupted after {timeout_s} seconds"
            )

        elif self.case == "ERROR":
            raise TypeError("Raising type error")
        else:
            raise ValueError("Invalid parameter")


@bt2.plugin_component_class
class StatusSrc(bt2.UserSourceComponent, message_iterator_class=StatusIter):
    def __init__(
        self,
        config: bt2.UserSourceComponentConfiguration,
        params: bt2.MapValueConst,
        obj: object,
    ):
        self._add_output_port("out", _PortData(str(params["case"])))
