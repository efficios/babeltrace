/*
 * Copyright (c) 2024 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_INTERNAL_COMP_CLS_BRIDGE_HPP
#define BABELTRACE_CPP_COMMON_BT2_INTERNAL_COMP_CLS_BRIDGE_HPP

#include <new>
#include <optional>
#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "logging/log-api.h"

#include "../exc.hpp"
#include "../integer-range-set.hpp"
#include "../logging.hpp"
#include "../private-query-executor.hpp"
#include "../self-component-class.hpp"
#include "../self-component-port.hpp"
#include "../self-message-iterator-configuration.hpp"
#include "../self-message-iterator.hpp"
#include "../value.hpp"

namespace bt2::internal {

/*
 * Calls the user function `func` and returns the status it returns.
 *
 * If `func` throws, returns the status which corresponds to the
 * exception instead:
 *
 * `TryAgain`:
 *     `*againStatus`, if set.
 *
 * `UnknownObject`:
 *     `*unknownObjectStatus`, if set.
 *
 * `std::bad_alloc`:
 *     `memErrorStatus`
 *
 * `Error`:
 *     `errorStatus`
 *
 * With any other exception, logs a warning using the logging level
 * which `logLevelFunc` returns, and then returns `errorStatus`.
 */
template <typename FuncT, typename LogLevelFuncT>
std::invoke_result_t<FuncT> callUserFunc(
    FuncT&& func, LogLevelFuncT&& logLevelFunc, const std::invoke_result_t<FuncT> memErrorStatus,
    const std::invoke_result_t<FuncT> errorStatus,
    const std::optional<std::invoke_result_t<FuncT>> againStatus = std::nullopt,
    const std::optional<std::invoke_result_t<FuncT>> unknownObjectStatus = std::nullopt) noexcept
{
    try {
        return func();
    } catch (const TryAgain&) {
        if (againStatus) {
            return *againStatus;
        }
    } catch (const UnknownObject&) {
        if (unknownObjectStatus) {
            return *unknownObjectStatus;
        }
    } catch (const std::bad_alloc&) {
        return memErrorStatus;
    } catch (const Error&) {
        return errorStatus;
    } catch (...) {
    }

    BT_LOG_WRITE_CUR_LVL(BT_LOG_WARNING, static_cast<int>(logLevelFunc()), "PLUGIN-DEV-HPP",
                         "Unhandled exception.");
    return errorStatus;
}

/*
 * Base class of any component class bridge.
 *
 * `UserCompClsT` is the actual C++ user component class and `TypesT`
 * is a structure offering the following specific types:
 *
 * `LibSelfCompCls`:
 *     Self component class library type.
 *
 * `LibSelfComp`:
 *     Self component library type.
 *
 * `LibSelfCompCfg`:
 *     Self component configuration library type.
 *
 * `SelfComp`:
 *     Self component type.
 */
template <typename UserCompClsT, typename TypesT>
class CompClsBridge
{
private:
    using _LibSelfCompPtr = typename TypesT::LibSelfComp *;

public:
    static UserCompClsT& userCompFromLibSelfCompPtr(const _LibSelfCompPtr libSelfCompPtr) noexcept
    {
        return typename TypesT::SelfComp {libSelfCompPtr}.template data<UserCompClsT>();
    }

    static bt_component_class_initialize_method_status init(const _LibSelfCompPtr libSelfCompPtr,
                                                            typename TypesT::LibSelfCompCfg *,
                                                            const bt_value * const libParamsPtr,
                                                            void * const initData) noexcept
    {
        const auto selfComp = typename TypesT::SelfComp {libSelfCompPtr};

        return callUserFunc(
            [&] {
                const auto params = ConstMapValue {libParamsPtr};

                if constexpr (std::is_void_v<typename UserCompClsT::InitData>) {
                    selfComp.data(*new UserCompClsT {selfComp, params});
                } else {
                    selfComp.data(*new UserCompClsT {
                        selfComp, params,
                        static_cast<typename UserCompClsT::InitData *>(initData)});
                }

                return BT_COMPONENT_CLASS_INITIALIZE_METHOD_STATUS_OK;
            },
            [&] {
                return selfComp.loggingLevel();
            },
            BT_COMPONENT_CLASS_INITIALIZE_METHOD_STATUS_MEMORY_ERROR,
            BT_COMPONENT_CLASS_INITIALIZE_METHOD_STATUS_ERROR);
    }

