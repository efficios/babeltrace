# SPDX-License-Identifier: MIT
#
# Copyright (c) 2017 Philippe Proulx <pproulx@efficios.com>

import os
import sys

# With Python ≥ 3.8 on Windows, the DLL lookup mechanism to load native
# modules doesn't search the `PATH` environment variable like everything
# else on this platform.
#
# See <https://docs.python.org/3/whatsnew/3.8.html#bpo-36085-whatsnew>.
#
# Restore this behaviour by doing it manually.
if os.name == "nt" and sys.version_info >= (3, 8):
    for path in os.getenv("PATH", "").split(os.pathsep):
        if os.path.exists(path) and path != ".":
            os.add_dll_directory(path)

del os


from bt2.mip import get_maximal_mip_version, get_greatest_operative_mip_version
from bt2.port import (
    PortConst,
    InputPortConst,
    OutputPortConst,
    UserComponentInputPort,
    UserComponentOutputPort,
)
from bt2.error import (
    Error,
    ErrorCause,
    MemoryError,
    ComponentClassType,
    ComponentErrorCause,
    ComponentClassErrorCause,
    MessageIteratorErrorCause,
)
from bt2.event import Event, EventConst
from bt2.field import (
    Field,
    BlobField,
    BoolField,
    RealField,
    ArrayField,
    FieldConst,
    OptionField,
    StringField,
    IntegerField,
    VariantField,
    BitArrayField,
    BlobFieldConst,
    BoolFieldConst,
    RealFieldConst,
    StructureField,
    ArrayFieldConst,
    StaticBlobField,
    DynamicBlobField,
    EnumerationField,
    OptionFieldConst,
    StaticArrayField,
    StringFieldConst,
    DynamicArrayField,
    IntegerFieldConst,
    VariantFieldConst,
    BitArrayFieldConst,
    SignedIntegerField,
    StructureFieldConst,
    StaticBlobFieldConst,
    UnsignedIntegerField,
    DynamicBlobFieldConst,
    EnumerationFieldConst,
    StaticArrayFieldConst,
    DynamicArrayFieldConst,
    SignedEnumerationField,
    SignedIntegerFieldConst,
    DoublePrecisionRealField,
    SinglePrecisionRealField,
    UnsignedEnumerationField,
    UnsignedIntegerFieldConst,
    SignedEnumerationFieldConst,
    DoublePrecisionRealFieldConst,
    SinglePrecisionRealFieldConst,
    UnsignedEnumerationFieldConst,
    DynamicBlobFieldWithLengthField,
    DynamicArrayFieldWithLengthField,
    OptionFieldWithBoolSelectorField,
    DynamicBlobFieldWithLengthFieldConst,
    DynamicArrayFieldWithLengthFieldConst,
    OptionFieldWithBoolSelectorFieldConst,
    OptionFieldWithSignedIntegerSelectorField,
    VariantFieldWithSignedIntegerSelectorField,
    OptionFieldWithUnsignedIntegerSelectorField,
    VariantFieldWithUnsignedIntegerSelectorField,
    OptionFieldWithSignedIntegerSelectorFieldConst,
    VariantFieldWithSignedIntegerSelectorFieldConst,
    OptionFieldWithUnsignedIntegerSelectorFieldConst,
    VariantFieldWithUnsignedIntegerSelectorFieldConst,
)
from bt2.graph import Graph
from bt2.trace import Trace, TraceConst, TraceEnvironment, TraceEnvironmentConst
from bt2.utils import Stop, TryAgain, OverflowError, UnknownObject, ListenerHandle
from bt2.value import (
    Value,
    MapValue,
    BoolValue,
    RealValue,
    ArrayValue,
    ValueConst,
    StringValue,
    IntegerValue,
    MapValueConst,
    BoolValueConst,
    RealValueConst,
    ArrayValueConst,
    StringValueConst,
    IntegerValueConst,
    ConvertibleToValue,
    SignedIntegerValue,
    UnsignedIntegerValue,
    ConvertibleToMapValue,
    ConvertibleToBoolValue,
    ConvertibleToRealValue,
    ConvertibleToArrayValue,
    SignedIntegerValueConst,
    ConvertibleToStringValue,
    UnsignedIntegerValueConst,
    ConvertibleToSignedIntegerValue,
    ConvertibleToUnsignedIntegerValue,
    create_value,
)
from bt2.packet import Packet, PacketConst
from bt2.plugin import (
    Plugin,
    PluginSet,
    PluginVersion,
    PluginProvider,
    PluginProviderSet,
    PluginProviderVersion,
    find_plugin,
    find_plugins,
    plugin_providers,
    find_plugins_in_path,
)
from bt2.stream import Stream, StreamConst
from bt2.logging import (
    LoggingLevel,
    get_global_logging_level,
    set_global_logging_level,
    get_minimal_logging_level,
)
from bt2.message import (
    Message,
    EventMessage,
    MessageConst,
    PacketEndMessage,
    StreamEndMessage,
    EventMessageConst,
    PacketEndMessageConst,
    StreamEndMessageConst,
    DiscardedEventsMessage,
    PacketBeginningMessage,
    StreamBeginningMessage,
    DiscardedPacketsMessage,
    DiscardedEventsMessageConst,
    PacketBeginningMessageConst,
    StreamBeginningMessageConst,
    DiscardedPacketsMessageConst,
    MessageIteratorInactivityMessage,
    MessageIteratorInactivityMessageConst,
)
from bt2.version import __version__
from bt2.component import (
    UserComponent,
    ComponentConst,
    ComponentParams,
    AnyComponentClass,
    UserSinkComponent,
    SinkComponentConst,
    ComponentClassConst,
    IncompleteUserClass,
    UserFilterComponent,
    UserSourceComponent,
    FilterComponentConst,
    SourceComponentConst,
    AnySinkComponentClass,
    AnyFilterComponentClass,
    AnySourceComponentClass,
    SinkComponentClassConst,
    FilterComponentClassConst,
    GenericSinkComponentConst,
    SourceComponentClassConst,
    GenericFilterComponentConst,
    GenericSourceComponentConst,
    UserSinkComponentConfiguration,
    UserFilterComponentConfiguration,
    UserSourceComponentConfiguration,
)
from bt2.py_plugin import register_plugin, plugin_component_class
from bt2.connection import ConnectionConst
from bt2.field_path import (
    FieldPathItem,
    FieldPathConst,
    FieldPathScope,
    IndexFieldPathItem,
    CurrentArrayElementFieldPathItem,
    CurrentOptionContentFieldPathItem,
)

