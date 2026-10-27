# HMEditor

[中文](README.zh-CN.md) | **English**

**A Win32 C++ rich-text editor delivered as a DLL that attaches to *your*
window** — it creates no window of its own, has no UI framework dependency,
and renders every glyph, image and caret itself. Built for IM-style content
editing: chat input boxes, message viewers, chat-history browsers.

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
> unlimited undo out of the box.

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

g_editor.Update2Wnd();                // 4) paint (WM_PAINT or self-managed)
```

Several editors can live on the **same window** side by side — the Demo app
runs two independent instances on one HWND to prove isolation.

### Everything Is a StuffObj

The document is a flat stream of objects. Built-in types:

| Type | Class | Notes |
|---|---|---|
| Text segment | `StuffObjTxtSeg` | rich-text run: font + color per segment |
| Static image | `StuffObjPicGdiplus` | every GDI+-supported format (bmp/jpg/png/…) |
| Animated GIF | `StuffObjPicGif` | frame-driven by a dedicated thread |
| Tab | `StuffObjTab` | tab stop |
| Line feed | `StuffObjLineFeed` | |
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
  wider than the view.
- **Undo/redo** — command pattern: every mutation is a command with
  `Execute()`/`Rollback()`; bounded stack (default 200) with oldest-first
  eviction.
- **Clipboard & OLE drag-drop** — copy writes `CF_UNICODETEXT` (the system
  synthesizes `CF_TEXT` from it) plus a private JSON format that preserves
  fonts, colors and images exactly; paste and drop read `CF_TEXT` /
  `CF_UNICODETEXT` / `CF_BITMAP` and the private format; OLE drag-out
  offers the private format only (external text targets get no text).
- **IME** — composition-window placement is managed; CJK input works.
- **Zoom** — Ctrl+wheel scaling of the whole document.

### JSON Interchange

Round-trip a document (or a selection range) through a compact JSON format
— a font table + color table + data array, with objects referencing entries
by index:

```json
{ "description": "hmeditor_data_exchange_output_format",
  "ver": "1.0.0.1",
  "fonts":  [ { "lfFaceName": "微软雅黑", "lfHeight": 24 }, ... ],
  "colors": [ { "R": 255, "G": 100, "B": 0 }, ... ],
  "datas":  [ { "type": "string", "data": { "string": "abc", "font": 0, "txtcolor": 1 } },
              { "type": "image",  "data": { "filepath": "c://x.gif", "rawwidth": 120, "rawheight": 80 } } ] }
```

## Architecture

Classic MVC with a strict rule: **writes to the model go only through
commands held by the controller**; everything else uses read interfaces.
Model changes raise observer events that drive rendering.

| Role | Classes |
|---|---|
| Model | `HMEditorData` — holds every content object |
| View | `HMEditorView` / `HMEditorCanvas` / `HMEditorDrawStuffObjTrigger` |
| Controller | `HMEditorController` — the command container (undo/redo) |

Each editor instance owns an `HMEditorRoot` aggregating its engines:

| Engine | Responsibility |
|---|---|
| `HMEditorView` + `HMEditorCanvas` | viewport; caches the full-content bitmap |
| `HMEditorLayoutEngine` | typesetting/layout of all objects |
| `HMEditorCaretEngine` | caret creation/destruction |
| `HMEditorPickEngine` | selection and hit-picking |
| `HMEditorController` | command container, undo/redo |
| `HMEditorWndMsgSink` | pulls Windows messages into the editor |
| `HMEditorDrawStuffObjTrigger` | decides what gets (re)drawn when |
| `HMEditorDrawGifEngine` | GIF frame driving (own thread → UI thread) |
| `HMEditorViewOriginEngine` | which part of the canvas maps to the window (scrolling) |
| `HMEditorFocusEngine` | keyboard focus acquisition/release |
| `HMEditorCfgParam` | editor parameters |
| 9 × `HMEditorWMP*` | window-message processors (below) |

### Message Flow

```
host WndProc
  → WndMsgSink::OnWndMsg()
      → broadcast HMEDITORWNDMSGSINK_EVENT_MSG
          → WMPs consume in registration order (may "eat" the message):

  HMEditorWMPKeyboardInput   keyboard input
  HMEditorWMPCmd             undo/redo triggers
  HMEditorWMPCaretObj        message handling at the current caret
  HMEditorWMPCursor          opportunities for the caret-object-under-cursor
  HMEditorWMPStuffObj        every content object gets a shot at the message
  HMEditorWMPZoomScale       Ctrl+wheel zoom
  HMEditorWMPClipBoard       clipboard exchange
  HMEditorWMPIME             IME composition-window placement
  HMEditorWMPMisc            focus, left/right button housekeeping
```

Internal wiring is observer-based (`HMSubject` / `HMObserver`); all
subscriptions are established in `HMEditorRoot::_Initial()` and severed
up-front in the destructor, so teardown never dispatches into half-dead
objects.

## Quick Integration

```cpp
#include "HMEditor.h"

HMEditorScrollable g_editor;

// 1) attach + place (client coordinates)
g_editor.AttachWindow( hWnd );
g_editor.Move( x, y, w, h );