    static void finalize(const _LibSelfCompPtr libSelfCompPtr) noexcept
    {
        delete &userCompFromLibSelfCompPtr(libSelfCompPtr);
    }

    static bt_component_class_get_supported_mip_versions_method_status
    getSupportedMipVersions(typename TypesT::LibSelfCompCls * const libSelfCompClsPtr,
                            const bt_value * const libParamsPtr, void * const initData,
                            const bt_logging_level logLevel,
                            bt_integer_range_set_unsigned * const libSupportedVersionsPtr) noexcept
    {
        return callUserFunc(
            [&] {
                UserCompClsT::getSupportedMipVersions(
                    SelfComponentClass {libSelfCompClsPtr}, ConstMapValue {libParamsPtr},
                    static_cast<typename UserCompClsT::InitData *>(initData),
                    static_cast<LoggingLevel>(logLevel),
                    UnsignedIntegerRangeSet {libSupportedVersionsPtr});
                return BT_COMPONENT_CLASS_GET_SUPPORTED_MIP_VERSIONS_METHOD_STATUS_OK;
            },
            [&] {
                return logLevel;
            },
            BT_COMPONENT_CLASS_GET_SUPPORTED_MIP_VERSIONS_METHOD_STATUS_MEMORY_ERROR,
            BT_COMPONENT_CLASS_GET_SUPPORTED_MIP_VERSIONS_METHOD_STATUS_ERROR);
    }

    static bt_component_class_query_method_status
    query(typename TypesT::LibSelfCompCls * const libSelfCompClsPtr,
          bt_private_query_executor * const libPrivQueryExecPtr, const char * const object,
          const bt_value * const libParamsPtr, void * const data,
          const bt_value ** const libResultPtr) noexcept
    {
        const auto privQueryExec = PrivateQueryExecutor {libPrivQueryExecPtr};

        return callUserFunc(
            [&] {
                auto result =
                    UserCompClsT::query(SelfComponentClass {libSelfCompClsPtr}, privQueryExec,
                                        object, ConstValue {libParamsPtr},
                                        static_cast<typename UserCompClsT::QueryData *>(data));

                *libResultPtr = result.release().libObjPtr();
                return BT_COMPONENT_CLASS_QUERY_METHOD_STATUS_OK;
            },
            [&] {
                return privQueryExec.loggingLevel();
            },
            BT_COMPONENT_CLASS_QUERY_METHOD_STATUS_MEMORY_ERROR,
            BT_COMPONENT_CLASS_QUERY_METHOD_STATUS_ERROR,
            BT_COMPONENT_CLASS_QUERY_METHOD_STATUS_AGAIN,
            BT_COMPONENT_CLASS_QUERY_METHOD_STATUS_UNKNOWN_OBJECT);
    }
};

template <typename SpecCompClsBridgeT, typename TypesT>
struct CompClsBridgeWithInputPorts
{
    static bt_component_class_port_connected_method_status
    inputPortConnected(typename TypesT::LibSelfComp * const libSelfCompPtr,
                       bt_self_component_port_input * const libSelfCompPortPtr,
                       const bt_port_output * const libOtherPortPtr) noexcept
    {
        return callUserFunc(
            [&] {
                SpecCompClsBridgeT::userCompFromLibSelfCompPtr(libSelfCompPtr)
                    .inputPortConnected(SelfComponentInputPort {libSelfCompPortPtr},
                                        ConstOutputPort {libOtherPortPtr});
                return BT_COMPONENT_CLASS_PORT_CONNECTED_METHOD_STATUS_OK;
            },
            [&] {
                return typename TypesT::SelfComp {libSelfCompPtr}.loggingLevel();
            },
            BT_COMPONENT_CLASS_PORT_CONNECTED_METHOD_STATUS_MEMORY_ERROR,
            BT_COMPONENT_CLASS_PORT_CONNECTED_METHOD_STATUS_ERROR);
    }
};