# import all public names
from bt2.clock_class import (
    ClockClass,
    ClockOffset,
    ClockOrigin,
    ClockClassConst,
    ClockClassOffset,
    UnknownClockOrigin,
    UnixEpochClockOrigin,
    unknown_clock_origin,
    unix_epoch_clock_origin,
)
from bt2.event_class import EventClass, EventClassConst, EventClassLogLevel
from bt2.field_class import (
    FieldClass,
    BlobFieldClass,
    BoolFieldClass,
    RealFieldClass,
    ArrayFieldClass,
    FieldClassConst,
    OptionFieldClass,
    StringFieldClass,
    IntegerFieldClass,
    VariantFieldClass,
    BitArrayFieldClass,
    IntegerDisplayBase,
    BlobFieldClassConst,
    BoolFieldClassConst,
    RealFieldClassConst,
    StructureFieldClass,
    ArrayFieldClassConst,
    StaticBlobFieldClass,
    DynamicBlobFieldClass,
    EnumerationFieldClass,
    OptionFieldClassConst,
    StaticArrayFieldClass,
    StringFieldClassConst,
    DynamicArrayFieldClass,
    IntegerFieldClassConst,
    VariantFieldClassConst,
    BitArrayFieldClassConst,
    SignedIntegerFieldClass,
    VariantFieldClassOption,
    StructureFieldClassConst,
    StaticBlobFieldClassConst,
    StructureFieldClassMember,
    UnsignedIntegerFieldClass,
    DynamicBlobFieldClassConst,
    EnumerationFieldClassConst,
    StaticArrayFieldClassConst,
    BitArrayFieldClassFlagConst,
    DynamicArrayFieldClassConst,
    SignedEnumerationFieldClass,
    OptionWithSelectorFieldClass,
    SignedIntegerFieldClassConst,
    VariantFieldClassOptionConst,
    DoublePrecisionRealFieldClass,
    SinglePrecisionRealFieldClass,
    UnsignedEnumerationFieldClass,
    StructureFieldClassMemberConst,
    UnsignedIntegerFieldClassConst,
    OptionWithBoolSelectorFieldClass,
    SignedEnumerationFieldClassConst,
    VariantFieldClassWithoutSelector,
    EnumerationFieldClassMappingConst,
    OptionFieldClassWithSelectorField,
    OptionWithSelectorFieldClassConst,
    DoublePrecisionRealFieldClassConst,
    SinglePrecisionRealFieldClassConst,
    UnsignedEnumerationFieldClassConst,
    OptionWithIntegerSelectorFieldClass,
    DynamicBlobFieldClassWithLengthField,
    VariantFieldClassWithIntegerSelector,
    DynamicArrayFieldClassWithLengthField,
    DynamicArrayWithLengthFieldFieldClass,
    OptionFieldClassWithBoolSelectorField,
    OptionWithBoolSelectorFieldClassConst,
    VariantFieldClassWithoutSelectorConst,
    VariantFieldClassWithoutSelectorField,
    OptionFieldClassWithSelectorFieldConst,
    SignedEnumerationFieldClassMappingConst,
    OptionFieldClassWithIntegerSelectorField,
    OptionWithIntegerSelectorFieldClassConst,
    DynamicBlobFieldClassWithLengthFieldConst,
    OptionWithSignedIntegerSelectorFieldClass,
    UnsignedEnumerationFieldClassMappingConst,
    VariantFieldClassWithIntegerSelectorConst,
    VariantFieldClassWithIntegerSelectorField,
    DynamicArrayFieldClassWithLengthFieldConst,
    DynamicArrayWithLengthFieldFieldClassConst,
    OptionFieldClassWithBoolSelectorFieldConst,
    VariantFieldClassWithoutSelectorFieldConst,
    VariantFieldClassWithSignedIntegerSelector,
    OptionWithUnsignedIntegerSelectorFieldClass,
    VariantFieldClassWithUnsignedIntegerSelector,
    OptionFieldClassWithIntegerSelectorFieldConst,
    OptionFieldClassWithSignedIntegerSelectorField,
    OptionWithSignedIntegerSelectorFieldClassConst,
    VariantFieldClassWithIntegerSelectorFieldConst,
    VariantFieldClassWithIntegerSelectorFieldOption,
    VariantFieldClassWithSignedIntegerSelectorConst,
    VariantFieldClassWithSignedIntegerSelectorField,
    OptionFieldClassWithUnsignedIntegerSelectorField,
    OptionWithUnsignedIntegerSelectorFieldClassConst,
    VariantFieldClassWithUnsignedIntegerSelectorConst,
    VariantFieldClassWithUnsignedIntegerSelectorField,
    OptionFieldClassWithSignedIntegerSelectorFieldConst,
    VariantFieldClassWithIntegerSelectorFieldOptionConst,
    VariantFieldClassWithSignedIntegerSelectorFieldConst,
    OptionFieldClassWithUnsignedIntegerSelectorFieldConst,
    VariantFieldClassWithSignedIntegerSelectorFieldOption,
    VariantFieldClassWithUnsignedIntegerSelectorFieldConst,
    VariantFieldClassWithUnsignedIntegerSelectorFieldOption,
    VariantFieldClassWithSignedIntegerSelectorFieldOptionConst,
    VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst,
)
from bt2.interrupter import Interrupter
from bt2.trace_class import TraceClass, TraceClassConst
from bt2.stream_class import StreamClass, StreamClassConst
from bt2.clock_snapshot import ClockSnapshotConst, UnknownClockSnapshot
from bt2.field_location import FieldLocationConst, FieldLocationScope
from bt2.query_executor import QueryExecutor, PrivateQueryExecutor
from bt2.message_iterator import (
    UserMessageIterator,
    MessageIteratorConfiguration,
    UserComponentInputPortMessageIterator,
)
from bt2.integer_range_set import (
    IntegerRange,
    IntegerRangeSet,
    IntegerRangeConst,
    SignedIntegerRange,
    IntegerRangeSetConst,
    UnsignedIntegerRange,
    SignedIntegerRangeSet,
    SignedIntegerRangeConst,
    UnsignedIntegerRangeSet,
    ConvertibleToIntegerRange,
    UnsignedIntegerRangeConst,
    SignedIntegerRangeSetConst,
    UnsignedIntegerRangeSetConst,
)
from bt2.component_descriptor import ComponentDescriptor
from bt2.trace_collection_message_iterator import (
    ComponentSpec,
    FilterComponentSpec,
    SourceComponentSpec,
    FilterComponentSpecs,
    AutoSourceComponentSpec,
    TraceCollectionMessageIterator,
    ConvertibleToSourceComponentSpec,
    ConvertibleToSourceComponentSpecs,
    source_component_specs_from_auto_source_component_specs,
)

