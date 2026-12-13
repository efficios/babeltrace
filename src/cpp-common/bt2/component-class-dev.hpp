/*
 * Copyright (c) 2024 EfficiOS, Inc.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_COMPONENT_CLASS_DEV_HPP
#define BABELTRACE_CPP_COMMON_BT2_COMPONENT_CLASS_DEV_HPP

#include <cstdint>

#include <fmt/core.h>
#include <glib.h>

#include "cpp-common/bt2c/c-string-view.hpp"
#include "cpp-common/bt2c/logging.hpp"

#include "component-class.hpp"
#include "exc.hpp"
#include "internal/comp-cls-bridge.hpp"
#include "private-query-executor.hpp"
#include "self-component-port.hpp"

/*
 * C++ COMPONENT CLASS DEVELOPMENT
 * ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
 * See `src/cpp-common/bt2/README.adoc`.
 */

namespace bt2 {

template <typename UserMessageIteratorT, typename UserComponentT>
class UserMessageIterator;

/*
 * Base class of any user component class `UserComponentT` (CRTP).
 *
 * Don't inherit this class template directly; instead, inherit
 * `UserSourceComponent`, `UserFilterComponent`, or `UserSinkComponent`.
 *
 * See the C++ component class development usage section of
 * `src/cpp-common/bt2/README.adoc` to learn about the requirements of
 * this base class.
 *
 * Template parameters:
 *
 * `UserComponentT`:
 *     Your component class (CRTP).
 *
 * `SelfCompT`:
 *     Self component wrapper type, which selects the type of your
 *     component class.
 *
 * `UserMessageIteratorT`:
 *     For a source or filter component class, your message iterator
 *     class, which must inherit `UserMessageIterator`.
 *
 *     For a sink component class, `void`.
 *
 * `InitDataT`:
 *     Type of the initialization data of which your constructor
 *     parameter points to, or `void` if your constructor has no
 *     such parameter.
 *
 * `QueryDataT`:
 *     Type of the query data of which your query method parameter
 *     points to.
 */
template <typename UserComponentT, typename SelfCompT, typename UserMessageIteratorT,
          typename InitDataT, typename QueryDataT>
class UserComponent
{
    /* Give a related message iterator access to this logger */
    template <typename, typename>
    friend class UserMessageIterator;

private:
    static constexpr auto _isSource = std::is_same_v<SelfCompT, SelfSourceComponent>;
    static constexpr auto _isFilter = std::is_same_v<SelfCompT, SelfFilterComponent>;
    static constexpr auto _isSink = std::is_same_v<SelfCompT, SelfSinkComponent>;

    static_assert(_isSource || _isFilter || _isSink,
                  "`SelfCompT` is a specific self component wrapper type.");

    static_assert(!_isSink || std::is_void_v<UserMessageIteratorT>,
                  "`UserMessageIteratorT` is `void` for a sink component class");

    static_assert(_isSink ||
                      std::is_base_of_v<UserMessageIterator<UserMessageIteratorT, UserComponentT>,
                                        UserMessageIteratorT>,
                  "`UserMessageIteratorT` inherits `UserMessageIterator`");

public:
    /*
     * Type of the initialization data of which your constructor
     * parameter points to.
     */
    using InitData = InitDataT;

    /*
     * Type of the query data of which your query method parameter
     * points to.
     */
    using QueryData = QueryDataT;

    /* Your message iterator class (`void` for a sink component class) */
    using MessageIterator = UserMessageIteratorT;

    /* Default description (overridable) */
    static constexpr auto description = nullptr;

    /* Default help text (overridable) */
    static constexpr auto help = nullptr;

    /* Default lowest supported MIP version (overridable) */
    static constexpr std::uint64_t minSupportedMipVersion = 0;

    /* Default greatest supported MIP version (overridable) */
    static constexpr std::uint64_t maxSupportedMipVersion = 0;

    /*
     * Returns the type enumerator of this component class.
     */
    static constexpr ComponentClassType type() noexcept
    {
        return _isSource ? ComponentClassType::Source :
               _isFilter ? ComponentClassType::Filter :
                           ComponentClassType::Sink;
    }

    static Value::Shared query(const SelfComponentClass selfCompCls,
                               const PrivateQueryExecutor privQueryExec,
                               const bt2c::CStringView obj, const ConstValue params,
                               QueryDataT * const data)
    {
        return UserComponentT::_query(selfCompCls, privQueryExec, obj, params, data);
    }

    static void getSupportedMipVersions(const SelfComponentClass selfCompCls,
                                        const ConstMapValue params, InitDataT * const initData,
                                        const LoggingLevel loggingLevel,
                                        const UnsignedIntegerRangeSet ranges)
    {
        UserComponentT::_getSupportedMipVersions(selfCompCls, params, initData, loggingLevel,
                                                 ranges);
    }