template <typename SpecCompClsBridgeT, typename TypesT>
struct CompClsBridgeWithOutputPorts
{
    static bt_component_class_port_connected_method_status
    outputPortConnected(typename TypesT::LibSelfComp * const libSelfCompPtr,
                        bt_self_component_port_output * const libSelfCompPortPtr,
                        const bt_port_input * const libOtherPortPtr) noexcept
    {
        return callUserFunc(
            [&] {
                SpecCompClsBridgeT::userCompFromLibSelfCompPtr(libSelfCompPtr)
                    .outputPortConnected(SelfComponentOutputPort {libSelfCompPortPtr},
                                         ConstInputPort {libOtherPortPtr});
                return BT_COMPONENT_CLASS_PORT_CONNECTED_METHOD_STATUS_OK;
            },
            [&] {
                return typename TypesT::SelfComp {libSelfCompPtr}.loggingLevel();
            },
            BT_COMPONENT_CLASS_PORT_CONNECTED_METHOD_STATUS_MEMORY_ERROR,
            BT_COMPONENT_CLASS_PORT_CONNECTED_METHOD_STATUS_ERROR);
    }
};

struct SrcCompClsTypes final
{
    using LibSelfCompCls = bt_self_component_class_source;
    using LibSelfComp = bt_self_component_source;
    using LibSelfCompCfg = bt_self_component_source_configuration;
    using SelfComp = SelfSourceComponent;
};

template <typename UserCompClsT>
class SrcCompClsBridge final :
    public CompClsBridge<UserCompClsT, SrcCompClsTypes>,
    public CompClsBridgeWithOutputPorts<SrcCompClsBridge<UserCompClsT>, SrcCompClsTypes>
{
};

struct FltCompClsTypes final
{
    using LibSelfCompCls = bt_self_component_class_filter;
    using LibSelfComp = bt_self_component_filter;
    using LibSelfCompCfg = bt_self_component_filter_configuration;
    using SelfComp = SelfFilterComponent;
};

template <typename UserCompClsT>
class FltCompClsBridge final :
    public CompClsBridge<UserCompClsT, FltCompClsTypes>,
    public CompClsBridgeWithInputPorts<FltCompClsBridge<UserCompClsT>, FltCompClsTypes>,
    public CompClsBridgeWithOutputPorts<FltCompClsBridge<UserCompClsT>, FltCompClsTypes>
{
};

struct SinkCompClsTypes final
{
    using LibSelfCompCls = bt_self_component_class_sink;
    using LibSelfComp = bt_self_component_sink;
    using LibSelfCompCfg = bt_self_component_sink_configuration;
    using SelfComp = SelfSinkComponent;
};

template <typename UserCompClsT>
class SinkCompClsBridge final :
    public CompClsBridge<UserCompClsT, SinkCompClsTypes>,
    public CompClsBridgeWithInputPorts<SinkCompClsBridge<UserCompClsT>, SinkCompClsTypes>
{
public:
    using CompClsBridge<UserCompClsT, SinkCompClsTypes>::userCompFromLibSelfCompPtr;

    static bt_component_class_sink_consume_method_status
    consume(bt_self_component_sink * const libSelfCompPtr) noexcept
    {
        return callUserFunc(
            [&] {
                if (userCompFromLibSelfCompPtr(libSelfCompPtr).consume()) {
                    return BT_COMPONENT_CLASS_SINK_CONSUME_METHOD_STATUS_OK;
                } else {
                    return BT_COMPONENT_CLASS_SINK_CONSUME_METHOD_STATUS_END;
                }
            },
            [&] {
                return SelfSinkComponent {libSelfCompPtr}.loggingLevel();
            },
            BT_COMPONENT_CLASS_SINK_CONSUME_METHOD_STATUS_MEMORY_ERROR,
            BT_COMPONENT_CLASS_SINK_CONSUME_METHOD_STATUS_ERROR,
            BT_COMPONENT_CLASS_SINK_CONSUME_METHOD_STATUS_AGAIN);
    }

    static bt_component_class_sink_graph_is_configured_method_status
    graphIsConfigured(bt_self_component_sink * const libSelfCompPtr) noexcept
    {
        return callUserFunc(
            [&] {
                userCompFromLibSelfCompPtr(libSelfCompPtr).graphIsConfigured();
                return BT_COMPONENT_CLASS_SINK_GRAPH_IS_CONFIGURED_METHOD_STATUS_OK;
            },
            [&] {
                return SelfSinkComponent {libSelfCompPtr}.loggingLevel();
            },
            BT_COMPONENT_CLASS_SINK_GRAPH_IS_CONFIGURED_METHOD_STATUS_MEMORY_ERROR,
            BT_COMPONENT_CLASS_SINK_GRAPH_IS_CONFIGURED_METHOD_STATUS_ERROR);
    }
};

