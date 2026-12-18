# Horizon

Minimal Windows DLL injector written in modern C++. It loads a DLL into a
running process using the classic `CreateRemoteThread` + `LoadLibraryW`
method.

Horizon is a learning project about modern C++, the Win32 API and Windows
internals (processes, memory, threads, DLL loading). It is meant for
**offline / single-player** games without anti-cheat and for test
applications. It performs no anti-cheat bypass and no stealth techniques.

The injection logic lives in a shared static library (`horizon_core`), kept
separate from the front-ends. Version 1 is a command-line tool; a Dear ImGui /
DirectX 11 front-end is planned on top of the same core.

## Requirements

- Windows x64
- MSVC (Visual Studio 2022 or newer)
- CMake 3.25 or newer
- A C++23 toolchain (the build uses `/std:c++latest` for `std::expected` and
  `std::format`)

Horizon is built as x64 and can only inject into x64 processes (see
[Limitations](#limitations)).

## Building

```
cmake -S . -B build -A x64
cmake --build build --config Release
```

This produces three targets:

- `horizon_cli` — the command-line tool
- `horizon_core` — the static library with all the logic
- `horizon_testdll` — a tiny DLL used to verify injection

## Usage

```
horizon_cli <process.exe | --pid N> <path\to\file.dll>
horizon_cli --list
horizon_cli --help
```

Inject by process name:

```
horizon_cli notepad++.exe C:\path\to\my.dll
```

Inject by PID (use this when several processes share the same name):

```
horizon_cli --pid 1234 C:\path\to\my.dll
```

List every running process with its PID:

```
horizon_cli --list
```

If several processes share the requested name, Horizon refuses to act and
lists the matching PIDs, so nothing is injected into the wrong process. Run
again with `--pid N` to choose one.

## Verifying injection

`horizon_testdll` writes one line to a log file next to itself every time it
is loaded (process name, PID, timestamp). Inject it into Notepad++ (x64), then
check for `horizon_testdll.log` beside the DLL:

```
horizon_cli notepad++.exe build\testdll\Release\horizon_testdll.dll
```

## Checks performed

Before and during injection, Horizon reports a clear error instead of failing
silently when:

- the process does not exist, or several share the requested name;
- the DLL path does not exist or is not a `.dll` file;
- the DLL or the target process is not x64;
- the DLL is already loaded in the target process;
- access to the process is denied (it suggests running Horizon as
  administrator);
- the remote load times out (10 seconds).

After loading, it re-reads the target's module list to confirm the DLL is
actually present.

## Exit codes

| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | Invalid arguments |
| 2 | Target process not found, or several share the name |
| 3 | Injection failed (invalid DLL, access denied, load error, …) |

## Limitations

- **x64 only.** Horizon is 64-bit and resolves `LoadLibraryW` in its own
  process, so it can only inject into 64-bit targets. A 32-bit DLL or process
  is reported as an error.
- Some processes refuse injection on purpose. Browsers and Chromium-based apps
  (Discord, VS Code, …) may restrict loading to Microsoft-signed DLLs, so
  injecting an unsigned DLL into them fails with a load error. This is expected
  and out of scope.

## License

See [LICENSE](LICENSE).
