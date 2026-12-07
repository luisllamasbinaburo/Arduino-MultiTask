# MultiTaskLib

Schedule delayed, repeating and alternating Arduino actions without blocking `loop()`.

![MultiTaskLib banner](docs/images/banner.svg)

[![CI](https://github.com/luisllamasbinaburo/Arduino-MultiTask/actions/workflows/ci.yml/badge.svg)](https://github.com/luisllamasbinaburo/Arduino-MultiTask/actions/workflows/ci.yml)
[![License: Apache 2.0](https://img.shields.io/badge/License-Apache%202.0-blue.svg)](LICENSE)

A sensor reading, an LED pattern and a delayed follow-up can share the same loop.
Register short callbacks, call `Update()` frequently, and let MultiTask decide
which actions are due. Actions execute cooperatively on the calling thread.

![Events from three tasks simulated with the actual scheduler](docs/images/timeline.svg)

- **Six scheduling modes:** delay, single, repetitive, continuous, alternating
  finite and alternating continuous.
- **Completion callbacks:** chain work after the final action, including when
  the queue was full.
- **Cancellable slots:** keep the returned task ID and cancel it when needed.
- **Rollover-safe deadlines:** overdue tasks run even if an update misses their
  exact millisecond.
- **Independent copies:** copying preserves active slots, deadlines and repetition
  state in separate owned storage.
- **No external library dependencies:** Arduino provides the `millis()` clock.

## Contents

- [Quick start](#quick-start)
- [Installation](#installation)
- [How it works](#how-it-works)
- [Examples and boards](#examples-and-boards)
- [API reference](#api-reference)
- [Timing and memory limits](#timing-and-memory-limits)
- [Tests and simulator](#tests-and-simulator)
- [Upgrading from 1.0.1](#upgrading-from-101)
- [License and author](#license-and-author)

## Quick start

Use an Arduino Uno or another Arduino-compatible board and its USB cable.
No external wiring is needed. Open Serial Monitor at **115200 baud**.

This complete sketch prints once per second while leaving `loop()` available:

```cpp
#include <MultiTaskLib.h>

MultiTask tasks(1);

void setup()
{
    Serial.begin(115200);
    const uint8_t id = tasks.AddContinuous(1000, []() { Serial.println("One second"); });
    if (id == MultiTask::InvalidTask) Serial.println("Could not schedule task");
}

void loop() { tasks.Update(); }
```

See [Basic](examples/Basic/Basic.ino). Do other short, non-blocking work beside
`Update()`. A long `delay()` or slow callback postpones every other task.

## Installation

### Arduino IDE

Install **MultiTaskLib** using Library Manager, or download this repository as a
ZIP and choose **Sketch > Include Library > Add .ZIP Library...**.
Examples appear under **File > Examples > MultiTaskLib**.

Library Manager provides indexed releases. The latest changes on `master`
may need a release before they appear there.

### PlatformIO

Add the repository to your project's `platformio.ini`:

```ini
lib_deps =
    https://github.com/luisllamasbinaburo/Arduino-MultiTask.git
```

This follows the default branch. Pin a commit or release ref for reproducible builds.

## How it works

![Scheduler lifecycle with safe state preparation before callbacks](docs/images/how-it-works.svg)

The constructor allocates an array of task slots. Each successful `Add*` call
allocates a task in the first free slot and returns its **zero-based index**.
Store that index if you intend to cancel the task.

Each `Update()`:

1. Marks the tasks present at entry as eligible.
2. Checks their deadlines in slot order.
3. Rearms a repeating task, or releases a completed task and its slot.
4. Calls the due action, then its completion callback if it finished.

A task created during an action or callback waits until the next `Update()`,
even with an interval of zero. Each eligible task runs at most once per pass.
Recursive calls to `Update()` return immediately.

### Scheduling modes

| Method | Behavior |
|---|---|
| `AddDelay` | Call only the completion callback after the interval |
| `AddSingle` | Run an action once, then its optional callback |
| `AddRepetitive` | Run an action N times, then its optional callback |
| `AddContinuous` | Repeat an action until cancelled |
| `AddAlternant` | Alternate between two actions for N invocations total |
| `AddAlternantContinuous` | Alternate indefinitely until cancelled |

The first action runs **after** the interval. A repetition count of `0` means
continuous execution. For example, `AddAlternant(250, on, off, 3)` invokes
`on`, `off`, `on` at three successive deadlines; it does not mean three pairs.

### Chaining and cancellation

A completed task frees capacity before its action and callback run. The
[Chaining example](examples/Chaining/Chaining.ino) uses a single slot for three
readings followed by a delayed callback.

`CancelTask(id)` removes a task without calling its completion callback.
Invalid and already-empty slots are ignored. IDs identify reusable slots:
after a task finishes or is cancelled, invalidate your saved ID. A stale ID
could otherwise cancel a newer task that reused that slot.
See [Cancellation](examples/Cancellation/Cancellation.ino).

Continuous tasks never complete naturally, so their optional completion
callbacks are not invoked on cancellation.

## Examples and boards

All examples compile in the CI matrix below and can be observed through USB serial.
The LED examples also use the built-in LED when the board defines LED_BUILTIN;
otherwise Serial messages show the alternating HIGH/LOW states. On boards with an
active-low built-in LED, HIGH and LOW appear reversed. No GPIO pin is assumed for
boards without a declared built-in LED.

| Example | What it teaches | Hardware |
|---|---|---|
| [Basic](examples/Basic/Basic.ino) | Minimal periodic serial message | USB only |
| [AlternatingLed](examples/AlternatingLed/AlternatingLed.ino) | Alternate two actions without delay | Built-in LED when available; Serial fallback |
| [Chaining](examples/Chaining/Chaining.ino) | Schedule a follow-up from completion at capacity one | USB only |
| [Cancellation](examples/Cancellation/Cancellation.ino) | Keep a task ID and cancel it later | USB only |
| [MultiTask](examples/MultiTask/MultiTask.ino) | Combine repeated serial work and LED alternation | Built-in LED when available; Serial fallback |

| Platform | Compile target | Core |
|---|---|---|
| AVR | Uno (`arduino:avr:uno`) | 1.8.6 |
| ESP8266 | NodeMCU 1.0 (`esp8266:esp8266:nodemcuv2`) | 3.1.2 |
| ESP32 | ESP32 Dev Module (`esp32:esp32:esp32`) | 4.0.0 |
| PC | Fake-clock regression tests and SVG simulator | C++11 / C++17 |

Other Arduino boards may work if they provide `millis()`, C++11 and heap
allocation. `architectures=*` is a compatibility declaration; it does not mean
every board has been tested. There are no external pin assignments to configure.

## API reference

Include `<MultiTaskLib.h>`. An `Action` is a `void (*)()`: a free function or
a non-capturing lambda. Capturing lambdas and callbacks with arguments cannot
be passed directly.

### Lifecycle and state

| Signature | Behavior |
|---|---|
| `MultiTask(uint8_t capacity)` | Reserve 0..255 task slots |
| `MultiTask(const MultiTask& other)` | Deep-copy active tasks, slots and deadlines |
| `MultiTask& operator=(const MultiTask& other)` | Replace with an independent copy |
| `~MultiTask()` | Free tasks and the slot array; no callbacks |
| `void Update()` | Run due eligible tasks once per pass |
| `void CancelTask(uint8_t index)` | Remove the current occupant of a slot |
| `uint8_t Capacity() const` | Allocated maximum task count |
| `uint8_t Count() const` | Current active task count |
| `bool IsFull() const` | Whether Count is at Capacity |
| `bool IsEmpty() const` | Whether Count is zero |
| `MultiTask::InvalidTask` | Failure sentinel, value 255 |

A zero-capacity scheduler is both empty and full. A copied scheduler retains the
original absolute deadlines; copying does not restart its timers.

### Adding tasks

All methods return `uint8_t`: a slot from `0` to `Capacity()-1`, or
`MultiTask::InvalidTask` when full, when `time < 0`, or when allocation fails.
Indices `0..254` remain valid even at capacity 255.

| Signature |
|---|
| `AddDelay(int time, Action callback)` |
| `AddSingle(int time, Action action)` |
| `AddSingle(int time, Action action, Action callback)` |
| `AddRepetitive(int time, Action action, unsigned int repetitions)` |
| `AddRepetitive(int time, Action action, unsigned int repetitions, Action callback)` |
| `AddContinuous(int time, Action action)` |
| `AddContinuous(int time, Action action, Action callback)` |
| `AddAlternant(int time, Action action, Action alternateAction, unsigned int repetitions)` |
| `AddAlternant(int time, Action action, Action alternateAction, unsigned int repetitions, Action callback)` |
| `AddAlternantContinuous(int time, Action action, Action alternateAction)` |
| `AddAlternantContinuous(int time, Action action, Action alternateAction, Action callback)` |

Null actions and callbacks are allowed. A null alternate action means the primary
action repeats without alternation.

## Timing and memory limits

- **Intervals use int milliseconds.** Uno/AVR allows `0..32767` ms; the listed
  ESP targets allow `0..2147483647` ms. Values outside the target's int range
  cannot be passed safely. Existing signatures are preserved.
- Deadline calculations use an explicit **32-bit** clock and handle wraparound.
  Call `Update()` frequently; leaving a task unchecked more than
  `2147483647` ms beyond its deadline makes modular comparisons ambiguous.
- A zero interval runs at most once per `Update()`, never in a catch-up loop.
- Repeating deadlines restart from the clock observed when the task runs.
  Late updates shift the schedule; missed periods do not generate a burst.
  Callback execution time and loop work affect timing precision.
- This is cooperative scheduling. Actions run synchronously in slot order.
  Keep them short; use a state machine for work that takes several steps.
- The slot array uses `capacity * sizeof(TaskRef)` bytes. Each active task
  separately allocates `sizeof(Task)` bytes plus allocator overhead.
  Create long-lived schedulers and avoid unnecessary task churn on small heaps.
- `Update()` itself does not allocate; callbacks can allocate through `Add*`.
  Destruction, cancellation and natural completion free task storage.
- Allocation failure makes construction/copying produce a zero-capacity empty
  scheduler, or makes `Add*` return `InvalidTask`.
- Copies preserve callback function pointers. Any global state used by those
  callbacks remains shared, even though task storage is independent.
- Instances are not thread-safe. Use one execution context, avoid interrupt
  handlers, do not destroy the active scheduler inside a callback, and do not
  throw exceptions from actions or callbacks.

## Tests and simulator

Build native tests with CMake 3.16+ and a C++11 compiler:

```sh
cmake -S extras/test -B build/test
cmake --build build/test --config Release
ctest --test-dir build/test -C Release --output-on-failure
```

The suite covers exact and overdue deadlines, 32-bit rollover, zero/maximum
capacity, hole reuse, returned IDs, repeated cancellation, finite and continuous
modes, callback chaining, recursive Update, self-cancellation, replacement,
copying, assignment and source destruction. An independent absolute-time model
checks 5,000 randomized scheduling operations across clock wraparound.
GCC/Clang can enable AddressSanitizer
and UndefinedBehaviorSanitizer with `-DENABLE_SANITIZERS=ON`; CI does so on Linux.

The [documentation simulator](tools/simulator/README.md) runs the actual library
against a deterministic fake clock. It regenerates the banner, timeline and
lifecycle SVGs in `docs/images`. CI checks generated output, local documentation
links, manifest versions and every example on all three board targets.

Compile an example locally with an installed core:

```sh
arduino-cli compile --fqbn arduino:avr:uno --library . --warnings all examples/Basic
```

## Upgrading from 1.0.1

Constructor and Add* signatures remain available. **Use returned values as
zero-based slot IDs.** Version 1.0.1 incorrectly returned the updated task count
despite documenting an index. Code using that count should call `Count()`;
code subtracting one from IDs should remove that workaround.

Handle `MultiTask::InvalidTask` explicitly. Completed slots are freed before user
code runs, and tasks created during callbacks wait until the next `Update()`.
Cancellation does not call completion callbacks. See [CHANGELOG.md](CHANGELOG.md).

## License and author

Copyright Luis Llamas. Licensed under [Apache 2.0](LICENSE).

[Luis Llamas](https://www.luisllamas.es) |
[Original MultiTask tutorial](https://www.luisllamas.es/libreria-arduino-multitask/)
