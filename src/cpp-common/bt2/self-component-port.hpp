/*
 * Copyright (c) 2023 Philippe Proulx <pproulx@efficios.com>
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef BABELTRACE_CPP_COMMON_BT2_SELF_COMPONENT_PORT_HPP
#define BABELTRACE_CPP_COMMON_BT2_SELF_COMPONENT_PORT_HPP

#include <cstdint>
#include <type_traits>

#include <babeltrace2/babeltrace.h>

#include "logging.hpp"

#include "cpp-common/bt2c/c-string-view.hpp"

#include "borrowed-object-iterator.hpp"
#include "borrowed-object.hpp"
#include "component-port.hpp"
#include "internal/utils.hpp"
#include "message-iterator.hpp"

namespace bt2 {

class SelfSourceComponent;
class SelfFilterComponent;
class SelfSinkComponent;

class SelfComponent final : public BorrowedObject<bt_self_component>
{
public:
    explicit SelfComponent(const LibObjPtr libObjPtr) noexcept
        : BorrowedObject {libObjPtr}
    {
    }

    explicit SelfComponent(bt_self_component_source * const libObjPtr) noexcept
        : BorrowedObject {bt_self_component_source_as_self_component(libObjPtr)}
    {
    }

    explicit SelfComponent(bt_self_component_filter * const libObjPtr) noexcept
        : BorrowedObject {bt_self_component_filter_as_self_component(libObjPtr)}
    {
    }

    explicit SelfComponent(bt_self_component_sink * const libObjPtr) noexcept
        : BorrowedObject {bt_self_component_sink_as_self_component(libObjPtr)}
    {
    }

    /* Not `explicit` to make them behave like copy constructors */
    SelfComponent(SelfSourceComponent other) noexcept;
    SelfComponent(SelfFilterComponent other) noexcept;
    SelfComponent(SelfSinkComponent other) noexcept;

    ConstComponent asConstComponent() const noexcept
    {
        return ConstComponent {bt_self_component_as_component(this->libObjPtr())};
    }

    bool isSource() const noexcept
    {
        return this->asConstComponent().isSource();
    }

    bool isFilter() const noexcept
    {
        return this->asConstComponent().isFilter();
    }

    bool isSink() const noexcept
    {
        return this->asConstComponent().isSink();
    }

    bt2c::CStringView name() const noexcept
    {
        return this->asConstComponent().name();
    }

    LoggingLevel loggingLevel() const noexcept
    {
        return this->asConstComponent().loggingLevel();
    }

    std::uint64_t graphMipVersion() const noexcept
    {
        return bt_self_component_get_graph_mip_version(this->libObjPtr());
    }

    template <typename T>
    T& data() const noexcept
    {
        return *static_cast<T *>(bt_self_component_get_data(this->libObjPtr()));
    }

    template <typename T>
    SelfComponent data(T& obj) const noexcept
    {
        bt_self_component_set_data(this->libObjPtr(),
                                   const_cast<void *>(static_cast<const void *>(&obj)));
        return *this;
    }

    TraceClass::Shared createTraceClass() const
    {
        return internal::sharedFromCreatedObjPtr<TraceClass>(
            bt_trace_class_create(this->libObjPtr()));
    }

    ClockClass::Shared createClockClass() const
    {
        return internal::sharedFromCreatedObjPtr<ClockClass>(
            bt_clock_class_create(this->libObjPtr()));
    }
};

/*
 * Wraps a self component port (input or output).
 *
 * Template for:
 *
 * • `SelfComponentInputPort`
 * • `SelfComponentOutputPort`
 *
 * `LibSelfCompPortT` is the libbabeltrace2 self component port type,
 * one of:
 *
 * • `bt_self_component_port_input`
 * • `bt_self_component_port_output`
 *
 * `LibPortT` is the libbabeltrace2 port type, one of:
 *
 * • `const bt_port_input`
 * • `const bt_port_output`
 */
template <typename LibSelfCompPortT, typename LibPortT>
class SelfComponentPort final : public BorrowedObject<LibSelfCompPortT>
{
private:
    static constexpr auto _isInput = std::is_same_v<LibSelfCompPortT, bt_self_component_port_input>;

public:
    explicit SelfComponentPort(LibSelfCompPortT * const libObjPtr) noexcept
        : BorrowedObject<LibSelfCompPortT> {libObjPtr}
    {
    }

    ConstPort<LibPortT> asConstPort() const noexcept
    {
        if constexpr (_isInput) {
            return ConstPort<LibPortT> {
                bt_self_component_port_input_as_port_input(this->libObjPtr())};
        } else {
            return ConstPort<LibPortT> {
                bt_self_component_port_output_as_port_output(this->libObjPtr())};
        }
    }

