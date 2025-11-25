# Tutorial 08: Contributing to ACAN

## Overview

This guide helps you contribute effectively to the ACAN project. Whether you're fixing bugs, adding features, improving documentation, or providing support, this guide covers the processes and standards to follow.

**Time Required:** 1 hour
**Difficulty:** Beginner to Intermediate
**Prerequisites:** Git basics, familiarity with ACAN codebase

---

## Table of Contents

1. [Getting Started](#1-getting-started)
2. [Development Environment](#2-development-environment)
3. [Code Style Guidelines](#3-code-style-guidelines)
4. [Git Workflow](#4-git-workflow)
5. [Testing Requirements](#5-testing-requirements)
6. [Documentation Standards](#6-documentation-standards)
7. [Pull Request Process](#7-pull-request-process)
8. [Common Contributions](#8-common-contributions)

---

## 1. Getting Started

### 1.1 Types of Contributions

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                      Contribution Opportunities                              │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                             │
│  Code Contributions:                                                        │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  • Bug fixes                                                        │   │
│  │  • New features                                                     │   │
│  │  • Performance improvements                                         │   │
│  │  • Platform support (new MCUs, OS support)                         │   │
│  │  • Protocol implementations                                         │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
│  Non-Code Contributions:                                                    │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  • Documentation improvements                                       │   │
│  │  • Tutorial creation                                                │   │
│  │  • Bug reports                                                      │   │
│  │  • Feature requests                                                 │   │
│  │  • Community support (answering questions)                          │   │
│  │  • Testing and feedback                                             │   │
│  │  • Translations                                                     │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
│  Hardware Contributions:                                                    │
│  ┌─────────────────────────────────────────────────────────────────────┐   │
│  │  • PCB design improvements                                          │   │
│  │  • New hardware variants                                            │   │
│  │  • Manufacturing documentation                                       │   │
│  │  • Test fixtures                                                    │   │
│  └─────────────────────────────────────────────────────────────────────┘   │
│                                                                             │
└─────────────────────────────────────────────────────────────────────────────┘
```

### 1.2 First-Time Contributors

If this is your first contribution:

1. **Read the documentation** - Understand the project structure
2. **Set up the development environment** - Follow Section 2
3. **Start small** - Pick a "good first issue" label
4. **Ask questions** - Use GitHub discussions or issues
5. **Follow the process** - See Sections 4-7

### 1.3 Code of Conduct

All contributors should:
- Be respectful and inclusive
- Focus on constructive feedback
- Assume positive intent
- Help others learn and grow
- Follow project guidelines

---

## 2. Development Environment

### 2.1 Prerequisites

**For Firmware Development:**
```bash
# ARM GCC Toolchain
# Ubuntu/Debian
sudo apt-get install gcc-arm-none-eabi

# macOS (Homebrew)
brew install arm-none-eabi-gcc

# Windows
# Download from https://developer.arm.com/tools-and-software/open-source-software/developer-tools/gnu-toolchain/gnu-rm

# CMake
sudo apt-get install cmake ninja-build  # Linux
brew install cmake ninja                 # macOS

# Verify installation
arm-none-eabi-gcc --version
cmake --version
```

**For Python Utilities:**
```bash
# Python 3.8+
python3 --version

# Create virtual environment
python3 -m venv venv
source venv/bin/activate  # Linux/macOS
.\venv\Scripts\activate   # Windows

# Install dependencies
pip install -r Utilities/universal/requirements.txt

# Development dependencies
pip install pytest black flake8 mypy
```

### 2.2 Cloning the Repository

```bash
# Clone with submodules
git clone --recursive https://github.com/your-org/ACAN.git
cd ACAN

# If you forgot --recursive
git submodule update --init --recursive

# Verify setup
ls Firmware/asdk/  # Should not be empty
```

### 2.3 IDE Setup

**VS Code (Recommended):**
```json
// .vscode/settings.json
{
    "C_Cpp.default.configurationProvider": "ms-vscode.cmake-tools",
    "cmake.configureOnOpen": true,
    "editor.formatOnSave": true,
    "files.associations": {
        "*.h": "c",
        "*.c": "c"
    },
    "python.linting.enabled": true,
    "python.linting.flake8Enabled": true,
    "python.formatting.provider": "black"
}
```

**Recommended Extensions:**
- C/C++ (Microsoft)
- CMake Tools
- Python
- GitLens
- Markdown All in One

### 2.4 Building the Firmware

```bash
cd Firmware

# Debug build
python3 build.py --config debug --core m4

# Release build
python3 build.py --config release --core m4

# Clean rebuild
python3 build.py --clean --config debug --core m4

# Output files
ls build/debug/*.srec
ls build/debug/*.hex
```

---

## 3. Code Style Guidelines

### 3.1 C Code Style (Firmware)

```c
/******************************************************************************
 * @file    example.c
 * @brief   Example module demonstrating code style
 * @author  Your Name
 * @date    2024-01-01
 *****************************************************************************/

/* Includes ----------------------------------------------------------------*/
#include "example.h"
#include "asdk_can.h"
#include <stdint.h>
#include <stdbool.h>

/* Private defines ---------------------------------------------------------*/
#define MAX_BUFFER_SIZE     256
#define TIMEOUT_MS          1000
#define MSG_QUEUE_DEPTH     64

/* Private types -----------------------------------------------------------*/
typedef enum {
    STATE_IDLE = 0,
    STATE_ACTIVE,
    STATE_ERROR
} example_state_t;

typedef struct {
    uint32_t id;
    uint8_t data[8];
    uint8_t dlc;
} example_msg_t;

/* Private variables -------------------------------------------------------*/
static example_state_t current_state = STATE_IDLE;
static uint32_t message_count = 0;

/* Private function prototypes ---------------------------------------------*/
static void process_message(example_msg_t *msg);
static bool validate_input(const uint8_t *data, size_t len);

/* Public functions --------------------------------------------------------*/

/**
 * @brief  Initialize the example module
 * @param  config Pointer to configuration structure
 * @retval true if successful, false otherwise
 */
bool example_init(const example_config_t *config)
{
    if (config == NULL) {
        return false;
    }

    current_state = STATE_IDLE;
    message_count = 0;

    // Initialize hardware
    if (!hardware_init(config->baudrate)) {
        return false;
    }

    return true;
}

/**
 * @brief  Process incoming data
 * @param  data Pointer to data buffer
 * @param  len Length of data
 */
void example_process(const uint8_t *data, size_t len)
{
    // Validate input
    if (!validate_input(data, len)) {
        current_state = STATE_ERROR;
        return;
    }

    // Process based on state
    switch (current_state) {
        case STATE_IDLE:
            current_state = STATE_ACTIVE;
            // Fall through intentional
            /* FALLTHROUGH */

        case STATE_ACTIVE:
            // Process data
            for (size_t i = 0; i < len; i++) {
                // Do something
            }
            break;

        case STATE_ERROR:
            // Attempt recovery
            example_reset();
            break;

        default:
            // Should never reach here
            break;
    }
}

/* Private functions -------------------------------------------------------*/

static void process_message(example_msg_t *msg)
{
    // Implementation
}

static bool validate_input(const uint8_t *data, size_t len)
{
    return (data != NULL && len > 0 && len <= MAX_BUFFER_SIZE);
}
```

### 3.2 C Code Style Rules

| Rule | Example |
|------|---------|
| Indentation | 4 spaces, no tabs |
| Line length | Max 80 characters |
| Braces | Opening brace on same line |
| Naming: functions | `snake_case` |
| Naming: macros | `UPPER_SNAKE_CASE` |
| Naming: types | `snake_case_t` |
| Naming: constants | `UPPER_SNAKE_CASE` |
| Comments | Doxygen style for public API |

### 3.3 Python Code Style

```python
#!/usr/bin/env python3
"""
Example module demonstrating Python code style.

This module provides example functions following PEP 8 and project conventions.
"""

from typing import List, Optional, Dict, Any
import logging
import struct

# Module-level constants
DEFAULT_TIMEOUT_MS = 1000
MAX_RETRIES = 3

# Configure logging
logger = logging.getLogger(__name__)


class CANMessage:
    """Represents a CAN bus message.

    Attributes:
        can_id: The CAN arbitration ID (11 or 29 bit).
        data: The message payload (0-8 bytes).
        timestamp: Reception timestamp in milliseconds.
        is_extended: True if using 29-bit extended ID.
    """

    def __init__(
        self,
        can_id: int,
        data: bytes,
        timestamp: int = 0,
        is_extended: bool = False
    ) -> None:
        """Initialize a CAN message.

        Args:
            can_id: The CAN arbitration ID.
            data: The message payload.
            timestamp: Optional timestamp.
            is_extended: Whether to use extended ID format.

        Raises:
            ValueError: If can_id or data is invalid.
        """
        if not 0 <= can_id <= 0x1FFFFFFF:
            raise ValueError(f"Invalid CAN ID: {can_id:#x}")
        if len(data) > 8:
            raise ValueError(f"Data too long: {len(data)} bytes")

        self.can_id = can_id
        self.data = bytes(data)
        self.timestamp = timestamp
        self.is_extended = is_extended

    def __repr__(self) -> str:
        """Return string representation."""
        id_fmt = "0x{:08X}" if self.is_extended else "0x{:03X}"
        return (
            f"CANMessage(id={id_fmt.format(self.can_id)}, "
            f"data={self.data.hex()}, ts={self.timestamp})"
        )

    def to_bytes(self) -> bytes:
        """Serialize message to bytes.

        Returns:
            Serialized message as bytes.
        """
        frame = bytearray(19)
        frame[0] = 0xAA  # STX
        struct.pack_into("<I", frame, 1, self.timestamp)
        frame[5] = len(self.data)
        struct.pack_into("<I", frame, 6, self.can_id)
        frame[10:10 + len(self.data)] = self.data
        frame[18] = 0xBB  # ETX
        return bytes(frame)


def parse_can_frame(data: bytes) -> Optional[CANMessage]:
    """Parse a CAN frame from bytes.

    Args:
        data: Raw frame data (19 bytes).

    Returns:
        Parsed CANMessage or None if invalid.

    Example:
        >>> frame = bytes([0xAA] + [0]*17 + [0xBB])
        >>> msg = parse_can_frame(frame)
        >>> msg is not None
        True
    """
    # Validate frame
    if len(data) != 19:
        logger.warning(f"Invalid frame length: {len(data)}")
        return None

    if data[0] != 0xAA or data[18] != 0xBB:
        logger.warning("Invalid frame markers")
        return None

    # Parse fields
    timestamp = struct.unpack_from("<I", data, 1)[0]
    dlc = data[5]
    can_id = struct.unpack_from("<I", data, 6)[0]
    payload = data[10:10 + dlc]

    return CANMessage(
        can_id=can_id,
        data=payload,
        timestamp=timestamp,
        is_extended=(can_id > 0x7FF)
    )


def main() -> None:
    """Main entry point."""
    # Example usage
    msg = CANMessage(0x123, bytes([0x01, 0x02, 0x03, 0x04]))
    print(f"Created: {msg}")

    frame = msg.to_bytes()
    print(f"Serialized: {frame.hex()}")

    parsed = parse_can_frame(frame)
    print(f"Parsed: {parsed}")


if __name__ == "__main__":
    main()
```

### 3.4 Python Style Rules

| Rule | Standard |
|------|----------|
| Formatting | Black (default settings) |
| Linting | flake8, mypy |
| Line length | 88 characters (Black default) |
| Naming | PEP 8 conventions |
| Docstrings | Google style |
| Type hints | Required for public API |

```bash
# Format code
black Utilities/

# Check linting
flake8 Utilities/

# Type checking
mypy Utilities/
```

---

## 4. Git Workflow

### 4.1 Branch Naming

```
Branch Naming Convention:
─────────────────────────

feature/    - New features
bugfix/     - Bug fixes
docs/       - Documentation only
refactor/   - Code refactoring
test/       - Test additions/changes
hotfix/     - Urgent production fixes

Examples:
  feature/can-fd-support
  bugfix/uart-overflow
  docs/update-api-reference
  refactor/message-queue
  test/add-unit-tests
```

### 4.2 Commit Messages

```
Commit Message Format:
─────────────────────

<type>(<scope>): <subject>

<body>

<footer>

Types:
  feat     - New feature
  fix      - Bug fix
  docs     - Documentation
  style    - Formatting (no code change)
  refactor - Code refactoring
  test     - Adding tests
  chore    - Maintenance tasks

Examples:

feat(can): add CAN FD support

Implement CAN FD frame handling in the firmware:
- Add FD frame detection in RX callback
- Extend message structure for 64-byte data
- Update UART protocol for larger frames

Closes #42

---

fix(uart): resolve buffer overflow on high traffic

The UART RX buffer could overflow when receiving
messages faster than they could be processed.

- Increase buffer size from 64 to 256 messages
- Add overflow counter for diagnostics
- Implement back-pressure mechanism

Fixes #57
```

### 4.3 Development Workflow

```bash
# 1. Fork the repository (on GitHub)

# 2. Clone your fork
git clone https://github.com/YOUR-USERNAME/ACAN.git
cd ACAN

# 3. Add upstream remote
git remote add upstream https://github.com/ORIGINAL-ORG/ACAN.git

# 4. Create feature branch
git checkout -b feature/my-feature

# 5. Make changes
# ... edit files ...

# 6. Stage and commit
git add -A
git commit -m "feat(can): add new feature"

# 7. Keep branch updated
git fetch upstream
git rebase upstream/main

# 8. Push to your fork
git push origin feature/my-feature

# 9. Create Pull Request (on GitHub)

# 10. After PR is merged, clean up
git checkout main
git pull upstream main
git branch -d feature/my-feature
git push origin --delete feature/my-feature
```

---

## 5. Testing Requirements

### 5.1 Firmware Testing

```c
// test_message_queue.c - Unit test example

#include "unity.h"
#include "can_msg_queue.h"

static can_msg_queue_t test_queue;

void setUp(void)
{
    can_msg_queue_init(&test_queue);
}

void tearDown(void)
{
    // Clean up
}

void test_queue_init_should_be_empty(void)
{
    TEST_ASSERT_TRUE(can_msg_queue_is_empty(&test_queue));
    TEST_ASSERT_EQUAL_UINT16(0, can_msg_queue_count(&test_queue));
}

void test_queue_push_pop_single_message(void)
{
    can_msg_t msg_in = {.id = 0x123, .dlc = 4, .data = {1, 2, 3, 4}};
    can_msg_t msg_out;

    TEST_ASSERT_TRUE(can_msg_queue_push(&test_queue, &msg_in));
    TEST_ASSERT_EQUAL_UINT16(1, can_msg_queue_count(&test_queue));

    TEST_ASSERT_TRUE(can_msg_queue_pop(&test_queue, &msg_out));
    TEST_ASSERT_EQUAL_UINT32(msg_in.id, msg_out.id);
    TEST_ASSERT_EQUAL_UINT8(msg_in.dlc, msg_out.dlc);
    TEST_ASSERT_EQUAL_MEMORY(msg_in.data, msg_out.data, 4);

    TEST_ASSERT_TRUE(can_msg_queue_is_empty(&test_queue));
}

void test_queue_overflow_handling(void)
{
    can_msg_t msg = {.id = 0x100, .dlc = 8};

    // Fill queue
    for (int i = 0; i < CAN_MSG_QUEUE_SIZE + 10; i++) {
        msg.id = 0x100 + i;
        can_msg_queue_push(&test_queue, &msg);
    }

    // Queue should be full but not crash
    TEST_ASSERT_TRUE(can_msg_queue_is_full(&test_queue));
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_queue_init_should_be_empty);
    RUN_TEST(test_queue_push_pop_single_message);
    RUN_TEST(test_queue_overflow_handling);

    return UNITY_END();
}
```

### 5.2 Python Testing

```python
# test_acan_protocol.py

import pytest
from acan_protocol import CANMessage, parse_can_frame


class TestCANMessage:
    """Tests for CANMessage class."""

    def test_create_standard_message(self):
        """Test creating a standard CAN message."""
        msg = CANMessage(0x123, bytes([0x01, 0x02, 0x03, 0x04]))

        assert msg.can_id == 0x123
        assert msg.data == bytes([0x01, 0x02, 0x03, 0x04])
        assert not msg.is_extended

    def test_create_extended_message(self):
        """Test creating an extended CAN message."""
        msg = CANMessage(0x18FEF100, bytes([0xAA]), is_extended=True)

        assert msg.can_id == 0x18FEF100
        assert msg.is_extended

    def test_invalid_can_id_raises(self):
        """Test that invalid CAN ID raises ValueError."""
        with pytest.raises(ValueError):
            CANMessage(0x20000000, bytes([0x01]))

    def test_data_too_long_raises(self):
        """Test that data > 8 bytes raises ValueError."""
        with pytest.raises(ValueError):
            CANMessage(0x123, bytes([0] * 9))

    def test_serialization_roundtrip(self):
        """Test that serialization and parsing are inverse."""
        original = CANMessage(0x456, bytes([0xDE, 0xAD, 0xBE, 0xEF]))

        frame = original.to_bytes()
        parsed = parse_can_frame(frame)

        assert parsed is not None
        assert parsed.can_id == original.can_id
        assert parsed.data == original.data


class TestParseCANFrame:
    """Tests for parse_can_frame function."""

    def test_valid_frame(self):
        """Test parsing a valid frame."""
        frame = bytes([
            0xAA,                    # STX
            0x00, 0x00, 0x00, 0x00,  # Timestamp
            0x04,                    # DLC
            0x23, 0x01, 0x00, 0x00,  # CAN ID (0x123)
            0x01, 0x02, 0x03, 0x04,  # Data
            0x00, 0x00, 0x00, 0x00,  # Padding
            0xBB                     # ETX
        ])

        msg = parse_can_frame(frame)

        assert msg is not None
        assert msg.can_id == 0x123
        assert msg.data == bytes([0x01, 0x02, 0x03, 0x04])

    def test_invalid_length_returns_none(self):
        """Test that wrong length returns None."""
        assert parse_can_frame(bytes([0xAA] * 10)) is None

    def test_invalid_markers_returns_none(self):
        """Test that wrong markers return None."""
        frame = bytes([0x00] * 19)  # Wrong STX/ETX
        assert parse_can_frame(frame) is None


# Run with: pytest test_acan_protocol.py -v
```

### 5.3 Test Coverage Requirements

```
Minimum Coverage Requirements:
────────────────────────────

Firmware:
  • Critical functions: 80%+ coverage
  • Message handling: 90%+ coverage
  • Error paths: Must be tested

Python:
  • Overall: 80%+ coverage
  • Protocol parsing: 95%+ coverage

Running coverage:
  pytest --cov=Utilities --cov-report=html
```

---

## 6. Documentation Standards

### 6.1 Code Documentation

**C Code (Doxygen):**
```c
/**
 * @brief Initialize the CAN peripheral
 *
 * Configures the CAN controller with the specified baudrate
 * and enables reception interrupts.
 *
 * @param[in] baudrate CAN bus baudrate in bits/second
 *                     Supported: 125000, 250000, 500000, 1000000
 * @param[in] mode     Operating mode (normal, loopback, silent)
 *
 * @retval true  Initialization successful
 * @retval false Initialization failed (invalid parameters or hardware error)
 *
 * @note Must be called before any other CAN functions
 * @warning Changing baudrate while connected may cause errors
 *
 * @code
 * if (!can_init(500000, CAN_MODE_NORMAL)) {
 *     // Handle error
 * }
 * @endcode
 *
 * @see can_deinit()
 * @see can_set_filter()
 */
bool can_init(uint32_t baudrate, can_mode_t mode);
```

**Python (Google Style):**
```python
def send_can_message(
    can_id: int,
    data: bytes,
    timeout: float = 1.0
) -> bool:
    """Send a CAN message through the interface.

    Transmits a CAN message with the specified ID and data.
    Blocks until transmission is complete or timeout occurs.

    Args:
        can_id: The CAN arbitration ID (11 or 29 bit).
        data: Message payload (0-8 bytes).
        timeout: Maximum time to wait for transmission in seconds.

    Returns:
        True if message was sent successfully, False otherwise.

    Raises:
        ValueError: If can_id is out of range or data is too long.
        ConnectionError: If not connected to CAN interface.

    Example:
        >>> send_can_message(0x123, bytes([0x01, 0x02, 0x03]))
        True
    """
```

### 6.2 README Updates

When adding features, update:
1. Feature list in main README
2. Installation instructions (if new dependencies)
3. Usage examples
4. API documentation

### 6.3 Tutorial Updates

For significant features:
1. Update relevant tutorials
2. Add examples
3. Update the index if needed

---

## 7. Pull Request Process

### 7.1 Before Submitting

```
Pre-submission Checklist:
─────────────────────────

□ Code compiles without warnings
□ All tests pass
□ Code follows style guidelines
□ Documentation updated
□ Commit messages follow convention
□ Branch is rebased on latest main
□ No unrelated changes included
```

### 7.2 PR Template

```markdown
## Description
Brief description of the changes.

## Type of Change
- [ ] Bug fix (non-breaking change fixing an issue)
- [ ] New feature (non-breaking change adding functionality)
- [ ] Breaking change (fix or feature causing existing functionality to change)
- [ ] Documentation update

## How Has This Been Tested?
Describe the tests you ran to verify your changes.

- [ ] Unit tests
- [ ] Integration tests
- [ ] Manual testing

## Test Configuration:
* Hardware:
* Firmware version:
* Python version:

## Checklist:
- [ ] My code follows the project style guidelines
- [ ] I have performed a self-review of my code
- [ ] I have commented my code where necessary
- [ ] I have made corresponding documentation changes
- [ ] My changes generate no new warnings
- [ ] I have added tests that prove my fix/feature works
- [ ] New and existing unit tests pass locally
- [ ] Any dependent changes have been merged and published
```

### 7.3 Review Process

```
Review Timeline:
───────────────
• Initial response: Within 48 hours
• Full review: Within 1 week
• Revisions: Re-review within 48 hours

Review Criteria:
───────────────
1. Functionality - Does it work correctly?
2. Testing - Is it adequately tested?
3. Style - Does it follow guidelines?
4. Documentation - Is it documented?
5. Performance - Any performance concerns?
6. Security - Any security issues?
```

---

## 8. Common Contributions

### 8.1 Adding a New CAN Baudrate

```c
// 1. Add constant in per_can.h
#define CAN_BAUD_800K     800000

// 2. Add bit timing in per_can.c
static const can_timing_t baud_800k = {
    .prescaler = 10,
    .sync_seg = 1,
    .prop_seg = 5,
    .phase_seg1 = 6,
    .phase_seg2 = 3,
    .sjw = 2
};

// 3. Add to initialization switch
case CAN_BAUD_800K:
    timing = &baud_800k;
    break;

// 4. Add test case
void test_can_init_800k(void) {
    TEST_ASSERT_TRUE(can_init(CAN_BAUD_800K, CAN_MODE_NORMAL));
}

// 5. Update documentation
```

### 8.2 Adding a New Host Command

```python
# 1. Define command in protocol
CMD_GET_VERSION = 0x10

# 2. Implement handler
def handle_get_version(self) -> bytes:
    """Handle version request command."""
    version = "1.0.0"
    return self._build_response(CMD_GET_VERSION, version.encode())

# 3. Add to command dispatcher
self.handlers[CMD_GET_VERSION] = self.handle_get_version

# 4. Add test
def test_get_version(self):
    response = self.protocol.handle_get_version()
    assert b"1.0.0" in response

# 5. Document in API reference
```

### 8.3 Fixing a Bug

```bash
# 1. Create issue (if not exists)
# Describe bug, steps to reproduce, expected behavior

# 2. Create branch
git checkout -b bugfix/issue-42-uart-overflow

# 3. Write failing test
def test_uart_no_overflow_under_load(self):
    """Regression test for issue #42."""
    # Test that reproduces the bug
    pass

# 4. Fix the bug
# Make minimal changes to fix

# 5. Verify test passes
pytest test_uart.py::test_uart_no_overflow_under_load

# 6. Commit with reference
git commit -m "fix(uart): prevent buffer overflow on high traffic

Increases buffer size and adds overflow handling.

Fixes #42"

# 7. Submit PR
```

---

## Summary

This guide covered:

1. **Getting started** - Types of contributions and first steps
2. **Development environment** - Setup for firmware and Python
3. **Code style** - C and Python conventions
4. **Git workflow** - Branches, commits, and collaboration
5. **Testing** - Unit tests and coverage requirements
6. **Documentation** - Code and user documentation
7. **PR process** - Submission and review guidelines
8. **Common contributions** - Examples and patterns

**Key Takeaways:**

- Start small and build up
- Follow the established conventions
- Test your changes thoroughly
- Document as you go
- Communicate early and often

Thank you for contributing to ACAN!

---

**Back to:** [Tutorial Index](./00-index.md)