    void inputPortConnected(const SelfComponentInputPort inputPort,
                            const ConstOutputPort outputPort)
    {
        this->_userObj()._inputPortConnected(inputPort, outputPort);
    }

    void outputPortConnected(const SelfComponentOutputPort outputPort,
                             const ConstInputPort inputPort)
    {
        this->_userObj()._outputPortConnected(outputPort, inputPort);
    }

    void graphIsConfigured()
    {
        this->_userObj()._graphIsConfigured();
    }

    bool consume()
    {
        return this->_userObj()._consume();
    }

protected:
    /*
     * Builds a user component from the self component wrapper
     * `selfComp`, using `logTag` as the tag prefix of the
     * provided logger.
     */
    explicit UserComponent(const SelfCompT selfComp, const std::string& logTag)
        : _mLogger {selfComp, logTag},
          _mSelfComp {selfComp}
    {
        _mLogger.setCtxField("comp-name", selfComp.name());
    }

    /*
     * Override to implement the query method of this component class.
     *
     * The query method receives the self component class wrapper
     * `selfCompCls`, the private query executor `privQueryExec`, the
     * query object `object`, the query parameters `params`, and the
     * custom query data `queryData`, and returns the query results.
     *
     * This default version throws `UnknownObject`.
     *
     * Yours may throw:
     *
     * • `Error`
     * • `MemoryError`
     * • `TryAgain`
     * • `UnknownObject`
     */
    [[noreturn]] static Value::Shared _query(SelfComponentClass selfCompCls __attribute__((unused)),
                                             PrivateQueryExecutor privQueryExec
                                             __attribute__((unused)),
                                             bt2c::CStringView object __attribute__((unused)),
                                             ConstValue params __attribute__((unused)),
                                             QueryDataT *queryData __attribute__((unused)))
    {
        throw UnknownObject {};
    }

    /*
     * Override to implement the “get supported Message Interchange
     * Protocol versions” method of this component class.
     *
     * The method receives the self component class wrapper
     * `selfCompCls`, the initialization parameters `params`, the
     * custom initialization data `initData`, and the logging level
     * `loggingLevel`, and must add the supported version ranges
     * to `ranges`.
     *
     * This default version adds the range from the
     * `minSupportedMipVersion` to the `maxSupportedMipVersion` static
     * members of your component class to `ranges`.
     *
     * Yours may throw:
     *
     * • `Error`
     * • `MemoryError`
     */
    static void _getSupportedMipVersions(SelfComponentClass selfCompCls __attribute__((unused)),
                                         ConstMapValue params __attribute__((unused)),
                                         InitDataT *initData __attribute__((unused)),
                                         LoggingLevel loggingLevel __attribute__((unused)),
                                         const UnsignedIntegerRangeSet ranges)
    {
        ranges.addRange(UserComponentT::minSupportedMipVersion,
                        UserComponentT::maxSupportedMipVersion);
    }

    /*
     * Override to implement the “input port connected” method of this
     * component class (filter or sink component class only), where
     * `inputPort` is the input port of this component and `outputPort`
     * is the connected output port.
     *
     * Yours may throw:
     *
     * • `Error`
     * • `MemoryError`
     */
    void _inputPortConnected(SelfComponentInputPort inputPort __attribute__((unused)),
                             ConstOutputPort outputPort __attribute__((unused)))
    {
    }

    /*
     * Override to implement the “output port connected” method of this
     * component class (source or filter component class only), where
     * `outputPort` is the output port of this component and `inputPort`
     * is the connected input port.
     *
     * Yours may throw:
     *
     * • `Error`
     * • `MemoryError`
     */
    void _outputPortConnected(SelfComponentOutputPort outputPort __attribute__((unused)),
                              ConstInputPort inputPort __attribute__((unused)))
    {
    }

    /*
     * Override to implement the “graph is configured” method of this
     * component class (sink component class only).
     *
     * You may now throw anything.
     */
    void _graphIsConfigured()
    {
    }

    /*
     * Returns the name of this component.
     */
    bt2c::CStringView _name() const noexcept
    {
        return _mSelfComp.name();
    }

    /*
     * Returns the logging level of this component.
     */
    LoggingLevel _loggingLevel() const noexcept
    {
        return _mSelfComp.loggingLevel();
    }

    /*
     * Returns the effective MIP version of the trace processing graph
     * which contains this component.
     */
    std::uint64_t _graphMipVersion() const noexcept
    {
        return _mSelfComp.graphMipVersion();
    }