    bt2c::CStringView name() const noexcept
    {
        return this->asConstPort().name();
    }

    bool isConnected() const noexcept
    {
        return this->asConstPort().isConnected();
    }

    SelfComponent component() const noexcept
    {
        return SelfComponent {bt_self_component_port_borrow_component(this->_libSelfCompPortPtr())};
    }

    template <typename T>
    T& data() const noexcept
    {
        return *static_cast<T *>(bt_self_component_port_get_data(this->_libSelfCompPortPtr()));
    }

private:
    bt_self_component_port *_libSelfCompPortPtr() const noexcept
    {
        if constexpr (_isInput) {
            return bt_self_component_port_input_as_self_component_port(this->libObjPtr());
        } else {
            return bt_self_component_port_output_as_self_component_port(this->libObjPtr());
        }
    }
};

using SelfComponentInputPort = SelfComponentPort<bt_self_component_port_input, const bt_port_input>;

using SelfComponentOutputPort =
    SelfComponentPort<bt_self_component_port_output, const bt_port_output>;

namespace internal {

/*
 * Wraps a self component (source, filter, or sink).
 *
 * Base of:
 *
 * • `SelfSourceComponent`
 * • `SelfFilterComponent`
 * • `SelfSinkComponent`
 */
template <typename LibObjT>
class SelfSpecificComponent : public BorrowedObject<LibObjT>
{
protected:
    explicit SelfSpecificComponent(LibObjT * const libObjPtr) noexcept
        : BorrowedObject<LibObjT> {libObjPtr}
    {
    }

    template <typename PortT, typename LibPortT, typename AddPortFuncT, typename DataT>
    PortT _addPort(const char * const name, DataT * const dataParam, AddPortFuncT&& func) const
    {
        LibPortT *libPortPtr;

        const auto status =
            func(this->libObjPtr(), name, const_cast<void *>(static_cast<const void *>(dataParam)),
                 &libPortPtr);

        switch (status) {
        case BT_SELF_COMPONENT_ADD_PORT_STATUS_OK:
            return PortT {libPortPtr};
        case BT_SELF_COMPONENT_ADD_PORT_STATUS_MEMORY_ERROR:
            throw MemoryError {};
        case BT_SELF_COMPONENT_ADD_PORT_STATUS_ERROR:
            throw Error {};
        default:
            bt_common_abort();
        }
    }

public:
    bt2c::CStringView name() const noexcept
    {
        return this->_selfComponent().name();
    }

    LoggingLevel loggingLevel() const noexcept
    {
        return this->_selfComponent().loggingLevel();
    }

    std::uint64_t graphMipVersion() const noexcept
    {
        return this->_selfComponent().graphMipVersion();
    }

    template <typename T>
    T& data() const noexcept
    {
        return this->_selfComponent().template data<T>();
    }

protected:
    SelfComponent _selfComponent() const noexcept
    {
        return SelfComponent {this->libObjPtr()};
    }
};

} /* namespace internal */

/*
 * Wraps a self component to access its input or output ports.
 *
 * Template for:
 *
 * • `SelfSourceComponent::OutputPorts`
 * • `SelfFilterComponent::InputPorts`
 * • `SelfFilterComponent::OutputPorts`
 * • `SelfSinkComponent::InputPorts`
 *
 * `LibSelfCompT` is the libbabeltrace2 self component type, one of:
 *
 * • `bt_self_component_source`
 * • `bt_self_component_filter`
 * • `bt_self_component_sink`
 *
 * `LibSelfCompPortT` is the libbabeltrace2 self component port type,
 * one of:
 *
 * • `bt_self_component_port_input`
 * • `bt_self_component_port_output`
 *
 * `LibPortT` is the libbabeltrace2 port type, one of:
 *
 * • `const bt_port_input`
 * • `const bt_port_output`
 *
 * `AsCompFuncV` is the libbabeltrace2 function which upcasts a
 * `LibSelfCompT` self component to a component, for example
 * bt_self_component_filter_as_component_filter().
 *
 * `PortCountFuncV` is the libbabeltrace2 function which returns the
 * number of ports of the component which `AsCompFuncV` returns, for
 * example bt_component_filter_get_input_port_count().
 *
 * `PortByIndexFuncV` is the libbabeltrace2 function which borrows a
 * self component port of a `LibSelfCompT` self component by index, for
 * example bt_self_component_filter_borrow_input_port_by_index().
 *
 * `PortByNameFuncV` is the libbabeltrace2 function which borrows a self
 * component port of a `LibSelfCompT` self component by name, for
 * example bt_self_component_filter_borrow_input_port_by_name().
 */
