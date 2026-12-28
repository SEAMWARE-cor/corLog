# corLog — Logging and Tracing

A comprehensive C logging library with support for multiple message types, fine-grained trace levels, and thread-safe output to files and/or stdout.

- **Version:** 0.1.0
- **Language:** C
- **License:** [Apache License 2.0](LICENSE)

The only dependency is **corBase**.

## Where it comes from

corLog is **ktrace** under the cor prefix, copied, not forked: ktrace itself is
untouched and keeps serving its own users. It was only ever called ktrace because
the name klog was taken; in the coraine stack it is the log, so it is called that.

The renames: `KT_E`/`KT_W`/`KT_T`/... → `COR_E`/`COR_W`/`COR_T`/..., `ktInit` →
`corLogInit`, `ktOut` → `corLogOut`, `ktTraceLevelSet` → `corLogTraceLevelSet` (and
the rest of `ktTraceLevel*`), the globals `ktVerbose`/... →
`corLogVerbose`/.... `ktDebug` and `KT_D` have no counterpart: the trace levels show what
they did. A trace level is still a *trace* level — it is
not a log level, and the names say so. `KBool` became `bool`.

## Features

- **Multiple message types** - Trace, verbose, info, warning, error, fatal
- **Fine-grained trace levels** - Up to 3200 individual trace levels
- **Thread-safe** - Mutex-protected output for multi-threaded applications
- **Flexible output** - Log to file, stdout, or both simultaneously
- **Timestamped** - seconds and milliseconds since `corLogInit` (`000012.345`)
- **Context-aware** - Automatically captures file, line, and function name

## API Reference

### Initialization

#### corLogInit

```c
int corLogInit(
    const char* progName,    // Program name (used for log filename)
    const char* logDir,      // Log directory (NULL for stdout only)
    bool       logToScreen, // Echo to stdout in addition to file
    const char* logLevel,    // "ERR", "WARN", "INFO", "VERBOSE", "TRACE"
    const char* traceLevels, // Trace levels: "5,10,15-20,100"
    bool       verbose,     // Enable verbose output
    bool       fixme        // Enable FIXME markers
);
```

Initializes the logging system. Creates `<logDir>/<progName>.log`, backing up existing logs to `.old`.

- `logLevel` sets only Info and Verbose: `INFO` turns Info on, `VERBOSE` and `TRACE` turn both on.
  Warnings, errors and fatal errors are always written. `NULL` leaves Info and Verbose off; an
  unknown name makes `corLogInit` return -1.
- A non-NULL `traceLevels` turns Info and Verbose on, whatever `logLevel` says, and sets those levels.
- `verbose` turns Verbose on.
- Before `corLogInit` nothing is written, except `COR_X`: its message goes to stderr, and it exits.

### Trace Level Configuration

```c
void        corLogTraceLevelSet(const char* levelString, bool replace);  // "5,10,15-20"; replace: clear all first
void        corLogTraceLevelSetOne(int level);                           // Single level (0-3199)
void        corLogTraceLevelReset(const char* levelString);              // Turn levels off: "5,10,15-20"
void        corLogTraceLevelResetOne(int level);                         // Turn one level off
bool        corLogTraceLevelCheck(unsigned int level);                   // Check if enabled
const char* corLogTraceLevelGet(void);                                   // The levels on, as "5,10-45,101" - static, not to be freed
```

### Logging Macros

```c
COR_T(level, fmt, ...)      // Trace with level - compiled in only with -DCOR_T_ON (a debug build)
COR_V(fmt, ...)             // Verbose
COR_I(fmt, ...)             // Info
COR_W(fmt, ...)             // Warning
COR_E(fmt, ...)             // Error
COR_X(exitCode, fmt, ...)   // Fatal error, then exit
COR_F(fmt, ...)             // FIXME marker

// Return variants
COR_RE(retVal, fmt, ...)    // Error, then return value
COR_RVE(fmt, ...)           // Error, then return void
```

### Output Format

```
<TYPE>: <TIMESTAMP>: <FILE>[<LINE>]: <FUNCTION>: <MESSAGE>
```

Example:
```
E: 000012.345: main.c[42]: processRequest: Connection refused
T: 000012.346: parser.c[100]: parse: entering parse loop (T-5)
```

## Building

```bash
make          # the library
make clean    # remove build artifacts
```

## Usage Example

```c
#include "corLog/corLog.h"

// Define trace levels for your application
#define TL_PARSE    5
#define TL_NETWORK  10
#define TL_DATABASE 15

int main(int argc, char* argv[])
{
    // Initialize: log to /tmp/myapp.log and stdout, enable trace levels 5,10
    corLogInit("myapp", "/tmp", true, "TRACE", "5,10", true, false);

    COR_I("Application started");
    COR_V("Verbose startup info");

    COR_T(TL_PARSE, "Parsing configuration");
    COR_T(TL_NETWORK, "Connecting to server");
    COR_T(TL_DATABASE, "This won't appear - level 15 not enabled");

    if (error_condition) {
        COR_E("Something went wrong: %s", strerror(errno));
        COR_X(1, "Fatal error, exiting"); // Exits with code 1
    }

    COR_I("Application finished");
    return 0;
}
```

### Output

```
I: 000000.001: main.c[12]: main: Application started
V: 000000.001: main.c[13]: main: Verbose startup info
T: 000000.002: main.c[15]: main: Parsing configuration (T-5)
T: 000000.002: main.c[16]: main: Connecting to server (T-10)
I: 000000.050: main.c[24]: main: Application finished
```

## Trace Level Patterns

Trace levels allow fine-grained control over which messages appear:

```c
// Enable individual levels
corLogTraceLevelSet("5,10,100", false);

// Enable ranges
corLogTraceLevelSet("15-20", false);

// Combine both
corLogTraceLevelSet("5,10,15-20,100-150", false);
```

Use trace levels to control verbosity for different subsystems:

```c
#define TL_HTTP_REQUEST   10
#define TL_HTTP_RESPONSE  11
#define TL_DB_QUERY       20
#define TL_DB_RESULT      21
#define TL_CACHE_HIT      30
#define TL_CACHE_MISS     31
```

## Global Variables

```c
extern bool corLogInfo;      // Info messages enabled
extern bool corLogVerbose;   // Verbose messages enabled
extern bool corLogFixme;     // FIXME messages enabled
```

## Thread Safety

All logging is protected by a pthread mutex, ensuring log messages from different threads don't interleave.

## Dependencies

- [corBase](https://github.com/SEAMWARE-cor/corBase) - time functions and COR_VEC_SIZE
- pthread library

## License

[Apache 2.0](LICENSE) &copy; 2019-2026 Ken Zangelin

## Unit tests

```sh
make test                  # build and run them: obj/<build>/corLogTest
make test T=<text>         # only those with the text in their name (<file>.<test>)
make test-san              # under the address and undefined-behaviour sanitizers
make test-valgrind         # under valgrind: an error or a leak fails the test it is in
make coverage              # the lines of each source file, and how many of them the tests ran
make arm64-test            # built for aarch64, run under QEMU
```

The tests are in `test/`, on corBase's runner (corBase's README, "Unit tests"); `test/mocks.h` has the functions a test can
replace. They link the sibling libraries (`../corBase`), built. CI runs all of this for every pull request, on x86-64 and ARM, and the
tests on macOS.