    /*
     * Creates and returns a new, default trace class from
     * this component.
     *
     * May throw `MemoryError`.
     */
    TraceClass::Shared _createTraceClass() const
    {
        return _mSelfComp.createTraceClass();
    }

    /*
     * Creates and returns a new, default clock class from
     * this component.
     *
     * May throw `MemoryError`.
     */
    ClockClass::Shared _createClockClass() const
    {
        return _mSelfComp.createClockClass();
    }

    /*
     * Returns the corresponding self component wrapper.
     */
    SelfCompT _selfComponent() noexcept
    {
        return _mSelfComp;
    }

    /*
     * Forwards to bt_self_component_filter_add_input_port() or
     * bt_self_component_sink_add_input_port() for this component
     * (filter or sink component class only) to add an input port named
     * `name` having the custom data `data`.
     *
     * Returns the created port.
     */
    template <typename DataT>
    SelfComponentInputPort _addInputPort(const bt2c::CStringView name, DataT& data)
    {
        return _mSelfComp.addInputPort(name, data);
    }

    /*
     * Forwards to bt_self_component_filter_add_input_port() or
     * bt_self_component_sink_add_input_port() for this component
     * (filter or sink component class only) to add an input port
     * named `name`.
     *
     * Returns the created port.
     */
    SelfComponentInputPort _addInputPort(const bt2c::CStringView name)
    {
        return _mSelfComp.addInputPort(name);
    }

    /*
     * Returns the input ports (filter or sink component class only).
     */
    auto _inputPorts() noexcept
    {
        return _mSelfComp.inputPorts();
    }

    /*
     * Forwards to bt_self_component_source_add_output_port() or
     * bt_self_component_filter_add_output_port() for this component
     * (source or filter component class only) to add an output port
     * named `name` having the custom data `data`.
     *
     * Returns the created port.
     */
    template <typename DataT>
    SelfComponentOutputPort _addOutputPort(const bt2c::CStringView name, DataT& data)
    {
        return _mSelfComp.addOutputPort(name, data);
    }

    /*
     * Forwards to bt_self_component_source_add_output_port() or
     * bt_self_component_filter_add_output_port() for this component
     * (source or filter component class only) to add an output port
     * named `name`.
     *
     * Returns the created port.
     */
    SelfComponentOutputPort _addOutputPort(const bt2c::CStringView name)
    {
        return _mSelfComp.addOutputPort(name);
    }

    /*
     * Returns the output ports (source or filter component class only).
     */
    auto _outputPorts() noexcept
    {
        return _mSelfComp.outputPorts();
    }

    /*
     * Creates and returns a message iterator on the input port `port`
     * from this component (sink component class only).
     */
    bt2::MessageIterator::Shared _createMessageIterator(const SelfComponentInputPort port)
    {
        return _mSelfComp.createMessageIterator(port);
    }

    /*
     * Dedicated logger.
     *
     * Because it's named `_mLogger`, you can use the BT_CPPLOG*()
     * macros within your methods, for example:
     *
     *     BT_CPPLOGI("Initializing `{}` component with {} threads.",
     *                this->_name(), threadCount);
     */
    bt2c::Logger _mLogger;

private:
    UserComponentT& _userObj() noexcept
    {
        return static_cast<UserComponentT&>(*this);
    }