template <typename UserMsgIterT>
class MsgIterClsBridge final
{
public:
    static UserMsgIterT&
    userMsgIterFromLibSelfMsgIterPtr(bt_self_message_iterator * const libSelfMsgIterPtr) noexcept
    {
        return SelfMessageIterator {libSelfMsgIterPtr}.data<UserMsgIterT>();
    }

    static bt_message_iterator_class_initialize_method_status
    init(bt_self_message_iterator * const libSelfMsgIterPtr,
         bt_self_message_iterator_configuration * const libSelfMsgIterConfigPtr,
         bt_self_component_port_output * const libSelfCompPortPtr) noexcept
    {
        const auto selfMsgIter = SelfMessageIterator {libSelfMsgIterPtr};

        return callUserFunc(
            [&] {
                const auto msgIter = new UserMsgIterT {
                    selfMsgIter, SelfMessageIteratorConfiguration {libSelfMsgIterConfigPtr},
                    SelfComponentOutputPort {libSelfCompPortPtr}};

                selfMsgIter.data(*msgIter);
                return BT_MESSAGE_ITERATOR_CLASS_INITIALIZE_METHOD_STATUS_OK;
            },
            _logLevelFunc(libSelfMsgIterPtr),
            BT_MESSAGE_ITERATOR_CLASS_INITIALIZE_METHOD_STATUS_MEMORY_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_INITIALIZE_METHOD_STATUS_ERROR);
    }

    static void finalize(bt_self_message_iterator * const libSelfMsgIterPtr) noexcept
    {
        delete &userMsgIterFromLibSelfMsgIterPtr(libSelfMsgIterPtr);
    }

    static bt_message_iterator_class_next_method_status
    next(bt_self_message_iterator * const libSelfMsgIterPtr, bt_message_array_const libMsgsPtr,
         const uint64_t capacity, uint64_t * const count) noexcept
    {
        return callUserFunc(
            [&] {
                auto msgArray = ConstMessageArray::wrapEmpty(libMsgsPtr, capacity);
                auto& msgIter = userMsgIterFromLibSelfMsgIterPtr(libSelfMsgIterPtr);

                msgIter.next(msgArray);
                *count = msgArray.release();

                if (G_LIKELY(*count > 0)) {
                    return BT_MESSAGE_ITERATOR_CLASS_NEXT_METHOD_STATUS_OK;
                } else {
                    return BT_MESSAGE_ITERATOR_CLASS_NEXT_METHOD_STATUS_END;
                }
            },
            _logLevelFunc(libSelfMsgIterPtr),
            BT_MESSAGE_ITERATOR_CLASS_NEXT_METHOD_STATUS_MEMORY_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_NEXT_METHOD_STATUS_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_NEXT_METHOD_STATUS_AGAIN);
    }

