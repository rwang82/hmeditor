# Changelog

All notable changes to HMEditor are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), the versioning
[Semantic Versioning](https://semver.org/). Engine-level behaviour changes are
also tracked, with their regression case numbers, in `doc/Design.md`.

## [Unreleased]

### Added

- English edition of the API reference, `doc/HMEditorAPI.en.md`, with the same
  section numbers as the Chinese `doc/HMEditorAPI.md`.
- `CONTRIBUTING.md`, issue templates (bug / feature) and a pull-request
  template: build, the regression gate, style, commit and PR conventions.

### Fixed

- Inserting a picture whose file did not load (missing or unreadable path, a
  GIF handed to the GDI+ class) crashed the layout in Release and tripped an
  assert in Debug: nothing on the insert paths asked `IsValid()`. Such an
  object is now refused with a log line and `FALSE`, the document untouched -
  also when the caret sits inside a text run - a batch holding one is refused
  as a whole, and a JSON paste drops the dead picture node but keeps its text.
  `CStuffObjPicGdiplus::IsValid()` / `CStuffObjPicGif::IsValid()` are public;
  regression case `InsertMissingPicture` (R35).

## [0.1.0] - 2026-12-26

First public cut.

### Added - engine

- A rich-text editor delivered as one ~0.5 MB DLL that attaches to a rectangle
  in the host's own window: no window of its own, no UI framework, every glyph,
  image and caret rendered by the engine on a GDI+ memory canvas (Win32 / x64 /
  ARM64, Unicode, VS 2022+).
- A flat document of objects: rich-text runs (font + colour per segment),
  static images in any GDI+ format, animated GIFs on a dedicated frame thread,
  tabs, line feeds - and host-defined C++ object types derived from
  `StuffObjBase` that take part in layout, selection, caret navigation, undo
  and the JSON interchange.
- Atomic objects (chips): caret only before/after, one Backspace removes the
  whole object, click selects it whole; the Demo's @mention chip is the
  reference implementation, including the two-piece JSON round trip
  (`Accept` + `RegStuffObjCreator` factory) - R29, R31.
- Self-drawn skinned scrollbar through an image adaptor; scrolling is a single
  blit; interactive resizes are debounced (180 ms) and settled on demand.
- Caret, selection (mouse and keyboard), IME composition positioned at the
  caret (Chinese input verified), clipboard (CF_UNICODETEXT + the private JSON
  format), OLE drag-and-drop with a drag-move guard for non-exportable objects
  (R30).
- A command-pattern undo stack bounded at 200 commands, every mutation an
  `Execute()` / `Rollback()` pair.
- `ExportDataJson` / `InsertJsonData`: the whole document in and out as JSON
  (font table, colour table, data array) - the integration and exchange format.
- Read-only mode that drops input at the message sink but keeps selection,
  copy and host-side inserts.
- Engine-internal caret rule: the caret blinks only for the keyboard focus
  holder; focus switches re-decide both instances (R32).
- Public callback hooks for canvas size, viewport origin, caret position and
  message monitoring; a key-state override seam for the test harness.

### Added - Demo

- A chat host: the engine is the input card (icon toolbar with tooltips,
  placeholder, a send button that follows the empty / non-empty flip, a card
  that grows with the text), the transcript is the host's own plain list
  control. Sending is `ExportDataJson` -> host parses -> bubble, the exchange
  an IM would do. Per-MonitorV2 DPI awareness and comctl32 v6 through the
  manifest; the window is composed off-screen (no flicker on repaint).

### Added - project

- 34 automated regression cases driving real editor instances
  (`run_regression.cmd`), GitHub Actions CI on every push, runnable x64 /
  ARM64 demo packages (`make_release.cmd`), jsoncpp vendored so a fresh clone
  builds as is, MIT license, English and Chinese README, demo footage.

[Unreleased]: https://github.com/rwang82/hmeditor/compare/v0.1.0...HEAD
[0.1.0]: https://github.com/rwang82/hmeditor/releases/tag/v0.1.0