    SelfCompT _mSelfComp;
};

/*
 * Base class of a user source component class `UserComponentT` (CRTP).
 *
 * See the C++ component class development usage section of
 * `src/cpp-common/bt2/README.adoc` to learn about the requirements of
 * this base class.
 *
 * Template parameters:
 *
 * `UserComponentT`:
 *     Your component class (CRTP).
 *
 * `UserMessageIteratorT`:
 *     Your message iterator class, which must
 *     inherit `bt2::UserMessageIterator`.
 *
 * `InitDataT`:
 *     Type of the initialization data of which your constructor
 *     parameter points to, or `void` if your constructor has no
 *     such parameter.
 *
 * `QueryDataT`:
 *     Type of the query data of which your query method parameter
 *     points to.
 */
template <typename UserComponentT, typename UserMessageIteratorT, typename InitDataT = void,
          typename QueryDataT = void>
using UserSourceComponent =
    UserComponent<UserComponentT, SelfSourceComponent, UserMessageIteratorT, InitDataT, QueryDataT>;

/*
 * Base class of a user filter component class `UserComponentT` (CRTP).
 *
 * See the C++ component class development usage section of
 * `src/cpp-common/bt2/README.adoc` to learn about the requirements of
 * this base class.
 *
 * Template parameters:
 *
 * `UserComponentT`:
 *     Your component class (CRTP).
 *
 * `UserMessageIteratorT`:
 *     Your message iterator class, which must
 *     inherit `bt2::UserMessageIterator`.
 *
 * `InitDataT`:
 *     Type of the initialization data of which your constructor
 *     parameter points to, or `void` if your constructor has no
 *     such parameter.
 *
 * `QueryDataT`:
 *     Type of the query data of which your query method parameter
 *     points to.
 */
template <typename UserComponentT, typename UserMessageIteratorT, typename InitDataT = void,
          typename QueryDataT = void>
using UserFilterComponent =
    UserComponent<UserComponentT, SelfFilterComponent, UserMessageIteratorT, InitDataT, QueryDataT>;

/*
 * Base class of a user sink component class `UserComponentT` (CRTP).
 *
 * See the C++ component class development usage section of
 * `src/cpp-common/bt2/README.adoc` to learn about the requirements of
 * this base class.
 *
 * Template parameters:
 *
 * `UserComponentT`:
 *     Your component class (CRTP).
 *
 * `InitDataT`:
 *     Type of the initialization data of which your constructor
 *     parameter points to, or `void` if your constructor has no
 *     such parameter.
 *
 * `QueryDataT`:
 *     Type of the query data of which your query method parameter
 *     points to.
 */
template <typename UserComponentT, typename InitDataT = void, typename QueryDataT = void>
using UserSinkComponent =
    UserComponent<UserComponentT, SelfSinkComponent, void, InitDataT, QueryDataT>;

/*
 * Base class of a user message iterator class `UserMessageIteratorT`
 * (CRTP), where `UserComponentT` is your component class.
 *
 * See the C++ component class development usage section of
 * `src/cpp-common/bt2/README.adoc` to learn about the requirements of
 * this base class.
 *
 * NOTE: The individual _create*() methods of this class aren't
 * documented yet, but they're straightforward to understand if you
 * already know the libbabeltrace2 C API.
 */
template <typename UserMessageIteratorT, typename UserComponentT>
class UserMessageIterator
{
private:
    /* Avoid `-Wshadow` error on GCC, conflicting with `bt2::Error` */
    BT_DIAG_PUSH
    BT_DIAG_IGNORE_SHADOW

    /* Type of `_mExcToThrowType` */
    enum class _ExcToThrowType
    {
        None,
        Error,
        MemError,
    };

    BT_DIAG_POP

protected:
    /*
     * Builds a user message iterator from the self message iterator
     * wrapper `selfMsgIter`, using `logTagSuffix` as the tag suffix of
     * the provided logger.
     */
    explicit UserMessageIterator(const SelfMessageIterator selfMsgIter,
                                 const std::string& logTagSuffix)
        : _mSelfMsgIter {selfMsgIter},
          _mLogger {selfMsgIter,
                    fmt::format("{}/{}", this->_component()._mLogger.tag(), logTagSuffix)}
    {
        _mLogger.setCtxField("comp-name", this->_component()._name());
    }

public:
    void next(ConstMessageArray& messages)
    {
        /* Any saved error? Now is the time to throw */
        if (G_UNLIKELY(_mExcToThrowType != _ExcToThrowType::None)) {
            /* Move `_mSavedLibError`, if any, as current thread error */
            if (_mSavedLibError) {
                bt_current_thread_move_error(_mSavedLibError.release());
            }

            /* Throw the corresponding exception */
            if (_mExcToThrowType == _ExcToThrowType::Error) {
                throw Error {};
            } else {
                BT_ASSERT(_mExcToThrowType == _ExcToThrowType::MemError);
                throw MemoryError {};
            }
        }

        /*
         * When catching some exception below, if our message array
         * isn't empty, then return immediately before throwing to
         * provide those messages to downstream.
         *
         * When catching an error, also save the current thread error,
         * if any, so that we can restore it later (see the beginning of
         * this method).
         */
        BT_ASSERT_DBG(_mExcToThrowType == _ExcToThrowType::None);

        try {
            this->_userObj()._next(messages);

            /* We're done: everything below is exception handling */
            return;
        } catch (const TryAgain&) {
            if (messages.isEmpty()) {
                throw;
            }
        } catch (const std::bad_alloc&) {
            if (messages.isEmpty()) {
                throw;
            }

            _mExcToThrowType = _ExcToThrowType::MemError;
        } catch (const Error&) {
            if (messages.isEmpty()) {
                throw;
            }

            _mExcToThrowType = _ExcToThrowType::Error;
        }

        if (_mExcToThrowType != _ExcToThrowType::None) {
            BT_CPPLOGE(
                "An error occurred, but there are {} messages to return: delaying the error reporting.",
                messages.length());
            BT_ASSERT(!_mSavedLibError);
            _mSavedLibError.reset(bt_current_thread_take_error());
        }
    }