template <typename LibSelfCompT, typename LibSelfCompPortT, typename LibPortT, auto AsCompFuncV,
          auto PortCountFuncV, auto PortByIndexFuncV, auto PortByNameFuncV>
class SelfComponentPorts final : public BorrowedObject<LibSelfCompT>
{
public:
    using Port = SelfComponentPort<LibSelfCompPortT, LibPortT>;
    using Iterator = BorrowedObjectIterator<SelfComponentPorts>;

    explicit SelfComponentPorts(LibSelfCompT * const libObjPtr) noexcept
        : BorrowedObject<LibSelfCompT> {libObjPtr}
    {
    }

    std::uint64_t length() const noexcept
    {
        return PortCountFuncV(AsCompFuncV(this->libObjPtr()));
    }

    Port operator[](const std::uint64_t index) const noexcept
    {
        return Port {PortByIndexFuncV(this->libObjPtr(), index)};
    }

    Port operator[](const bt2c::CStringView name) const noexcept
    {
        return Port {PortByNameFuncV(this->libObjPtr(), name)};
    }

    Iterator begin() const noexcept
    {
        return Iterator {*this, 0};
    }

    Iterator end() const noexcept
    {
        return Iterator {*this, this->length()};
    }

    Port front() const noexcept
    {
        return (*this)[0];
    }

    Port back() const noexcept
    {
        return (*this)[this->length() - 1];
    }
};

class SelfSourceComponent final : public internal::SelfSpecificComponent<bt_self_component_source>
{
public:
    using OutputPorts =
        SelfComponentPorts<bt_self_component_source, bt_self_component_port_output,
                           const bt_port_output, bt_self_component_source_as_component_source,
                           bt_component_source_get_output_port_count,
                           bt_self_component_source_borrow_output_port_by_index,
                           bt_self_component_source_borrow_output_port_by_name>;

    explicit SelfSourceComponent(bt_self_component_source * const libObjPtr) noexcept
        : SelfSpecificComponent {libObjPtr}
    {
    }

    ConstSourceComponent asConstComponent() const noexcept
    {
        return ConstSourceComponent {
            bt_self_component_source_as_component_source(this->libObjPtr())};
    }

    using SelfSpecificComponent::data;

    template <typename T>
    SelfSourceComponent data(T& obj) const noexcept
    {
        this->_selfComponent().data(obj);
        return *this;
    }

    template <typename DataT>
    OutputPorts::Port addOutputPort(const bt2c::CStringView name, DataT& dataParam) const
    {
        return this->_addOutputPort(name, &dataParam);
    }

    OutputPorts::Port addOutputPort(const bt2c::CStringView name) const
    {
        return this->_addOutputPort<void>(name, nullptr);
    }

    OutputPorts outputPorts() const noexcept
    {
        return OutputPorts {this->libObjPtr()};
    }

private:
    template <typename DataT>
    OutputPorts::Port _addOutputPort(const char * const name, DataT * const dataParam) const
    {
        return this->_addPort<OutputPorts::Port, bt_self_component_port_output>(
            name, dataParam, bt_self_component_source_add_output_port);
    }
};

class SelfFilterComponent final : public internal::SelfSpecificComponent<bt_self_component_filter>
{
public:
    using InputPorts =
        SelfComponentPorts<bt_self_component_filter, bt_self_component_port_input,
                           const bt_port_input, bt_self_component_filter_as_component_filter,
                           bt_component_filter_get_input_port_count,
                           bt_self_component_filter_borrow_input_port_by_index,
                           bt_self_component_filter_borrow_input_port_by_name>;
    using OutputPorts =
        SelfComponentPorts<bt_self_component_filter, bt_self_component_port_output,
                           const bt_port_output, bt_self_component_filter_as_component_filter,
                           bt_component_filter_get_output_port_count,
                           bt_self_component_filter_borrow_output_port_by_index,
                           bt_self_component_filter_borrow_output_port_by_name>;

    explicit SelfFilterComponent(bt_self_component_filter * const libObjPtr) noexcept
        : SelfSpecificComponent {libObjPtr}
    {
    }

    ConstFilterComponent asConstComponent() const noexcept
    {
        return ConstFilterComponent {
            bt_self_component_filter_as_component_filter(this->libObjPtr())};
    }

    using SelfSpecificComponent::data;

    template <typename T>
    SelfFilterComponent data(T& obj) const noexcept
    {
        this->_selfComponent().data(obj);
        return *this;
    }

    template <typename DataT>
    InputPorts::Port addInputPort(const bt2c::CStringView name, DataT& dataParam) const
    {
        return this->_addInputPort(name, &dataParam);
    }

