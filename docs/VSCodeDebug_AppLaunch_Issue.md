# VSCode Debug Mode: Some Apps Fail To Launch From DeskDock

## Summary
When running DeskDock under VSCode + CMake Tools **Debug** (i.e. launching `DeskDock.exe` via the debugger),
some external applications launched from DeskDock may **fail to start** (no visible window and no stable process in Task Manager).

When running the same `DeskDock.exe` **directly** (double-click, or run from a normal terminal), launching those apps works.

This is primarily a **developer-environment / debugger-launch context** issue, not necessarily a general runtime issue for end users.

## Symptoms
- DeskDock itself runs normally under debugger.
- Double-clicking a launch item in DeskDock:
  - Nothing appears.
  - No stable process is visible in Task Manager (sometimes it spawns and exits immediately).
- Running the same target executable directly (e.g. `D:\chatbox\Chatbox.exe`) works.
- Running DeskDock directly (outside VSCode debug) and launching the same target works.

## Why This Happens (Likely Causes)
VSCode debug launch is not equivalent to running an EXE directly. The debug adapter may change:

1. **Environment variables**
   - Some debug setups inject/override environment variables.
   - A known problematic case on Windows is having duplicate keys that differ only by case, e.g. both `PATH` and `Path`.
   - Some applications crash very early when enumerating environment variables under such conditions.

2. **Job object / process constraints**
   - Debuggers may place the debugged process in a Windows Job object.
   - Child processes can inherit that Job and may be constrained or terminated, depending on Job limits.

3. **Privileges / integrity level**
   - Running VSCode normally vs. running DeskDock directly (or as admin) may differ.
   - Some apps require elevation or behave differently depending on parent process context.

4. **Working directory / quoting differences**
   - Debug launch can use a different working directory or argument quoting than a normal run.

## Recommended Workarounds (Fast)
- Prefer **Run (without debugging)** when validating the launcher behavior.
- Prefer launching `build\Debug\DeskDock.exe` directly from a normal terminal / Explorer when testing app launch compatibility.
- If a specific app only fails under VSCode Debug, treat it as a "debugger context limitation" until proven otherwise.

## If We Want To Fix This Properly (Next Steps)
To actually fix it, we need to identify which of the above factors is the true trigger in your environment.

1. **Confirm "debug-only"**
   - Verify the target app launches when DeskDock is started outside the debugger, but fails only under VSCode Debug.

2. **Capture debug vs non-debug environment difference**
   - Compare `set` output (from `cmd.exe`) between:
     - DeskDock started normally
     - DeskDock started via VSCode Debug
   - Specifically check for duplicates like `PATH` vs `Path`.

3. **Add an opt-in diagnostics switch (temporary)**
   - Add a runtime flag (e.g. env var `DESKDOCK_DIAG=1`) to:
     - detect `PATH`/`Path` duplicates in-process
     - detect if DeskDock is in a Job object
     - log the exact launch method used for a launch item
   - Keep this diagnostics strictly opt-in so normal runs stay clean.

4. **Adjust VSCode debug configuration**
   - Configure VSCode/CMake Tools to launch DeskDock with a clean environment and appropriate working directory.
   - If needed, launch DeskDock outside debugger and **attach** to it instead of launching it under debugger.

## Notes
This doc is about the developer debugging workflow. End-user environments typically do not run DeskDock under VSCode debugging, so the impact is limited to development/testing unless the root cause also exists in normal runs.