    bool canSeekBeginning()
    {
        this->_resetError();
        return this->_userObj()._canSeekBeginning();
    }

    void seekBeginning()
    {
        this->_resetError();
        return this->_userObj()._seekBeginning();
    }

    bool canSeekNsFromOrigin(const std::int64_t nsFromOrigin)
    {
        this->_resetError();
        return this->_userObj()._canSeekNsFromOrigin(nsFromOrigin);
    }

    void seekNsFromOrigin(const std::int64_t nsFromOrigin)
    {
        this->_resetError();
        this->_userObj()._seekNsFromOrigin(nsFromOrigin);
    }

protected:
    /*
     * Override to implement the “can seek beginning?” method of this
     * message iterator class, returning true if this message iterator
     * can seek its beginning.
     *
     * This default version returns false.
     *
     * Yours may throw:
     *
     * • `Error`
     * • `MemoryError`
     * • `TryAgain`
     */
    bool _canSeekBeginning() noexcept
    {
        return false;
    }

    /*
     * Override to implement the “seek beginning” method of this message
     * iterator class.
     *
     * You may throw:
     *
     * • `Error`
     * • `MemoryError`
     * • `TryAgain`
     */
    void _seekBeginning() noexcept
    {
    }

    /*
     * Override to implement the “can seek ns from origin?” method of
     * this message iterator class, returning true if this message
     * iterator can seek `nsFromOrigin` ns from its clock origin.
     *
     * This default version returns false.
     *
     * Yours may throw:
     *
     * • `Error`
     * • `MemoryError`
     * • `TryAgain`
     */
    bool _canSeekNsFromOrigin(std::int64_t nsFromOrigin __attribute__((unused))) noexcept
    {
        return false;
    }

    /*
     * Override to implement the “seek ns from origin” method of this
     * message iterator class, seeking `nsFromOrigin` nanoseconds from
     * the clock origin.
     *
     * You may throw:
     *
     * • `Error`
     * • `MemoryError`
     * • `TryAgain`
     */
    void _seekNsFromOrigin(std::int64_t nsFromOrigin __attribute__((unused))) noexcept
    {
    }

    MessageIterator::Shared _createMessageIterator(const SelfComponentInputPort port)
    {
        return _mSelfMsgIter.createMessageIterator(port);
    }

    StreamBeginningMessage::Shared _createStreamBeginningMessage(const ConstStream stream) const
    {
        return _mSelfMsgIter.createStreamBeginningMessage(stream);
    }

    StreamEndMessage::Shared _createStreamEndMessage(const ConstStream stream) const
    {
        return _mSelfMsgIter.createStreamEndMessage(stream);
    }

    EventMessage::Shared _createEventMessage(const ConstEventClass eventCls,
                                             const ConstStream stream) const
    {
        return _mSelfMsgIter.createEventMessage(eventCls, stream);
    }

    EventMessage::Shared _createEventMessage(const ConstEventClass eventCls,
                                             const ConstStream stream,
                                             const std::uint64_t clockSnapshotValue) const
    {
        return _mSelfMsgIter.createEventMessage(eventCls, stream, clockSnapshotValue);
    }

    EventMessage::Shared _createEventMessage(const ConstEventClass eventCls,
                                             const ConstPacket packet) const
    {
        return _mSelfMsgIter.createEventMessage(eventCls, packet);
    }

    EventMessage::Shared _createEventMessage(const ConstEventClass eventCls,
                                             const ConstPacket packet,
                                             const std::uint64_t clockSnapshotValue) const
    {
        return _mSelfMsgIter.createEventMessage(eventCls, packet, clockSnapshotValue);
    }

    PacketBeginningMessage::Shared _createPacketBeginningMessage(const ConstPacket packet) const
    {
        return _mSelfMsgIter.createPacketBeginningMessage(packet);
    }

    PacketBeginningMessage::Shared
    _createPacketBeginningMessage(const ConstPacket packet,
                                  const std::uint64_t clockSnapshotValue) const
    {
        return _mSelfMsgIter.createPacketBeginningMessage(packet, clockSnapshotValue);
    }

    PacketEndMessage::Shared _createPacketEndMessage(const ConstPacket packet) const
    {
        return _mSelfMsgIter.createPacketEndMessage(packet);
    }

    PacketEndMessage::Shared _createPacketEndMessage(const ConstPacket packet,
                                                     const std::uint64_t clockSnapshotValue) const
    {
        return _mSelfMsgIter.createPacketEndMessage(packet, clockSnapshotValue);
    }

    DiscardedEventsMessage::Shared _createDiscardedEventsMessage(const ConstStream stream) const
    {
        return _mSelfMsgIter.createDiscardedEventsMessage(stream);
    }

