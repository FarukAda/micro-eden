# Tests

This directory contains tests for the MicroEden Main Controller project.

## Test Files

### `test_native_basic.cpp`
- **Platform:** Native (runs on CI server without hardware)
- **Purpose:** Validates core business logic without hardware dependencies
- **Test Count:** 15 tests covering:
  - Framework sanity tests (4): Basic math, comparisons, arrays, Unity framework
  - Progress update logic (4): Forward updates, backward updates (underflow fix), stage transitions, overflow prevention
  - Completion detection (2): Stage completion, schedule completion
  - Calculations (2): Total duration, overflow handling
  - Time-based logic (2): Light/dark periods, same-day comparison
  - Bounds checking (1): Duration option validation
- **Run:** `pio test -e native_test`

### `test_schedule_controller.cpp.txt`
- **Platform:** ESP32-S3 (requires embedded hardware)
- **Purpose:** Comprehensive tests for ScheduleController functionality
- **Tests:** 12 test cases covering schedule operations, stage transitions, and progress tracking
- **Note:** Renamed to `.txt` to prevent compilation in native environment
- **To use:** Rename to `.cpp` and run `pio test -e test` with hardware connected

## Running Tests

### In CI/CD (GitHub Actions)
```bash
# Native tests (actually run)
pio test -e native_test

# Embedded test compilation check
# (Verifies code compiles but doesn't run without hardware)
pio test -e test --without-uploading --without-testing
```

### Locally with Hardware
```bash
# Run embedded tests on connected ESP32-S3
mv test/test_schedule_controller.cpp.txt test/test_schedule_controller.cpp
pio test -e test
```

### Locally without Hardware
```bash
# Run basic native tests
pio test -e native_test
```

## Test Environments

- **native_test:** Runs simple tests on the host machine (Linux/macOS/Windows)
- **test:** Runs full hardware tests on ESP32-S3 device
