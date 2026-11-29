# Logging

cDCL provides a lightweight, thread-safe, category-based logging facility in `K`
(`K/Log/KLog.h`, `K/Log/KLogSinks.h`), with standard DCL category constants
defined in `DCL/Log/DCLLog.h`.

## Log Levels

`K::LogLevel` defines the following severity levels (in increasing order of
verbosity):

| Level | String | `ParseLogLevel` aliases |
| --- | --- | --- |
| `LogLevel::Off` | `OFF` | `off`, `none` |
| `LogLevel::Fatal` | `FATAL` | `fatal` |
| `LogLevel::Error` | `ERROR` | `error`, `err` |
| `LogLevel::Warn` | `WARN` | `warn`, `warning` |
| `LogLevel::Info` | `INFO` | `info` |
| `LogLevel::Debug` | `DEBUG` | `debug`, `dbg` |
| `LogLevel::Trace` | `TRACE` | `trace` |

The default log level is `LogLevel::Warn`.

## Categories

Every log message has a `std::string_view` category. `DCL/Log/DCLLog.h` defines
standard categories in `namespace DCL::Log`:

- `DCL::Log::MNP` (`"DCL.MNP"`)
- `DCL::Log::Pipe` (`"DCL.Pipe"`)
- `DCL::Log::Dock` (`"DCL.Dock"`)
- `DCL::Log::Sync` (`"DCL.Sync"`)
- `DCL::Log::Inspector` (`"DCL.Inspector"`)
- `DCL::Log::Exception` (`"DCL.Exception"`)

Custom categories can be any `std::string_view` (e.g., `"Network"`).

## Configuration

### Programmatic Configuration

```cpp
#include <K/Log/KLog.h>
#include <DCL/Log/DCLLog.h>

K::Log::SetDefaultLevel(K::LogLevel::Info);
K::Log::SetCategoryLevel(DCL::Log::MNP, K::LogLevel::Trace);
K::Log::ClearCategoryLevel(DCL::Log::MNP);
```

Use `K::ScopedLogLevel` to temporarily override a category's level within a
scope:

```cpp
{
    K::ScopedLogLevel scoped(DCL::Log::Dock, K::LogLevel::Debug);
    // DCL.Dock logs at Debug here
}
// Previous level (or lack of override) is restored
```

### String & Environment Configuration

`K::Log::Configure(std::string_view inSpec)` parses a comma-separated
specification:

- A bare level token (e.g., `"WARN"`) sets the default level and clears all
  category overrides.
- A `category=level` token (e.g., `"DCL.MNP=Trace"`) sets an explicit override
  for that category.

```cpp
K::Log::Configure("WARN,DCL.MNP=Trace,Network=Debug");
```

`K::Log::ConfigureFromEnv(const char* inEnvVarName)` reads the named environment
variable and passes it to `Configure()` if set and non-empty.

## Sinks

Log records are dispatched to registered `K::ILogSink` implementations. Built-in
sinks are provided in `K/Log/KLogSinks.h`:

- `K::ConsoleSink(bool inUseStdout = false)`: Writes formatted records to
  `stderr` (default) or `stdout`.
- `K::FileSink(const std::string& inPath, bool inAppend = true)`: Appends or
  writes formatted records to a file.
- `K::StreamSink(FILE* inStream, bool inOwnsStream)`: Base sink writing to any
  `FILE*`.
- `K::MemorySink(size_t inMaxRecords = 0)`: Stores `K::OwnedLogRecord` entries
  in memory (useful for unit tests).

```cpp
#include <K/Log/KLogSinks.h>

auto console = std::make_shared<K::ConsoleSink>();
K::Log::AddSink(console);

// Later, if needed:
K::Log::FlushAll();
K::Log::RemoveSink(console);
// Or reset everything (default level -> Warn, clear overrides, clear sinks):
K::Log::Reset();
```

### Output Format

`K::Log::FormatRecord` formats each record as:

```text
HH:MM:SS.mmm LEVEL Category message
```

Multi-line messages repeat the `HH:MM:SS.mmm LEVEL Category ` prefix on each
line.

## Emitting Logs

### Macros

The `K_LOG*` macros check `K::Log::IsEnabled(category, level)` before evaluating
arguments:

```cpp
K_LOG_FATAL(DCL::Log::Dock, "Unrecoverable error: %d", code);
K_LOG_ERROR(DCL::Log::Dock, "Failed to open port");
K_LOG_WARN(DCL::Log::MNP, "Retrying frame %u", seq);
K_LOG_INFO(DCL::Log::Sync, "Connected to %s", name);
K_LOG_DEBUG(DCL::Log::Pipe, "Bytes queued: %zu", count);
K_LOG_TRACE(DCL::Log::MNP, "Raw byte: 0x%02x", byte);

// Generic macro:
K_LOG(DCL::Log::Dock, Info, "State changed to %d", state);

// Hex + ASCII dump (16 bytes per row):
K_LOG_HEXDUMP(DCL::Log::MNP, Trace, "RX", buffer, size);
```

### Direct Functions

For non-macro usage, `K::Log` also provides:

- `K::Log::LogMessage(category, level, file, line, message)`
- `K::Log::LogF(category, level, file, line, fmt, ...)`
- `K::Log::LogV(category, level, file, line, fmt, va_list)`
- `K::Log::LogHexDump(category, level, file, line, label, data, size)`
