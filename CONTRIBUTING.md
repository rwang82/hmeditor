# Contributing to HMEditor

Thanks for your interest. This page is the short version of what you need to
build, verify and land a change; the longer "why" lives in `doc/Design.md` and
`doc/Architecture.md` (Chinese), the API in `doc/HMEditorAPI.en.md`.

## Building

- Visual Studio 2022 or newer with the "Desktop development with C++" workload
  and the Windows SDK. Nothing else: the only third-party dependency
  (jsoncpp 1.9.6) is vendored in `ThirdParty/jsoncpp/`.
- Open `hmeditor.sln` and build. Configurations: `Debug|Release` x
  `Win32|x64|ARM64`. The DLL project is `hmeditor`; `Demo` is the chat host;
  `Test/HMEditorRegression` is the automated gate.
- From a command line: `build_demo.cmd [x64|ARM64|Win32] [Release|Debug]`
  builds the DLL and the Demo and tells you where `Demo.exe` landed. The demo
  loads its pictures and scrollbar skin from the `Image\` folder next to the
  EXE (MSBuild copies the required files from `Resources/Image/`).
- CI (`.github/workflows/ci.yml`) runs on every push and pull request on a
  `windows-latest` runner: `run_regression.cmd x64 Release`, then the Demo build.

## The gate: run it before every pull request

```
run_regression.cmd [ARM64|x64|Win32] [Release|Debug]      (default: ARM64 Release)
```

It rebuilds the DLL and the harness and runs every regression case against real
editor instances on a hidden window. **Exit code 0 means all green**; a non-zero
exit is the number of failed cases (100 = build failure, the log tail is
printed). For changes touching destruction / observer lifetimes also run the
`ARM64 Debug` gate - asserts are live there and the harness names the case that
aborted.

Pull requests that change engine code should quote the summary line
(`HMEditor: REGRESS summary 34 pass, 0 fail`) for the configuration they ran.

## Adding a regression case

A bug fix comes with a case that fails before and passes after. The harness is
`Test/HMEditorRegression/HMEditorRegression.cpp`; cases drive the public
Gateway / HMEditor API the way a host would (type through the message sink,
inspect through `ExportDataJson`, probe pixels for residue). Key-state
injection goes through the exported `HMEditorSetKeyStateOverride`. Number the
case and mention it in `doc/Design.md`'s change log the way R24-R34 do.

## Code style

- Tabs for indentation, Allman braces, a space inside parentheses
  (`if ( x )`), `m_` / `g_` / `s_` prefixes for members / globals / file-statics.
- Comments say *why*; the codebase leans on them to record the traps
  (GDI+ clip behaviour, TrackMouseEvent vs. capture, canvas-only-grows). Keep
  that habit - English for new code.
- The DLL is the product: no new runtime dependencies, no MFC, nothing outside
  Win32 + GDI+ + ATL headers. Host-side conveniences belong in the Demo.
- Public API changes: update `doc/HMEditorAPI.md` **and** its English edition
  `doc/HMEditorAPI.en.md` (same section numbers), and both READMEs when the
  feature is user-visible.

## Commit messages and pull requests

- `Area: imperative summary` - `Demo:`, `CI:`, `README:`, `Design:`, or the
  engine area (`Gateway:`, `Canvas:`, ...). The body explains *why*; reference
  the regression case (`R35`) when there is one. Co-author trailers are fine.
- Pull request: what and why, how you verified (the gate line, screenshots
  before/after for visual Demo changes), and what docs you touched. Do not
  commit build outputs - `x64/`, `ARM64/`, `Debug/*`, `Release/*` except
  `Image/` are ignored on purpose.

## Reporting a bug

Use the bug template. The things that make a report actionable: OS build,
architecture, the commit or tag, a minimal host snippet (attach + move + a few
Gateway calls are usually enough), the `HMEditor:` lines from DebugView, and
whether the regression gate is green on your build.

## Documentation and translations

`doc/Architecture.md`, `doc/Design.md` and the VM-loop notes are in Chinese;
the API reference has an English edition. Translations and improvements to the
English are welcome as their own pull requests - keep the Chinese source of
truth and the translation in the same PR when a section changes.

## License

MIT (see `LICENSE`). By contributing you agree that your contributions are
licensed under the same terms.