# Former names of some of the classes above.
#
# Before Babeltrace 2.2, the name of a class which the user may not
# instantiate directly started with `_`. Keep those names forever for
# backward compatibility.
_ArrayField = ArrayField
_ArrayFieldClass = ArrayFieldClass
_ArrayFieldClassConst = ArrayFieldClassConst
_ArrayFieldConst = ArrayFieldConst
_ArrayValueConst = ArrayValueConst
_BitArrayField = BitArrayField
_BitArrayFieldClass = BitArrayFieldClass
_BitArrayFieldClassConst = BitArrayFieldClassConst
_BitArrayFieldClassFlagConst = BitArrayFieldClassFlagConst
_BitArrayFieldConst = BitArrayFieldConst
_BlobField = BlobField
_BlobFieldClass = BlobFieldClass
_BlobFieldClassConst = BlobFieldClassConst
_BlobFieldConst = BlobFieldConst
_BoolField = BoolField
_BoolFieldClass = BoolFieldClass
_BoolFieldClassConst = BoolFieldClassConst
_BoolFieldConst = BoolFieldConst
_BoolValueConst = BoolValueConst
_ClockClass = ClockClass
_ClockClassConst = ClockClassConst
_ClockSnapshotConst = ClockSnapshotConst
_ComponentClassConst = ComponentClassConst
_ComponentClassErrorCause = ComponentClassErrorCause
_ComponentConst = ComponentConst
_ComponentErrorCause = ComponentErrorCause
_ComponentParams = ComponentParams
_ConnectionConst = ConnectionConst
_CurrentArrayElementFieldPathItem = CurrentArrayElementFieldPathItem
_CurrentOptionContentFieldPathItem = CurrentOptionContentFieldPathItem
_DiscardedEventsMessage = DiscardedEventsMessage
_DiscardedEventsMessageConst = DiscardedEventsMessageConst
_DiscardedPacketsMessage = DiscardedPacketsMessage
_DiscardedPacketsMessageConst = DiscardedPacketsMessageConst
_DoublePrecisionRealField = DoublePrecisionRealField
_DoublePrecisionRealFieldClass = DoublePrecisionRealFieldClass
_DoublePrecisionRealFieldClassConst = DoublePrecisionRealFieldClassConst
_DoublePrecisionRealFieldConst = DoublePrecisionRealFieldConst
_DynamicArrayField = DynamicArrayField
_DynamicArrayFieldClass = DynamicArrayFieldClass
_DynamicArrayFieldClassConst = DynamicArrayFieldClassConst
_DynamicArrayFieldClassWithLengthField = DynamicArrayFieldClassWithLengthField
_DynamicArrayFieldClassWithLengthFieldConst = DynamicArrayFieldClassWithLengthFieldConst
_DynamicArrayFieldConst = DynamicArrayFieldConst
_DynamicArrayFieldWithLengthField = DynamicArrayFieldWithLengthField
_DynamicArrayFieldWithLengthFieldConst = DynamicArrayFieldWithLengthFieldConst
_DynamicArrayWithLengthFieldFieldClass = DynamicArrayWithLengthFieldFieldClass
_DynamicArrayWithLengthFieldFieldClassConst = DynamicArrayWithLengthFieldFieldClassConst
_DynamicBlobField = DynamicBlobField
_DynamicBlobFieldClass = DynamicBlobFieldClass
_DynamicBlobFieldClassConst = DynamicBlobFieldClassConst
_DynamicBlobFieldClassWithLengthField = DynamicBlobFieldClassWithLengthField
_DynamicBlobFieldClassWithLengthFieldConst = DynamicBlobFieldClassWithLengthFieldConst
_DynamicBlobFieldConst = DynamicBlobFieldConst
_DynamicBlobFieldWithLengthField = DynamicBlobFieldWithLengthField
_DynamicBlobFieldWithLengthFieldConst = DynamicBlobFieldWithLengthFieldConst
_EnumerationField = EnumerationField
_EnumerationFieldClass = EnumerationFieldClass
_EnumerationFieldClassConst = EnumerationFieldClassConst
_EnumerationFieldConst = EnumerationFieldConst
_Error = Error
_ErrorCause = ErrorCause
_Event = Event
_EventClass = EventClass
_EventClassConst = EventClassConst
_EventConst = EventConst
_EventMessage = EventMessage
_EventMessageConst = EventMessageConst
_Field = Field
_FieldClass = FieldClass
_FieldClassConst = FieldClassConst
_FieldConst = FieldConst
_FieldLocationConst = FieldLocationConst
_FieldPathConst = FieldPathConst
_FieldPathItem = FieldPathItem
_FilterComponentClassConst = FilterComponentClassConst
_FilterComponentConst = FilterComponentConst
_GenericFilterComponentConst = GenericFilterComponentConst
_GenericSinkComponentConst = GenericSinkComponentConst
_GenericSourceComponentConst = GenericSourceComponentConst
_IncompleteUserClass = IncompleteUserClass
_IndexFieldPathItem = IndexFieldPathItem
_InputPortConst = InputPortConst
_IntegerField = IntegerField
_IntegerFieldClass = IntegerFieldClass
_IntegerFieldClassConst = IntegerFieldClassConst
_IntegerFieldConst = IntegerFieldConst
_IntegerValue = IntegerValue
_IntegerValueConst = IntegerValueConst
_ListenerHandle = ListenerHandle
_MapValueConst = MapValueConst
_MemoryError = MemoryError
_Message = Message
_MessageConst = MessageConst
_MessageIteratorConfiguration = MessageIteratorConfiguration
_MessageIteratorErrorCause = MessageIteratorErrorCause
_MessageIteratorInactivityMessage = MessageIteratorInactivityMessage
_MessageIteratorInactivityMessageConst = MessageIteratorInactivityMessageConst
_OptionField = OptionField
_OptionFieldClass = OptionFieldClass
_OptionFieldClassConst = OptionFieldClassConst
_OptionFieldClassWithBoolSelectorField = OptionFieldClassWithBoolSelectorField
_OptionFieldClassWithBoolSelectorFieldConst = OptionFieldClassWithBoolSelectorFieldConst
_OptionFieldClassWithIntegerSelectorField = OptionFieldClassWithIntegerSelectorField
_OptionFieldClassWithIntegerSelectorFieldConst = (
    OptionFieldClassWithIntegerSelectorFieldConst
)
_OptionFieldClassWithSelectorField = OptionFieldClassWithSelectorField
_OptionFieldClassWithSelectorFieldConst = OptionFieldClassWithSelectorFieldConst
_OptionFieldClassWithSignedIntegerSelectorField = (
    OptionFieldClassWithSignedIntegerSelectorField
)
_OptionFieldClassWithSignedIntegerSelectorFieldConst = (
    OptionFieldClassWithSignedIntegerSelectorFieldConst
)
_OptionFieldClassWithUnsignedIntegerSelectorField = (
    OptionFieldClassWithUnsignedIntegerSelectorField
)
_OptionFieldClassWithUnsignedIntegerSelectorFieldConst = (
    OptionFieldClassWithUnsignedIntegerSelectorFieldConst
)
_OptionFieldConst = OptionFieldConst
_OptionFieldWithBoolSelectorField = OptionFieldWithBoolSelectorField
_OptionFieldWithBoolSelectorFieldConst = OptionFieldWithBoolSelectorFieldConst
_OptionFieldWithSignedIntegerSelectorField = OptionFieldWithSignedIntegerSelectorField
_OptionFieldWithSignedIntegerSelectorFieldConst = (
    OptionFieldWithSignedIntegerSelectorFieldConst
)
_OptionFieldWithUnsignedIntegerSelectorField = (
    OptionFieldWithUnsignedIntegerSelectorField
)
_OptionFieldWithUnsignedIntegerSelectorFieldConst = (
    OptionFieldWithUnsignedIntegerSelectorFieldConst
)
_OptionWithBoolSelectorFieldClass = OptionWithBoolSelectorFieldClass
_OptionWithBoolSelectorFieldClassConst = OptionWithBoolSelectorFieldClassConst
_OptionWithIntegerSelectorFieldClass = OptionWithIntegerSelectorFieldClass
_OptionWithIntegerSelectorFieldClassConst = OptionWithIntegerSelectorFieldClassConst
_OptionWithSelectorFieldClass = OptionWithSelectorFieldClass
_OptionWithSelectorFieldClassConst = OptionWithSelectorFieldClassConst
_OptionWithSignedIntegerSelectorFieldClass = OptionWithSignedIntegerSelectorFieldClass
_OptionWithSignedIntegerSelectorFieldClassConst = (
    OptionWithSignedIntegerSelectorFieldClassConst
)
_OptionWithUnsignedIntegerSelectorFieldClass = (
    OptionWithUnsignedIntegerSelectorFieldClass
)
_OptionWithUnsignedIntegerSelectorFieldClassConst = (
    OptionWithUnsignedIntegerSelectorFieldClassConst
)
_OutputPortConst = OutputPortConst
_OverflowError = OverflowError
_Packet = Packet
_PacketBeginningMessage = PacketBeginningMessage
_PacketBeginningMessageConst = PacketBeginningMessageConst
_PacketConst = PacketConst
_PacketEndMessage = PacketEndMessage
_PacketEndMessageConst = PacketEndMessageConst
_Plugin = Plugin
_PluginProvider = PluginProvider
_PluginProviderSet = PluginProviderSet
_PluginSet = PluginSet
_PrivateQueryExecutor = PrivateQueryExecutor
_RealField = RealField
_RealFieldClass = RealFieldClass
_RealFieldClassConst = RealFieldClassConst
_RealFieldConst = RealFieldConst
_RealValueConst = RealValueConst
_SignedEnumerationField = SignedEnumerationField
_SignedEnumerationFieldClass = SignedEnumerationFieldClass
_SignedEnumerationFieldClassConst = SignedEnumerationFieldClassConst
_SignedEnumerationFieldClassMappingConst = SignedEnumerationFieldClassMappingConst
_SignedEnumerationFieldConst = SignedEnumerationFieldConst
_SignedIntegerField = SignedIntegerField
_SignedIntegerFieldClass = SignedIntegerFieldClass
_SignedIntegerFieldClassConst = SignedIntegerFieldClassConst
_SignedIntegerFieldConst = SignedIntegerFieldConst
_SignedIntegerRangeConst = SignedIntegerRangeConst
_SignedIntegerRangeSetConst = SignedIntegerRangeSetConst
_SignedIntegerValueConst = SignedIntegerValueConst
_SinglePrecisionRealField = SinglePrecisionRealField
_SinglePrecisionRealFieldClass = SinglePrecisionRealFieldClass
_SinglePrecisionRealFieldClassConst = SinglePrecisionRealFieldClassConst
_SinglePrecisionRealFieldConst = SinglePrecisionRealFieldConst
_SinkComponentClassConst = SinkComponentClassConst
_SinkComponentConst = SinkComponentConst
_SourceComponentClassConst = SourceComponentClassConst
_SourceComponentConst = SourceComponentConst
_StaticArrayField = StaticArrayField
_StaticArrayFieldClass = StaticArrayFieldClass
_StaticArrayFieldClassConst = StaticArrayFieldClassConst
_StaticArrayFieldConst = StaticArrayFieldConst
_StaticBlobField = StaticBlobField
_StaticBlobFieldClass = StaticBlobFieldClass
_StaticBlobFieldClassConst = StaticBlobFieldClassConst
_StaticBlobFieldConst = StaticBlobFieldConst
_Stream = Stream
_StreamBeginningMessage = StreamBeginningMessage
_StreamBeginningMessageConst = StreamBeginningMessageConst
_StreamClass = StreamClass
_StreamClassConst = StreamClassConst
_StreamConst = StreamConst
_StreamEndMessage = StreamEndMessage
_StreamEndMessageConst = StreamEndMessageConst
_StringField = StringField
_StringFieldClass = StringFieldClass
_StringFieldClassConst = StringFieldClassConst
_StringFieldConst = StringFieldConst
_StringValueConst = StringValueConst
_StructureField = StructureField
_StructureFieldClass = StructureFieldClass
_StructureFieldClassConst = StructureFieldClassConst
_StructureFieldClassMember = StructureFieldClassMember
_StructureFieldClassMemberConst = StructureFieldClassMemberConst
_StructureFieldConst = StructureFieldConst
_Trace = Trace
_TraceClass = TraceClass
_TraceClassConst = TraceClassConst
_TraceConst = TraceConst
_TraceEnvironment = TraceEnvironment
_TraceEnvironmentConst = TraceEnvironmentConst
_UnixEpochClockOrigin = UnixEpochClockOrigin
_UnknownClockOrigin = UnknownClockOrigin
_UnknownClockSnapshot = UnknownClockSnapshot
_UnsignedEnumerationField = UnsignedEnumerationField
_UnsignedEnumerationFieldClass = UnsignedEnumerationFieldClass
_UnsignedEnumerationFieldClassConst = UnsignedEnumerationFieldClassConst
_UnsignedEnumerationFieldClassMappingConst = UnsignedEnumerationFieldClassMappingConst
_UnsignedEnumerationFieldConst = UnsignedEnumerationFieldConst
_UnsignedIntegerField = UnsignedIntegerField
_UnsignedIntegerFieldClass = UnsignedIntegerFieldClass
_UnsignedIntegerFieldClassConst = UnsignedIntegerFieldClassConst
_UnsignedIntegerFieldConst = UnsignedIntegerFieldConst
_UnsignedIntegerRangeConst = UnsignedIntegerRangeConst
_UnsignedIntegerRangeSetConst = UnsignedIntegerRangeSetConst
_UnsignedIntegerValueConst = UnsignedIntegerValueConst
_UserComponent = UserComponent
_UserComponentInputPort = UserComponentInputPort
_UserComponentInputPortMessageIterator = UserComponentInputPortMessageIterator
_UserComponentOutputPort = UserComponentOutputPort
_UserFilterComponent = UserFilterComponent
_UserFilterComponentConfiguration = UserFilterComponentConfiguration
_UserMessageIterator = UserMessageIterator
_UserSinkComponent = UserSinkComponent
_UserSinkComponentConfiguration = UserSinkComponentConfiguration
_UserSourceComponent = UserSourceComponent
_UserSourceComponentConfiguration = UserSourceComponentConfiguration
_Value = Value
_ValueConst = ValueConst
_VariantField = VariantField
_VariantFieldClass = VariantFieldClass
_VariantFieldClassConst = VariantFieldClassConst
_VariantFieldClassOption = VariantFieldClassOption
_VariantFieldClassOptionConst = VariantFieldClassOptionConst
_VariantFieldClassWithIntegerSelector = VariantFieldClassWithIntegerSelector
_VariantFieldClassWithIntegerSelectorConst = VariantFieldClassWithIntegerSelectorConst
_VariantFieldClassWithIntegerSelectorField = VariantFieldClassWithIntegerSelectorField
_VariantFieldClassWithIntegerSelectorFieldConst = (
    VariantFieldClassWithIntegerSelectorFieldConst
)
_VariantFieldClassWithIntegerSelectorFieldOption = (
    VariantFieldClassWithIntegerSelectorFieldOption
)
_VariantFieldClassWithIntegerSelectorFieldOptionConst = (
    VariantFieldClassWithIntegerSelectorFieldOptionConst
)
_VariantFieldClassWithSignedIntegerSelector = VariantFieldClassWithSignedIntegerSelector
_VariantFieldClassWithSignedIntegerSelectorConst = (
    VariantFieldClassWithSignedIntegerSelectorConst
)
_VariantFieldClassWithSignedIntegerSelectorField = (
    VariantFieldClassWithSignedIntegerSelectorField
)
_VariantFieldClassWithSignedIntegerSelectorFieldConst = (
    VariantFieldClassWithSignedIntegerSelectorFieldConst
)
_VariantFieldClassWithSignedIntegerSelectorFieldOption = (
    VariantFieldClassWithSignedIntegerSelectorFieldOption
)
_VariantFieldClassWithSignedIntegerSelectorFieldOptionConst = (
    VariantFieldClassWithSignedIntegerSelectorFieldOptionConst
)
_VariantFieldClassWithUnsignedIntegerSelector = (
    VariantFieldClassWithUnsignedIntegerSelector
)
_VariantFieldClassWithUnsignedIntegerSelectorConst = (
    VariantFieldClassWithUnsignedIntegerSelectorConst
)
_VariantFieldClassWithUnsignedIntegerSelectorField = (
    VariantFieldClassWithUnsignedIntegerSelectorField
)
_VariantFieldClassWithUnsignedIntegerSelectorFieldConst = (
    VariantFieldClassWithUnsignedIntegerSelectorFieldConst
)
_VariantFieldClassWithUnsignedIntegerSelectorFieldOption = (
    VariantFieldClassWithUnsignedIntegerSelectorFieldOption
)
_VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst = (
    VariantFieldClassWithUnsignedIntegerSelectorFieldOptionConst
)
_VariantFieldClassWithoutSelector = VariantFieldClassWithoutSelector
_VariantFieldClassWithoutSelectorConst = VariantFieldClassWithoutSelectorConst
_VariantFieldClassWithoutSelectorField = VariantFieldClassWithoutSelectorField
_VariantFieldClassWithoutSelectorFieldConst = VariantFieldClassWithoutSelectorFieldConst
_VariantFieldConst = VariantFieldConst
_VariantFieldWithSignedIntegerSelectorField = VariantFieldWithSignedIntegerSelectorField
_VariantFieldWithSignedIntegerSelectorFieldConst = (
    VariantFieldWithSignedIntegerSelectorFieldConst
)
_VariantFieldWithUnsignedIntegerSelectorField = (
    VariantFieldWithUnsignedIntegerSelectorField
)
_VariantFieldWithUnsignedIntegerSelectorFieldConst = (
    VariantFieldWithUnsignedIntegerSelectorFieldConst
)


def _del_global_name(name):
    if name in globals():
        del globals()[name]


# remove private module names from the package
_del_global_name("clock_class")
_del_global_name("clock_snapshot")
_del_global_name("component")
_del_global_name("component_descriptor")
_del_global_name("connection")
_del_global_name("error")
_del_global_name("event")
_del_global_name("event_class")
_del_global_name("field")
_del_global_name("field_class")
_del_global_name("field_location")
_del_global_name("field_path")
_del_global_name("graph")
_del_global_name("integer_range_set")
_del_global_name("interrupter")
_del_global_name("logging")
_del_global_name("message")
_del_global_name("message_iterator")
_del_global_name("mip")
_del_global_name("native_bt")
_del_global_name("object")
_del_global_name("packet")
_del_global_name("plugin")
_del_global_name("port")
_del_global_name("py_plugin")
_del_global_name("query_executor")
_del_global_name("stream")
_del_global_name("stream_class")
_del_global_name("trace")
_del_global_name("trace_class")
_del_global_name("trace_collection_message_iterator")
_del_global_name("user_attributes")
_del_global_name("utils")
_del_global_name("value")
_del_global_name("version")

# remove private `_del_global_name` name from the package
del _del_global_name


# remove sys module name from the package
del sys