    static bt_message_iterator_class_can_seek_beginning_method_status
    canSeekBeginning(bt_self_message_iterator * const libSelfMsgIterPtr,
                     bt_bool * const canSeek) noexcept
    {
        return callUserFunc(
            [&] {
                *canSeek = static_cast<bt_bool>(
                    userMsgIterFromLibSelfMsgIterPtr(libSelfMsgIterPtr).canSeekBeginning());
                return BT_MESSAGE_ITERATOR_CLASS_CAN_SEEK_BEGINNING_METHOD_STATUS_OK;
            },
            _logLevelFunc(libSelfMsgIterPtr),
            BT_MESSAGE_ITERATOR_CLASS_CAN_SEEK_BEGINNING_METHOD_STATUS_MEMORY_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_CAN_SEEK_BEGINNING_METHOD_STATUS_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_CAN_SEEK_BEGINNING_METHOD_STATUS_AGAIN);
    }

    static bt_message_iterator_class_seek_beginning_method_status
    seekBeginning(bt_self_message_iterator * const libSelfMsgIterPtr) noexcept
    {
        return callUserFunc(
            [&] {
                userMsgIterFromLibSelfMsgIterPtr(libSelfMsgIterPtr).seekBeginning();
                return BT_MESSAGE_ITERATOR_CLASS_SEEK_BEGINNING_METHOD_STATUS_OK;
            },
            _logLevelFunc(libSelfMsgIterPtr),
            BT_MESSAGE_ITERATOR_CLASS_SEEK_BEGINNING_METHOD_STATUS_MEMORY_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_SEEK_BEGINNING_METHOD_STATUS_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_SEEK_BEGINNING_METHOD_STATUS_AGAIN);
    }

    static bt_message_iterator_class_can_seek_ns_from_origin_method_status
    canSeekNsFromOrigin(bt_self_message_iterator * const libSelfMsgIterPtr,
                        const std::int64_t nsFromOrigin, bt_bool * const canSeek) noexcept
    {
        return callUserFunc(
            [&] {
                *canSeek = static_cast<bt_bool>(userMsgIterFromLibSelfMsgIterPtr(libSelfMsgIterPtr)
                                                    .canSeekNsFromOrigin(nsFromOrigin));
                return BT_MESSAGE_ITERATOR_CLASS_CAN_SEEK_NS_FROM_ORIGIN_METHOD_STATUS_OK;
            },
            _logLevelFunc(libSelfMsgIterPtr),
            BT_MESSAGE_ITERATOR_CLASS_CAN_SEEK_NS_FROM_ORIGIN_METHOD_STATUS_MEMORY_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_CAN_SEEK_NS_FROM_ORIGIN_METHOD_STATUS_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_CAN_SEEK_NS_FROM_ORIGIN_METHOD_STATUS_AGAIN);
    }

    static bt_message_iterator_class_seek_ns_from_origin_method_status
    seekNsFromOrigin(bt_self_message_iterator * const libSelfMsgIterPtr,
                     const std::int64_t nsFromOrigin) noexcept
    {
        return callUserFunc(
            [&] {
                userMsgIterFromLibSelfMsgIterPtr(libSelfMsgIterPtr).seekNsFromOrigin(nsFromOrigin);
                return BT_MESSAGE_ITERATOR_CLASS_SEEK_NS_FROM_ORIGIN_METHOD_STATUS_OK;
            },
            _logLevelFunc(libSelfMsgIterPtr),
            BT_MESSAGE_ITERATOR_CLASS_SEEK_NS_FROM_ORIGIN_METHOD_STATUS_MEMORY_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_SEEK_NS_FROM_ORIGIN_METHOD_STATUS_ERROR,
            BT_MESSAGE_ITERATOR_CLASS_SEEK_NS_FROM_ORIGIN_METHOD_STATUS_AGAIN);
    }

private:
    /*
     * Returns a function which returns the logging level of the
     * component of the message iterator `libSelfMsgIterPtr`.
     */
    static auto _logLevelFunc(bt_self_message_iterator * const libSelfMsgIterPtr) noexcept
    {
        return [libSelfMsgIterPtr] {
            return SelfMessageIterator {libSelfMsgIterPtr}.component().loggingLevel();
        };
    }
};

} /* namespace bt2::internal */

#endif /* BABELTRACE_CPP_COMMON_BT2_INTERNAL_COMP_CLS_BRIDGE_HPP */
