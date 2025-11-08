# MicroEdenCommon Library

**Shared communication library for MicroEden distributed control system**

## Overview

This library provides the core communication protocol and data structures used by all MicroEden controllers:
- **main-controller**: System orchestrator, climate control, scheduling
- **relay-controller**: Relay control for lights, pumps, valves
- **remote-controller**: Touch display interface

## Components

### MicroEdenLib.h
Core protocol definitions:
- `MEMessage`: 256-byte message structure (5-byte header + 251-byte payload)
- `MEDevices`: Device enumeration and MAC address registry
- `MEDomain`: Message domain types (System, Light, Water, etc.)
- `MESystemType`, `MEScheduleType`, `MEActionType`: Message type enumerations
- `MetricsIdx`: Metrics payload indexing

### MicroEdenComm.h / MicroEdenComm.cpp
ESP-NOW communication wrapper:
- Initialize ESP-NOW with device identity
- Send/receive messages with validation
- Peer management
- Protocol version checking

### MicroEdenStages.h
Plant growth stage definitions:
- Stage enumeration (Germination → Flowering)
- Environmental conditions per stage (temp, humidity, light hours)
- Stage duration options

## Important Notes

⚠️ **DO NOT EDIT LOCAL COPIES**

This library is shared across all three controllers via PlatformIO's `lib_extra_dirs` feature.

- **Source of truth**: `/shared/MicroEdenCommon/`
- **Referenced by**: All controller `platformio.ini` files
- **Local copies**: Legacy copies in `lib/MicroEdenCommon/` should be removed

Any changes must be made to `/shared/MicroEdenCommon/` to maintain consistency across all controllers.

## Message Protocol

Messages are serialized efficiently for ESP-NOW transport:

```
[0]     version      (uint8_t)  Protocol version
[1]     sender       (uint8_t)  Device ID
[2]     domain       (uint8_t)  Message domain
[3]     type         (uint8_t)  Message type
[4]     size         (uint8_t)  Payload length (0-251)
[5...N] payload      (uint8_t[])  Actual data
```

Total wire length = 5 + size (max 256 bytes to fit ESP-NOW 250-byte practical limit with margin)

## Version History

- **v1**: Initial protocol with domain-based routing and metrics system