    InputPorts::Port addInputPort(const bt2c::CStringView name) const
    {
        return this->_addInputPort<void>(name, nullptr);
    }

    InputPorts inputPorts() const noexcept
    {
        return InputPorts {this->libObjPtr()};
    }

    template <typename DataT>
    OutputPorts::Port addOutputPort(const bt2c::CStringView name, DataT& dataParam) const
    {
        return this->_addOutputPort(name, &dataParam);
    }

    OutputPorts::Port addOutputPort(const bt2c::CStringView name) const
    {
        return this->_addOutputPort<void>(name, nullptr);
    }

    OutputPorts outputPorts() const noexcept
    {
        return OutputPorts {this->libObjPtr()};
    }

private:
    template <typename DataT>
    InputPorts::Port _addInputPort(const char * const name, DataT * const dataParam) const
    {
        return this->_addPort<InputPorts::Port, bt_self_component_port_input>(
            name, dataParam, bt_self_component_filter_add_input_port);
    }

    template <typename DataT>
    OutputPorts::Port _addOutputPort(const char * const name, DataT * const dataParam) const
    {
        return this->_addPort<OutputPorts::Port, bt_self_component_port_output>(
            name, dataParam, bt_self_component_filter_add_output_port);
    }
};

class SelfSinkComponent final : public internal::SelfSpecificComponent<bt_self_component_sink>
{
public:
    using InputPorts =
        SelfComponentPorts<bt_self_component_sink, bt_self_component_port_input,
                           const bt_port_input, bt_self_component_sink_as_component_sink,
                           bt_component_sink_get_input_port_count,
                           bt_self_component_sink_borrow_input_port_by_index,
                           bt_self_component_sink_borrow_input_port_by_name>;

    explicit SelfSinkComponent(bt_self_component_sink * const libObjPtr) noexcept
        : SelfSpecificComponent {libObjPtr}
    {
    }

    ConstSinkComponent asConstComponent() const noexcept
    {
        return ConstSinkComponent {bt_self_component_sink_as_component_sink(this->libObjPtr())};
    }

    using SelfSpecificComponent::data;

    template <typename T>
    SelfSinkComponent data(T& obj) const noexcept
    {
        this->_selfComponent().data(obj);
        return *this;
    }

    MessageIterator::Shared createMessageIterator(const InputPorts::Port port) const
    {
        bt_message_iterator *libMsgIterPtr = nullptr;

        const auto status = bt_message_iterator_create_from_sink_component(
            this->libObjPtr(), port.libObjPtr(), &libMsgIterPtr);

        switch (status) {
        case BT_MESSAGE_ITERATOR_CREATE_FROM_SINK_COMPONENT_STATUS_OK:
            return MessageIterator::Shared::createWithoutRef(libMsgIterPtr);
        case BT_MESSAGE_ITERATOR_CREATE_FROM_SINK_COMPONENT_STATUS_MEMORY_ERROR:
            throw MemoryError {};
        case BT_MESSAGE_ITERATOR_CREATE_FROM_SINK_COMPONENT_STATUS_ERROR:
            throw Error {};
        default:
            bt_common_abort();
        }
    }

    bool isInterrupted() const noexcept
    {
        return static_cast<bool>(bt_self_component_sink_is_interrupted(this->libObjPtr()));
    }

    template <typename DataT>
    InputPorts::Port addInputPort(const bt2c::CStringView name, DataT& dataParam) const
    {
        return this->_addInputPort(name, &dataParam);
    }

    InputPorts::Port addInputPort(const bt2c::CStringView name) const
    {
        return this->_addInputPort<void>(name, nullptr);
    }

    InputPorts inputPorts() const noexcept
    {
        return InputPorts {this->libObjPtr()};
    }

private:
    template <typename DataT>
    InputPorts::Port _addInputPort(const char * const name, DataT * const dataParam) const
    {
        return this->_addPort<InputPorts::Port, bt_self_component_port_input>(
            name, dataParam, bt_self_component_sink_add_input_port);
    }
};

inline SelfComponent::SelfComponent(const SelfSourceComponent other) noexcept
    : SelfComponent {other.libObjPtr()}
{
}

inline SelfComponent::SelfComponent(const SelfFilterComponent other) noexcept
    : SelfComponent {other.libObjPtr()}
{
}

inline SelfComponent::SelfComponent(const SelfSinkComponent other) noexcept
    : SelfComponent {other.libObjPtr()}
{
}

} /* namespace bt2 */

#endif /* BABELTRACE_CPP_COMMON_BT2_SELF_COMPONENT_PORT_HPP */