// 2) forward messages (full list in doc/HMEditorAPI.md §1)
case WM_LBUTTONDOWN: case WM_MOUSEMOVE: case WM_MOUSEWHEEL:
case WM_KEYDOWN:     case WM_CHAR:       case WM_IME_STARTCOMPOSITION:
case WM_HMEDITOR_DRAWGIFTRIGGER:              // private messages,
case WM_HMEDITOR_PHYCARET_BLINK1FRAME:        // just pass them through
    { BOOL bEat = FALSE;
      LRESULT l = g_editor.GetWndMsgSink()->OnWndMsg(
                      hWnd, message, wParam, lParam, &bEat );
      if ( bEat ) return l; }
    break;

// 3) resize → move the viewport (width changes are debounced internally)
case WM_SIZE: g_editor.Move( x, y, NEW_W, NEW_H ); break;

// 4) insert content through the gateway: insertion points come from the
//    current caret (which exists after a click / focus - the document
//    start on an empty document); every PosObj must be returned after use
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

Full API reference: **`doc/HMEditorAPI.md`**; design deep-dive:
**`doc/Design.md`**.

## Custom Objects

Derive from `StuffObjBase`, implement the geometry/draw contract, and the
object becomes a first-class citizen — layout, selection, undo/redo,
deletion and caret navigation around it all just work:

```cpp
class CStuffObjLinkAddr : public StuffObjBase {   // hyperlink (from Demo)
    unsigned int GetHeight();                     // required
    unsigned int GetLength();                     // required
    void Show( HMEditorRoot*, HMEditorCanvas*, BOOL bUpdate2View );  // required
    // ... plus optional: hit-picking, partial clone, JSON export visitor
};
```

Registering a `fnCreateStuffObjType` factory lets the type participate in
JSON import. One caveat: the JSON interchange format currently carries
string / image / tab / linefeed only — custom objects don't round-trip
through it.

## Building

Open `hmeditor.sln` in **Visual Studio 2026** (toolset **v145**; Win32, x64
and ARM64; Unicode) and build. Six projects:

| Project | Output |
|---|---|
| `hmeditor` | the DLL + import lib |
| `Demo` | host application: two editors on one window, buttons, drag-drop, custom hyperlink object |
| `Sample` | minimal host |
| `TestHMEditorPhyCaret`, `TestHMScrollBar` | standalone component tests (compile the sources directly, no DLL dependency) |
| `HMEditorRegression` | automated regression harness: drives real editor instances on a hidden host window; exit code = failed-case count |

**Prerequisite**: [jsoncpp](https://github.com/open-source-parsers/jsoncpp)
1.9.6 must exist at `..\..\ThirdLib\jsoncpp-1.9.6` **relative to this
repository** (the solution compiles its three .cpp files directly into the
DLL). Either place a `ThirdLib` directory next to the repo checkout, or
adjust the include/compile paths in `hmeditor/hmeditor.vcxproj`.

Runtime skin/image resources for the demos live in `Debug/Image/` and
`Release/Image/` at the repository root (the demo EXEs load skins from an
`Image\` folder beside them); the 64-bit output directories (`x64/`,
`ARM64/`) get their copy from `Release/Image/` via a post-build event.

After every bug fix / feature lands, run `run_regression.cmd` from the
repository root: it fully rebuilds the DLL and the regression project
(ARM64 Release by default) and runs every case — exit code 0 = all green.

## Repository Layout

| Path | Description |
|---|---|
| `hmeditor/` | core DLL (engine sources, `inc/` public headers) |
| `Demo/` | integration demo — two editors on one window, custom object, OLE drag-drop |
| `Test/Sample/` | minimal host application |
| `Test/TestHMEditorPhyCaret/`, `Test/TestHMScrollBar/` | component tests |
| `Test/HMEditorRegression/` | automated regression harness project |
| `doc/` | `Introduce.md` / `Design.md` / `HMEditorAPI.md` (Chinese) |
| `Debug/Image/`, `Release/Image/` | runtime skin resources for the demo hosts |

## Platform & Dependencies

- **Language**: C++ (Win32 API + GDI+), no MFC
- **Toolset**: Visual Studio 2026 (v145), Win32 / x64 / ARM64, Unicode
- **Dependencies**: jsoncpp 1.9.6 (expected as a sibling `ThirdLib`
  checkout, compiled into the DLL), ATL headers
- The host application owns GDI+ startup/shutdown and OLE initialization

## Notes

- Source comments are ASCII English; a handful of GBK Chinese **string
  literals** (font names) remain — watch the encoding when editing those
  files.
- Open items are tracked in `doc/Design.md` (background residue behind
  inserted/deleted objects still unverified, whether Dirty Areas should
  become a single union rect, WM_SIZE full-repaint cost on deep
  documents).
- `Move()` width changes are debounced; call
  `GetGateway()->FlushPendingLayout()` if you need canvas metrics
  immediately after a resize.
- The editor defines three private window messages (base `WM_USER + 2026`)
  for GIF frames and caret blinking — forward them from the host WndProc
  as shown in the integration snippet.

## License

TBD — no license has been chosen yet. Until one is added, the code is
"All rights reserved".
