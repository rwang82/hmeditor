# HMEditor

[中文](README.zh-CN.md) | **English**

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Platform](https://img.shields.io/badge/platform-Win32%20%7C%20x64%20%7C%20ARM64-0078D6)
[![CI](https://github.com/rwang82/hmeditor/actions/workflows/ci.yml/badge.svg)](https://github.com/rwang82/hmeditor/actions/workflows/ci.yml)
![DLL](https://img.shields.io/badge/DLL-~0.5%20MB-8b949e)

**A Win32 C++ rich-text editor delivered as a DLL that attaches to *your*
window** — it creates no window of its own, has no UI framework dependency,
and renders every glyph, image and caret itself. Built for one scenario: the
**chat input box** (message viewers and history lists are outside this DLL —
hosts use a list control for those).

One DLL of **~0.5 MB** (x64 Release 493 KB, ARM64 567 KB) with no runtime
dependency beyond Windows itself. Win32 / x64 / ARM64. A fresh `git clone`
builds in Visual Studio 2022+ with nothing else installed, and 35 automated
regression cases are the gate every change has to pass.

| | Win32 RichEdit (common control) | HTML editors in an embedded browser | **HMEditor** |
|---|---|---|---|
| Deployment | system component, version varies per OS | ships a browser runtime (CEF / WebView2) | ✓ **one small DLL + import lib**, nothing else |
| Inline custom objects | OLE objects, heavyweight to author | HTML/JS widgets, live in another world | ✓ **C++ classes derived from `StuffObjBase`** — first-class citizens of the document |
| Rendering control | the control draws itself, theming is limited | CSS + browser compositor | ✓ **you own every pixel**: memory-canvas architecture, GDI+ rendering |
| Scrolling & scrollbar | system scrollbar | browser-native | ✓ **self-drawn skinned scrollbar** (image-adaptor based), scrolling is a single blit |
| Data model / interchange | OLE clipboard formats, TOM | DOM / HTML soup | ✓ **flat object stream** with a clean JSON interchange format |
| Undo / redo | TOM undo stack (opaque) | contenteditable undo (fragile) | ✓ **command-pattern stack**, every mutation is an `Execute()/Rollback()` pair |

> In one sentence: **attach it to a window, feed it objects, get an editor**
> — text segments with per-run fonts and colors, static images, animated GIFs,
> tabs, line feeds, and your own custom object types, all inside one
> self-drawn canvas with caret, selection, IME, clipboard, drag-and-drop and
> a bounded undo stack (200 commands) out of the box.

![HMEditor chat demo: typing, an @mention chip, an animated GIF, send](doc/images/demo.gif)

*The Demo app: the engine is the input card at the bottom (toolbar → engine
input box → send button). The transcript above is the host's own plain
`CChatList` — sending is `ExportDataJson` → host parses the JSON → bubble, the
same exchange an IM would do. Static frame: [demo-chat.png](doc/images/demo-chat.png).*

## Highlights

### Attach, Don't Create

The editor never creates a window. You give it a rectangle in your own
window and forward messages — that's the whole integration surface:

```cpp
HMEditorScrollable g_editor;          // global or member, either is fine

g_editor.AttachWindow( hWnd );        // 1) attach to your window
g_editor.Move( x, y, width, height ); // 2) place the viewport

// 3) forward messages from your WndProc
BOOL bEat = FALSE;
LRESULT lRes = g_editor.GetWndMsgSink()->OnWndMsg(
                   hWnd, message, wParam, lParam, &bEat );
if ( bEat ) return lRes;              // editor consumed the message

g_editor.UpdateView( hDC, rc );         // 4) paint (from WM_PAINT; Scrollable has no Update2Wnd)
```

Several editors can live on the **same window** side by side — each instance
owns its own canvas, caret and focus state; the host routes keyboard/IME
input to the focus owner only and broadcasts mouse/focus/GIF messages to all.

### Everything Is a StuffObj

The document is a flat stream of objects. Built-in types:

| Type | Class | Notes |
|---|---|---|
| Text segment | `CStuffObjTxtSeg` | rich-text run: font + color per segment |
| Static image | `CStuffObjPicGdiplus` | every GDI+-supported format (bmp/jpg/png/…) |
| Animated GIF | `CStuffObjPicGif` | frame-driven by a dedicated thread |
| Tab | `CStuffObjTab` | tab stop |
| Line feed | `CStuffObjLineFeed` | |
| **Custom** | *derive from `StuffObjBase`* | see [Custom Objects](#custom-objects) |

### Canvas Architecture (scrolling = one blit)

All content is composed onto one large memory bitmap; the viewport maps a
rectangle of it, so scrolling is a `BitBlt`, not a re-layout. The canvas
grows in 64-pixel bands and width changes are debounced (180 ms) and
coalesced — dragging the host window around doesn't trigger a relayout
storm.

### A Real Editing Stack, Not a Text Box

- **Caret engine** — three caret classes (`CaretObjBegin` / empty-document
  anchor, `CaretObjTxtSeg` / inside a text run, `CaretObjStone` / anchors
  before/after "solid" objects like images) with sticky-X hit-testing that
  behaves intuitively across objects of different heights. The blinking
  caret is **self-drawn on its own thread** — no system caret, no fighting
  the OS over caret ownership.
- **Pick (selection) engine** — mouse and keyboard selection across mixed
  object types, with custom objects deciding their own partial-selection
  semantics.
- **Segment-based line breaking** — text splits at break opportunities:
  after spaces and between CJK characters; latin words wrap whole instead
  of breaking mid-word, with a per-character emergency fallback for words
  wider than the view. CJK kinsoku: a closing punctuation never opens a
  line (the character before it moves down with it), an opening one never
  ends a line (it takes the following content down).
- **Undo/redo** — command pattern: every mutation is a command with
  `Execute()`/`Rollback()`; bounded stack (default 200) with oldest-first
  eviction.
- **Clipboard & OLE drag-drop** — copy writes `CF_UNICODETEXT` (the system
  synthesizes `CF_TEXT` from it) plus a private JSON format that preserves
  fonts, colors and images exactly; paste reads `CF_UNICODETEXT`
  (CF_TEXT sources are synthesized by the system) / `CF_BITMAP` and the
  private format; drop reads
  `CF_TEXT` / `CF_UNICODETEXT` and the private format (bitmaps are
  paste-only, not droppable yet); OLE drag-out offers the private format
  only (external text targets get no text).
- **IME** — composition-window placement is managed; CJK input works.
- **Zoom** — Ctrl+wheel scaling of the whole document.
- **Disabled state** — `SetReadOnly(TRUE)` in one stroke: keyboard, IME
  and the paste/cut key paths are dropped at the message sink, there is
  no caret, commands are not cached, drops are refused; selection, copy
  and host-side Gateway inserts keep working.

### JSON Interchange

Round-trip a document (or a selection range) through a compact JSON format
— a font table + color table + data array, with objects referencing entries
by index:

```json
{ "description": "hmeditor_data_exchange_output_format", "ver": "1.0.0.1",
  "fonts":  [ { "lfFaceName": "微软雅黑", "lfHeight": 24 }, ... ],
  "colors": [ { "R": 255, "G": 100, "B": 0 }, ... ],
  "datas":  [ { "type": "string", "data": { "string": "abc", "font": 0, "txtcolor": 1 } }, ... ] }
```

Full field list and the per-type data nodes: `doc/HMEditorAPI.md` §5.

## Architecture

Classic MVC with a strict rule: **writes to the model go only through
commands held by the controller** (`HMEditorData` model / `HMEditorView` +
`HMEditorCanvas` view / `HMEditorController` command container); model
changes raise observer events that drive rendering. Each editor instance
owns an `HMEditorRoot` aggregating the layout, caret, pick, message-sink,
GIF, scroll-origin and focus engines plus 9 window-message processors
(WMPs); the messages the host forwards are broadcast by `WndMsgSink` and
consumed by the WMPs in registration order. Internal wiring is
observer-based; all subscriptions are established in
`HMEditorRoot::_Initial()` and severed up-front in the destructor.

The layer diagram, start-up assembly, the seven runtime flows (input,
painting, selection, IME, clipboard, layout, data exchange), the virtual
contracts of every base class and the event quick reference live in
**`doc/Architecture.md`**.

## Quick Integration

```cpp
#include "HMEditor.h"
#include "HMEditorScrollable.h"       // lives in ScrollDecorator/; HMEditor.h doesn't pull it in

HMEditorScrollable g_editor;

// 1) attach + place (client coordinates)
g_editor.AttachWindow( hWnd );
g_editor.Move( x, y, w, h );

// 2) forward messages (illustrative only — the full list, including the
//    three private messages, is in doc/HMEditorAPI.md §1)
case WM_LBUTTONDOWN: case WM_CHAR: case WM_HMEDITOR_DRAWGIFTRIGGER: /* ... */
    { BOOL bEat = FALSE;
      LRESULT l = g_editor.GetWndMsgSink()->OnWndMsg(
                      hWnd, message, wParam, lParam, &bEat );
      if ( bEat ) return l; }
    break;

// 3) resize → move the viewport (width changes are debounced internally)
case WM_SIZE: g_editor.Move( x, y, NEW_W, NEW_H ); break;

// 4) insert content through the gateway: insertion points come from the
//    current caret (which exists after a click / focus; on an empty
//    document it is the document start once clicked); every PosObj must
//    be returned after use
HMEditorGateway* pGateway = g_editor.GetGateway();
PosObjBase* pPosObj = NULL;
if ( pGateway->CreateCurCaretPosObj( &pPosObj ) ) {
    pGateway->InsertRawTxtData( pPosObj, fontId, clr, _T("hello") );
    pGateway->InsertStuffObj( pPosObj, pMyStuffObj );
    pGateway->DestroyPosObj( pPosObj );
}

// 5) paint
case WM_PAINT: g_editor.UpdateView( hDC, rc ); break;
```

**GDI+ contract**: the *host* owns the GDI+ lifetime
(`GdiplusStartup` / `GdiplusShutdown`). Before shutting GDI+ down, call
`HMEditorShutdown()` so the DLL releases every cached GDI+ image — skipping
this can crash at process exit.

Full message list, every Gateway method, the JSON format and the
clipboard matrix: **`doc/HMEditorAPI.md`**; the other documents are listed
in the [documentation guide](#documentation-guide).

## Custom Objects

Derive from `StuffObjBase`, implement the geometry/draw contract, and the
object becomes a first-class citizen — layout, selection, undo/redo,
deletion and caret navigation around it all just work. Deriving straight
from the base means implementing 10 pure virtuals (the full contract table
is `doc/Architecture.md` §4.1); the cheaper route is to **inherit a
built-in type** and change its behaviour — that is what the Demo's
hyperlink does:

```cpp
class CStuffObjLinkAddr : public CStuffObjTxtSeg {  // hyperlink (from Demo)
    void Show( HMEditorRoot*, HMEditorCanvas*, BOOL bUpdate2View = FALSE );  // its own look
    unsigned int GetType() const;                    // a custom type id
    BOOL IsSupportClickPick() { return TRUE; }       // clickable
    // ... plus optional: caret/PosObj creation, message handling, cursor, partial clone, JSON export visitor
};
```

Registering a `fnCreateStuffObjType` factory lets the type participate in
JSON import. One caveat: the JSON interchange format currently carries
string / image / tab / linefeed; a custom object stays out of it unless it
overrides `Accept` to write its own node and the receiving editor registers an
import factory for its type (`RegStuffObjCreator`) — then copy, paste, drag and
`ExportDataJson` all carry it, as the Demo's `CStuffObjMention` shows.

Objects that must behave as one piece (an @mention chip, a topic tag)
derive from `StuffObjBase` directly: the caret only sits before or after
them, one BACKSPACE removes them whole, a click picks them whole — the
Demo's `CStuffObjMention` is the complete example (wiring in
`doc/HMEditorAPI.md` §7.1); colour emoji are inline pictures (§7.2).

## Documentation Guide

Online: **[rwang82.github.io/hmeditor](https://rwang82.github.io/hmeditor/)** (searchable, dark mode).

| Document | Reader | Answers |
|---|---|---|
| This README | everyone | what it is, why choose it, how to get it running |
| [`doc/HMEditorAPI.en.md`](doc/HMEditorAPI.en.md) — [`中文版`](doc/HMEditorAPI.md) | integrators | what the host calls, which messages to forward, what the JSON / clipboard / drag-drop formats look like (English and Chinese editions, same section numbers) |
| [`doc/Architecture.md`](doc/Architecture.md) | extension developers, contributors | how it works inside: layers, assembly, runtime flows, the virtual contracts a derived class must fulfil |
| [`doc/Design.md`](doc/Design.md) | contributors | why it is designed this way, what is still owed (known issues / to-dos), the manual regression checklist |
| [`doc/AI_AGENT_WINDOWS_VM_LOOP.md`](doc/AI_AGENT_WINDOWS_VM_LOOP.md) | AI agents, maintainers | how to reach the Windows VM from the Mac to build, run the gate and verify visually head-less (machine-specific values live in an uncommitted `.local.md` twin) |

(The API reference is available in English and Chinese; Architecture, Design and the VM-loop notes are in Chinese.)

## Building

Open `hmeditor.sln` in **Visual Studio 2026** (toolset **v145**; Win32, x64
and ARM64; Unicode) and build. Five projects:

| Project | Output |
|---|---|
| `hmeditor` | the DLL + import lib |
| `Demo` | chat host: the engine drives the input box (it grows with the text), the host's own `CChatList` draws the transcript (send = `ExportDataJson` → host parses the JSON → bubble); icon toolbar with tooltips, drag-drop, custom hyperlink + @mention objects |
| [Sample](Test/Sample/Sample.cpp) | Minimal resizable editor. Set Sample as the startup project and press F5. Only Sample.exe and hmeditor.dll are needed. |
| `TestHMScrollBar` | Standalone scrollbar test (compiles the sources directly, no DLL dependency) |
| `HMEditorRegression` | automated regression harness: drives real editor instances on a hidden host window; exit code = failed-case count |

**Prerequisite**: nothing beyond Visual Studio 2022 (Desktop development
with C++) and the Windows SDK. The one third-party dependency,
[jsoncpp](https://github.com/open-source-parsers/jsoncpp) 1.9.6, is vendored
under `ThirdParty/jsoncpp/` and compiled straight into the DLL, so a fresh
`git clone` opens and builds as is.

Keep the five source images in `Resources/Image/`. On all platforms MSBuild
copies each project's images into `Image/` beside its executable. Demo needs
`SCrollBarPic.png`, `_7cpt.bmp` and `baiqiu.gIf`. TestHMScrollBar only needs
`SCrollBarPic.png`. Sample and the DLL need no image files.

After every bug fix / feature lands, run `run_regression.cmd [ARM64|x64]
[Release|Debug]` from the repository root (ARM64 Release by default): it
rebuilds the DLL and the regression project and runs every case — exit
code 0 = all green. The harness loads `Image\7cpt.bMp` (yes, with that
spelling - it checks that extensions match case-insensitively) and
`Image\dwa.GIF` from beside its EXE, and generates its `reg_pic_*.bmp`
fixtures at run time. For changes touching destruction / observer lifetimes
run the `ARM64 Debug` gate as well (asserts are live there; the harness
reports an assert-aborted case by name).

## Repository Layout

| Path | Description |
|---|---|
| `hmeditor/` | core DLL (engine sources, `inc/` public headers) |
| `ThirdParty/jsoncpp/` | the only third-party dependency, vendored (headers + three .cpp files) |
| `Demo/` | chat integration demo — input box (engine) + transcript (host-drawn `CChatList`), custom objects, OLE drag-drop |
| `Test/Sample/` | minimal host application |
| `Test/TestHMScrollBar/` | Scrollbar test |
| `Test/HMEditorRegression/` | automated regression harness project |
| `doc/` | four documents (Chinese), split as in the [documentation guide](#documentation-guide) |
| `Resources/Image/` | Demo images, scrollbar skin and regression fixtures |

## Platform & Dependencies

- **Language**: C++ (Win32 API + GDI+), no MFC
- **Toolset**: Visual Studio 2026 (v145), Win32 / x64 / ARM64, Unicode
- **Dependencies**: jsoncpp 1.9.6 (vendored in `ThirdParty/jsoncpp/`,
  compiled into the DLL), ATL headers
- The host application owns GDI+ startup/shutdown and OLE initialization

## Notes

- Source comments are mostly ASCII English; a few GBK Chinese **comments**
  remain (PatternObserver.h) — watch the encoding when editing that file.
  String literals are ASCII: the font names are the English face names
  (`"Microsoft YaHei"`), after a GBK literal decayed into an unusable face
  name and left typed text on a raster fallback font (2026-12-21, R34).
- Open items are tracked in `doc/Design.md` §7 (line-end space hanging — deferred
  by decision; whether Dirty Areas should become a single union rect).
- `Move()` width changes are debounced; call
  `GetGateway()->FlushPendingLayout()` if you need canvas metrics
  immediately after a resize.
- The editor defines three private window messages (base `WM_USER + 2026`)
  for GIF frames and caret blinking — the list is in `doc/HMEditorAPI.md`
  §1/§6; forward them unchanged.

## Changelog

User-visible changes are listed in [CHANGELOG.md](CHANGELOG.md); engine-level behaviour changes with their regression case numbers are in `doc/Design.md`.

## License

TBD — no license has been chosen yet. Until one is added, the code is
"All rights reserved".