    DiscardedEventsMessage::Shared
    _createDiscardedEventsMessage(const ConstStream stream,
                                  const std::uint64_t beginningClockSnapshotValue,
                                  const std::uint64_t endClockSnapshotValue) const
    {
        return _mSelfMsgIter.createDiscardedEventsMessage(stream, beginningClockSnapshotValue,
                                                          endClockSnapshotValue);
    }

    DiscardedPacketsMessage::Shared _createDiscardedPacketsMessage(const ConstStream stream) const
    {
        return _mSelfMsgIter.createDiscardedPacketsMessage(stream);
    }

    DiscardedPacketsMessage::Shared
    _createDiscardedPacketsMessage(const ConstStream stream,
                                   const std::uint64_t beginningClockSnapshotValue,
                                   const std::uint64_t endClockSnapshotValue) const
    {
        return _mSelfMsgIter.createDiscardedPacketsMessage(stream, beginningClockSnapshotValue,
                                                           endClockSnapshotValue);
    }

    MessageIteratorInactivityMessage::Shared
    _createMessageIteratorInactivityMessage(const ConstClockClass clockClass,
                                            const std::uint64_t clockSnapshotValue) const
    {
        return _mSelfMsgIter.createMessageIteratorInactivityMessage(clockClass, clockSnapshotValue);
    }

    /*
     * Returns the component (an instance of your own C++ component
     * class) of this message iterator.
     */
    UserComponentT& _component() noexcept
    {
        return _mSelfMsgIter.component().template data<UserComponentT>();
    }

    /*
     * Returns the corresponding self message iterator wrapper.
     */
    SelfMessageIterator _selfMessageIterator() noexcept
    {
        return _mSelfMsgIter;
    }

    /*
     * Returns the output port.
     */
    SelfComponentOutputPort _port() noexcept
    {
        return _mSelfMsgIter.port();
    }

    /*
     * Returns whether or not this message iterator is interrupted.
     */
    bool _isInterrupted() const noexcept
    {
        return _mSelfMsgIter.isInterrupted();
    }

    /*
     * Returns the effective MIP version of the trace processing graph
     * which contains the component of this message iterator.
     */
    std::uint64_t _graphMipVersion() const noexcept
    {
        return _mSelfMsgIter.graphMipVersion();
    }

private:
    UserMessageIteratorT& _userObj() noexcept
    {
        return static_cast<UserMessageIteratorT&>(*this);
    }

    void _resetError() noexcept
    {
        _mExcToThrowType = _ExcToThrowType::None;
        _mSavedLibError.reset();
    }

    SelfMessageIterator _mSelfMsgIter;

    /*
     * next() may accumulate messages, and then catch an error before
     * returning. In that case, it saves the error of the current thread
     * here so that it can return its accumulated messages and throw the
     * next time.
     *
     * It also saves the type of the exception to throw the next time.
     */
    _ExcToThrowType _mExcToThrowType = _ExcToThrowType::None;

    struct LibErrorDeleter final
    {
        void operator()(const bt_error * const error) const noexcept
        {
            bt_error_release(error);
        }
    };

    std::unique_ptr<const bt_error, LibErrorDeleter> _mSavedLibError;

protected:
    /*
     * Dedicated logger.
     *
     * Because it's named `_mLogger`, you can use the BT_CPPLOG*()
     * macros within your methods, for example:
     *
     *     BT_CPPLOGE_APPEND_CAUSE_AND_THROW(bt2::Error,
     *                                       "Failed to connect to the database @ `{}`.",
     *                                       dbUri);
     */
    bt2c::Logger _mLogger;
};

namespace internal {

template <typename CompClsBridgeT, typename LibSpecCompClsPtrT, typename AsCompClsFuncT,
          typename SetInitMethodFuncT, typename SetFinalizeMethodFuncT,
          typename SetGetSupportedMipVersionsMethodFuncT, typename SetQueryMethodFuncT>
void setCompClsCommonProps(
    LibSpecCompClsPtrT * const libSpecCompClsPtr, const bt2c::CStringView descr,
    const bt2c::CStringView help, AsCompClsFuncT&& asCompClsFunc,
    SetInitMethodFuncT&& setInitMethodFunc, SetFinalizeMethodFuncT&& setFinalizeMethodFunc,
    SetGetSupportedMipVersionsMethodFuncT&& setGetSupportedMipVersionsMethodFunc,
    SetQueryMethodFuncT&& setQueryMethodFunc)
{
    const auto libCompClsPtr = asCompClsFunc(libSpecCompClsPtr);

    if (descr) {
        const auto status = bt_component_class_set_description(libCompClsPtr, descr);

        if (status == BT_COMPONENT_CLASS_SET_DESCRIPTION_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }
    }

    if (help) {
        if (bt_component_class_set_help(libCompClsPtr, help) ==
            BT_COMPONENT_CLASS_SET_HELP_STATUS_MEMORY_ERROR) {
            throw MemoryError {};
        }
    }

    {
        const auto status = setInitMethodFunc(libSpecCompClsPtr, CompClsBridgeT::init);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }

    {
        const auto status = setFinalizeMethodFunc(libSpecCompClsPtr, CompClsBridgeT::finalize);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }

    {
        const auto status = setGetSupportedMipVersionsMethodFunc(
            libSpecCompClsPtr, CompClsBridgeT::getSupportedMipVersions);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }

    {
        const auto status = setQueryMethodFunc(libSpecCompClsPtr, CompClsBridgeT::query);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }
}

template <typename MsgIterClsBridgeT>
bt_message_iterator_class *createLibMsgIterCls()
{
    const auto libMsgIterClsPtr = bt_message_iterator_class_create(MsgIterClsBridgeT::next);

    if (!libMsgIterClsPtr) {
        throw MemoryError {};
    }

    {
        const auto status = bt_message_iterator_class_set_initialize_method(
            libMsgIterClsPtr, MsgIterClsBridgeT::init);

        BT_ASSERT(status == BT_MESSAGE_ITERATOR_CLASS_SET_METHOD_STATUS_OK);
    }

    {
        const auto status = bt_message_iterator_class_set_finalize_method(
            libMsgIterClsPtr, MsgIterClsBridgeT::finalize);

        BT_ASSERT(status == BT_MESSAGE_ITERATOR_CLASS_SET_METHOD_STATUS_OK);
    }

    {
        const auto status = bt_message_iterator_class_set_seek_beginning_methods(
            libMsgIterClsPtr, MsgIterClsBridgeT::seekBeginning,
            MsgIterClsBridgeT::canSeekBeginning);

        BT_ASSERT(status == BT_MESSAGE_ITERATOR_CLASS_SET_METHOD_STATUS_OK);
    }

    {
        const auto status = bt_message_iterator_class_set_seek_ns_from_origin_methods(
            libMsgIterClsPtr, MsgIterClsBridgeT::seekNsFromOrigin,
            MsgIterClsBridgeT::canSeekNsFromOrigin);

        BT_ASSERT(status == BT_MESSAGE_ITERATOR_CLASS_SET_METHOD_STATUS_OK);
    }

    return libMsgIterClsPtr;
}

template <typename UserComponentT>
bt_component_class_source *createSourceCompCls(const bt2c::CStringView name,
                                               const bt2c::CStringView description,
                                               const bt2c::CStringView help)
{
    static_assert(std::is_base_of_v<
                      UserSourceComponent<UserComponentT, typename UserComponentT::MessageIterator,
                                          typename UserComponentT::InitData,
                                          typename UserComponentT::QueryData>,
                      UserComponentT>,
                  "`UserComponentT` inherits `UserSourceComponent`");

    using CompClsBridge = internal::SrcCompClsBridge<UserComponentT>;
    using MsgIterClsBridge = internal::MsgIterClsBridge<typename UserComponentT::MessageIterator>;

    const auto libMsgIterClsPtr = createLibMsgIterCls<MsgIterClsBridge>();
    const auto libCompClsPtr = bt_component_class_source_create(name, libMsgIterClsPtr);

    bt_message_iterator_class_put_ref(libMsgIterClsPtr);

    if (!libCompClsPtr) {
        throw MemoryError {};
    }

    setCompClsCommonProps<CompClsBridge>(
        libCompClsPtr, description, help, bt_component_class_source_as_component_class,
        bt_component_class_source_set_initialize_method,
        bt_component_class_source_set_finalize_method,
        bt_component_class_source_set_get_supported_mip_versions_method,
        bt_component_class_source_set_query_method);

    {
        const auto status = bt_component_class_source_set_output_port_connected_method(
            libCompClsPtr, CompClsBridge::outputPortConnected);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }

    return libCompClsPtr;
}

template <typename UserComponentT>
bt_component_class_filter *createFilterCompCls(const bt2c::CStringView name,
                                               const bt2c::CStringView description,
                                               const bt2c::CStringView help)
{
    static_assert(std::is_base_of_v<
                      UserFilterComponent<UserComponentT, typename UserComponentT::MessageIterator,
                                          typename UserComponentT::InitData,
                                          typename UserComponentT::QueryData>,
                      UserComponentT>,
                  "`UserComponentT` inherits `UserFilterComponent`");

    using CompClsBridge = internal::FltCompClsBridge<UserComponentT>;
    using MsgIterClsBridge = internal::MsgIterClsBridge<typename UserComponentT::MessageIterator>;

    const auto libMsgIterClsPtr = createLibMsgIterCls<MsgIterClsBridge>();
    const auto libCompClsPtr = bt_component_class_filter_create(name, libMsgIterClsPtr);

    bt_message_iterator_class_put_ref(libMsgIterClsPtr);

    if (!libCompClsPtr) {
        throw MemoryError {};
    }

    setCompClsCommonProps<CompClsBridge>(
        libCompClsPtr, description, help, bt_component_class_filter_as_component_class,
        bt_component_class_filter_set_initialize_method,
        bt_component_class_filter_set_finalize_method,
        bt_component_class_filter_set_get_supported_mip_versions_method,
        bt_component_class_filter_set_query_method);

    {
        const auto status = bt_component_class_filter_set_input_port_connected_method(
            libCompClsPtr, CompClsBridge::inputPortConnected);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }

    {
        const auto status = bt_component_class_filter_set_output_port_connected_method(
            libCompClsPtr, CompClsBridge::outputPortConnected);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }

    return libCompClsPtr;
}

template <typename UserComponentT>
bt_component_class_sink *createSinkCompCls(const bt2c::CStringView name,
                                           const bt2c::CStringView description,
                                           const bt2c::CStringView help)
{
    static_assert(
        std::is_base_of_v<UserSinkComponent<UserComponentT, typename UserComponentT::InitData,
                                            typename UserComponentT::QueryData>,
                          UserComponentT>,
        "`UserComponentT` inherits `UserSinkComponent`");

    using CompClsBridge = internal::SinkCompClsBridge<UserComponentT>;

    const auto libCompClsPtr = bt_component_class_sink_create(name, CompClsBridge::consume);

    if (!libCompClsPtr) {
        throw MemoryError {};
    }

    setCompClsCommonProps<CompClsBridge>(
        libCompClsPtr, description, help, bt_component_class_sink_as_component_class,
        bt_component_class_sink_set_initialize_method, bt_component_class_sink_set_finalize_method,
        bt_component_class_sink_set_get_supported_mip_versions_method,
        bt_component_class_sink_set_query_method);

    {
        const auto status = bt_component_class_sink_set_graph_is_configured_method(
            libCompClsPtr, CompClsBridge::graphIsConfigured);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }

    {
        const auto status = bt_component_class_sink_set_input_port_connected_method(
            libCompClsPtr, CompClsBridge::inputPortConnected);

        BT_ASSERT(status == BT_COMPONENT_CLASS_SET_METHOD_STATUS_OK);
    }

    return libCompClsPtr;
}

} /* namespace internal */

/*
 * Creates a libbabeltrace2 component class named `name` from the C++
 * component class `UserComponentT`, and returns a wrapper of it.
 *
 * `UserComponentT` must inherit `bt2::UserSourceComponent`,
 * `bt2::UserFilterComponent`, or `bt2::UserSinkComponent`.
 *
 * `description` and `help` are the description and help text of the
 * component class to create, or `nullptr` to not set any description or
 * help text.
 *
 * This version ignores the static `name`, `description`, and `help`
 * members of `UserComponentT`, if any.
 */
template <typename UserComponentT>
auto createComponentClass(const bt2c::CStringView name, const bt2c::CStringView description = {},
                          const bt2c::CStringView help = {})
{
    if constexpr (UserComponentT::type() == ComponentClassType::Source) {
        return SourceComponentClass::Shared::createWithoutRef(
            internal::createSourceCompCls<UserComponentT>(name, description, help));
    } else if constexpr (UserComponentT::type() == ComponentClassType::Filter) {
        return FilterComponentClass::Shared::createWithoutRef(
            internal::createFilterCompCls<UserComponentT>(name, description, help));
    } else {
        static_assert(UserComponentT::type() == ComponentClassType::Sink);
        return SinkComponentClass::Shared::createWithoutRef(
            internal::createSinkCompCls<UserComponentT>(name, description, help));
    }
}

/*
 * Creates a libbabeltrace2 component class from the C++ component class
 * `UserComponentT`, and returns a wrapper of it.
 *
 * `UserComponentT` must inherit `bt2::UserSourceComponent`,
 * `bt2::UserFilterComponent`, or `bt2::UserSinkComponent`.
 *
 * The name, description, and help text of the created component
 * class are the static `name`, `description`, and `help` members
 * of `UserComponentT`.
 */
template <typename UserComponentT>
auto createComponentClass()
{
    return createComponentClass<UserComponentT>(UserComponentT::name, UserComponentT::description,
                                                UserComponentT::help);
}

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_COMPONENT_CLASS_DEV_HPP */
