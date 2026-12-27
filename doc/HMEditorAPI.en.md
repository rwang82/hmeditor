# HMEditor Public API

> Headers: `hmeditor/inc/HMEditor.h`, `HMEditorGateway.h`, `HMEditorMisc.h`, `ScrollDecorator/HMEditorScrollable.h`.
> This is the English edition of `HMEditorAPI.md`; section numbers match, so the two can be read side by side.

## 1. Host integration

```cpp
#include "HMEditor.h"
#include "HMEditorScrollable.h"                  // lives in ScrollDecorator/; HMEditor.h does not include it

HMEditorScrollable g_editor;                     // global or member, either is fine

// 1) attach to the host window
g_editor.AttachWindow( hWnd );

// 2) place the viewport (client coordinates)
g_editor.Move( x, y, width, height );

// 3) forward messages from the WndProc into the editor
case WM_IME_STARTCOMPOSITION:
case WM_LBUTTONDOWN:  case WM_LBUTTONUP:  case WM_RBUTTONDOWN:
case WM_MOUSEMOVE:    case WM_MOUSEWHEEL:
case WM_SETFOCUS:     case WM_KILLFOCUS:
case WM_KEYDOWN:      case WM_CHAR:       case WM_SETCURSOR:
case WM_HMEDITOR_DRAWGIFTRIGGER:                  // private messages, see §6
case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
    {
        BOOL bEat = FALSE;
        LRESULT lRes = g_editor.GetWndMsgSink()->OnWndMsg( hWnd, message, wParam, lParam, &bEat );
        if ( bEat ) return lRes;
    }
    break;

// 4) on WM_SIZE, move the viewport
g_editor.Move( newX, newY, newW, newH );

// 5) paint (from WM_PAINT, or wherever the host manages its frames)
g_editor.UpdateView( hDC, rect );   // Scrollable has no Update2Wnd() - that is the bare HMEditor

// 6) before shutdown (and before GDI+ shutdown!)
HMEditorShutdown();
Gdiplus::GdiplusShutdown( token );
```

**The GDI+ contract.** GDI+'s lifetime belongs to the host: the host calls `GdiplusStartup` / `GdiplusShutdown`. **`HMEditorShutdown()` must run before `GdiplusShutdown`** - it releases every GDI+ image the DLL has cached; skipping it can crash the process on exit.

## 2. HMEditor / HMEditorScrollable

| Method | Description |
| --- | --- |
| `AttachWindow(HWND)` | Attach to the host window |
| `Move(X, Y, W, H, bRepaint=FALSE)` | Place the viewport. **A width change triggers a full re-layout**; during an interactive resize the engine coalesces rapid moves with a 180 ms debounce. Note: `HMEditorScrollable::Move` has four parameters only (no `bRepaint`) |
| `GetRect(RECT&)` | The viewport rectangle |
| `UpdateView(HDC, RECT)` | Blit the canvas to the window. `Update2Wnd()` exists on the bare `HMEditor` only. If the physical caret is visible and inside the rectangle, it is drawn onto **the DC you pass** (a hook restores it on the next refresh) - call `SetPhyCaretVisible(FALSE)` first when rendering off-screen into a memory DC |
| `GetWndMsgSink()` | The message entry point (see §1) |
| `GetGateway()` | Every editing operation (see §3) |
| `FlushPendingLayout()` (Gateway) | Settle the width debounce immediately; call it after a `Move` when you need the canvas size or the content height right away |
| `SetScrollBarImageAdaptor(p)` / `SetWheelScrollLines(n)` | Scrollable only: the scrollbar skin and the lines per wheel notch (default: the system setting). Enter behaviour is on the Gateway: `SetEnterNeedCtrl(b)` |

## 3. HMEditorGateway (editing operations - 59 public names, 61 with overloads)

**Insert / delete**

- `InsertRawTxtData(pos, fontId, color, text)` - insert text
- `InsertStuffObj / InsertStuffObjs(pos, obj…)` - insert objects
- `InsertJsonData(pos, jsonString)` - import the §5 JSON
- The insert APIs and `ExportDataJson` take bad arguments (NULL pos / NULL object / unknown font id) without asserting or crashing: an `OutputDebugString` line with the `HMEditor:` prefix, and `FALSE` is returned
- A picture whose file did not load (missing path, unreadable file) does not crash either: `InsertStuffObj / InsertStuffObjs` refuse it (same log line and `FALSE`, the document untouched, the engine frees the refused object; a batch holding one dead picture is refused as a whole), and `InsertJsonData` skips that picture node and imports the rest. Ask `CStuffObjPicGdiplus / CStuffObjPicGif::IsValid()` beforehand if you want to know (R35)
- `DelStuffObjs(index, count)` / `DelStuffObjsPicked()`

**Positions (PosObj)**

- `CreatePosObj(x, y, &pos)` / `CreateCurCaretPosObj(&pos)` / `DestroyPosObj(pos)`
- `SetNewCaretPos(pos or point)` / `UpdateCaretPos()`
- An insertion point can only be a `CPosObjStone`, `CPosObjTxtSeg` or `CPosObjBegin` - **objects cannot be inserted inside a custom object**

**Queries**

- `GetStuffObjCount / HasStuffObj / EnumStuffObjs(callback)`
- `CalcAllStuffObjTotalHeight(width, &h)` / `GetCurAllStuffObjTotalHeight()`
- `GetCanvasSize()` / `GetViewLTOriginInCanvas()` / `SetViewLTOriginInCanvas(pt)`
- `FlushPendingLayout()` - settle the width debounce (see §2)
- `MoveViewLines(n, bPaint)` - scroll
- `GetPickRange(&fwd, &bwd)` / `GetCurCaretHitTestStuffObj` / `GetCurCursorHitTestStuffObj`
- `IsFocusOwner(type) / HasFocusOwner(type)` - does this instance hold / does anyone hold the given focus type (`EFOCUSTYPE_KEYBOARD`, ...)
- `GetCanvas()` - the canvas object `HMEditorCanvas*` (bitmap, drawing primitives, canvas <-> client conversion; for self-drawn objects and advanced hosts)
- `GetEditorRoot()` (`const` and non-`const` overloads) - the engine root, for extension developers (see doc/Architecture.md)

**Focus and caret visibility**

- `HoldKeyboardInputFocus()` - make this instance the keyboard focus owner (the policy is the host's: a toolbar button knows which editor it is meant for). Caret blinking follows automatically by engine rule (next item); the host never hides anyone's caret. **Note that it switches the engine-internal keyboard focus, not the Windows focus**: after inserting from a child window such as a toolbar button, the Windows focus is still on that button and keystrokes will not reach the editor - the host has to `::SetFocus(hostWindow)` itself (the DLL does it on the click-into-the-view path, not on the button path)
- `IsPhyCaretVisible()` / `SetPhyCaretVisible(b)` - **the blink rule lives in the engine (2026-12-20, locked by R32): the caret blinks only for the instance holding the keyboard focus** - a read-only display area never holds it, so it never blinks, with zero host participation; a focus switch (click path and `HoldKeyboardInputFocus` path alike) re-decides both carets; the rule survives a caret object rebuilt by a structural change. `SetPhyCaretVisible(FALSE)` is demoted to an explicit override - "do not blink even while focused" (kept across rebuilds) - and `TRUE` clears it. It affects blinking only, not selection or scrolling
- `SetReadOnly(b)` / `IsReadOnly()` - disable input (a muted user, say): the message sink drops keyboard, IME and paste/cut messages (the whitelist lets through mouse move, left button down/up/double-click, wheel, cursor, focus and the three private messages - **the right button is dropped too**, so a right-click does not take focus while read-only; nothing is broadcast, nothing eaten, the host may still handle them); there is no text caret while read-only (cleared on entry, a click creates none); the drop target refuses (`DragEnter/DragOver/Drop` return `DROPEFFECT_NONE`); selection and `DoCopy` work as usual; host inserts through the Gateway work as usual (the throw-away undo stack is in §3 commands/clipboard). **Ctrl+C in a read-only display area is the host's job**: keyboard messages are dropped at the sink and never reach `WMPClipBoard` - in the WndProc, test "this instance holds the keyboard focus && Ctrl+C" and call its `DoCopy()` (a read-only display area should do that, and handle Ctrl+A -> `PickAll()` on the way; chips are copied with the JSON, locked by R33)

> **Selection-mode semantics.** `GetCurCaretHitTestStuffObj` returns FALSE while a selection is active - in selection mode the editor **has no text caret** (the caret engine is in neutral), and keyboard operations act on the selection itself (Backspace/Delete = delete the selection). Undoing "delete selection" **restores the selection** (back to selection mode) with no caret; that is the expected behaviour, not a defect (locked by **R18 sub-item A5**: after undoing a selection delete the selection is back and there is no caret, and `SetAttributes` by coordinates does not depend on the caret; R19 covers the selection-delete command. R10 locks a different thing - after undoing DELETE the object is back and the caret is on it).

**Commands / clipboard**

- `DoUndoCmd / DoRedoCmd / GetCanUndoCmdCount / GetCanRedoCmdCount / ClearCmdCache`
- While read-only (`SetReadOnly(TRUE)`) commands run but are discarded on use, so `GetCanUndoCmdCount()` does not grow; entering read-only clears the existing undo/redo caches
- `ClearAllContent()` - clear the whole document at run time: it first discards the undo/redo commands (they may hold object pointers/ownership), then erases through the event path, so observers (caret, GIF, layout) leave safely
- `DoCopy / DoPaste / DoCut / PickAll` - `DoPaste` needs the current caret as its insertion point (right after `ClearAllContent` with no click yet there is none: log + no-op, R33)
- `ExportDataJson(begin, end, buf, size)` - export the §5 JSON
- `SetAttributes(begin, end, attrs, bSetPickState)` - set font / colour for a range

**Callback registration** (Reg returns an id, UnReg takes the id)

- `RegCSCCItem / UnRegCSCCItem` - canvas size changed
- `RegVLTOCCItem / UnRegVLTOCCItem` - viewport origin changed
- `RegWMMItem / UnRegWMMItem` - message monitor
- `RegCOCCItem / UnRegCOCCItem` - caret position changed

**Miscellaneous**

- `SetImageCacheTmpDirPath(path)` - the image cache directory
- `GetDropTarget()` - the OLE drop target
- `RegStuffObjCreator(typeString, fnCreateStuffObjType)` - register the JSON import factory of a custom type **on this editor instance** (looked up by the `type` string, the same mechanism as the four built-in types); every editor that may receive that type's JSON (paste, drop, `InsertJsonData`) needs it. Pairs with the object's `Accept` override (§7.1)
- `SetEnterNeedCtrl(b)` - whether Enter needs Ctrl
- `SetViewOriginEngineNeutralGear(b)` / `IsViewOriginEngineInNeutralGear()` - the viewport-origin engine's "neutral gear" (nestable counter): once set, the engine no longer auto-scrolls to follow the caret or reveal a new line; the scroll position is the host's through `SetViewLTOriginInCanvas` / `MoveViewLines` (`MoveViewLines` enters it temporarily itself; the origin clamping on a canvas resize is not affected)

## 4. Export targets and constraints

- Built-in export covers **string / image / linefeed** (and tab); custom objects are **not** exported by default (an empty `Accept`). Override `Accept` to write your own node and register a factory with `RegStuffObjCreator` on the receiving editor, and the object round-trips (R31 CustomRoundTrip)
- A custom object without `Accept` + factory does not appear in the export; one derived from a built-in type (such as `CStuffObjLinkAddr`) exports as its parent type - in both cases **the custom type cannot be restored**; a copy into another HMEditor instance arrives as a built-in object or not at all. Objects with both halves in place (the Demo's `CStuffObjMention`) round-trip as themselves
- When a selection's start or end falls inside a custom object, the object is asked whether it supports partial deletion; Copy must be supported in that state
- Custom objects must support a selection start/end set inside them, and keyboard selection

## 5. The data-exchange JSON

Identifier string: `"hmeditor_data_exchange_output_format"` (DataExportJson.cpp).

Layout: a font table and a colour table, then the data array; objects reference fonts and colours **by index**:

```json
{
    "description": "hmeditor_data_exchange_output_format",
    "ver": "1.0.0.1",
    "fonts": [
        { "lfCharSet": 0, "lfClipPrecision": 0, "lfEscapement": 0,
          "lfFaceName": "Microsoft YaHei",     // UTF-8
          "lfHeight": 24, "lfItalic": 0, "lfOrientation": 0,
          "lfOutPrecision": 0, "lfPitchAndFamily": 0,
          "lfQuality": 0, "lfStrikeOut": 0, "lfUnderline": 0,
          "lfWeight": 0, "lfWidth": 0 },
        { "lfFaceName": "tahoma", "lfHeight": 32, "...": "..." }
    ],
    "colors": [
        { "R": 255, "G": 100, "B": 0 },
        { "R": 25,  "G": 100, "B": 100 }
    ],
    "datas": [
        { "type": "string",
          "data": { "string": "test_data",        // UTF-8
                    "font": 1, "txtcolor": 0 } },
        { "type": "tab",      "data": { "font": 1 } },
        { "type": "image",
          "data": { "filepath": "c://dawoa.gif",  // UTF-8
                    "rawwidth": 120, "rawheight": 80 } },
        { "type": "linefeed", "data": null },
        { "type": "image",
          "data": { "filepath": "c://7cpt.jpg",
                    "rawwidth": 120, "rawheight": 80 } },
        { "type": "string",
          "data": { "string": "abc", "font": 0, "txtcolor": 1 } }
    ]
}
```

## 6. Private window messages (base `WM_USER + 2026`, offsets in HMEditorDefs.h)

| Message | Purpose | wParam |
| --- | --- | --- |
| WM_HMEDITOR_DRAWGIFTRIGGER | GIF frame advance (worker thread -> UI thread) | HMEditorDrawGifEngine* |
| WM_HMEDITOR_PHYCARET_BLINK1FRAME | one caret blink frame | HMPhyCaret* |
| WM_HMEDITOR_PHYCARET_DRAW2ORIGIN | caret back to the undrawn state | HMPhyCaret* |

The host WndProc only forwards them as they are (the §1 list); the editor checks wParam ownership itself, so several editors on one window do not interfere.

## 7. Custom objects (summary)

1. Derive from `StuffObjBase` and implement its 10 pure virtuals (the full contract table is Architecture.md §4.1); the cheaper route is to derive from a built-in type and change its behaviour (example: the Demo's hyperlink `CStuffObjLinkAddr`, derived from `CStuffObjTxtSeg`)
2. Insert it with `InsertStuffObj`; register a `fnCreateStuffObjType` factory and it takes part in JSON import
3. Mind the export limits in §4: custom objects do not take part in JSON export/import unless they do both halves

### 7.1 Atomic objects (chips): how `@mention` does it

For an object that must behave as one unit - caret only before or after, one Backspace removes the whole thing, a click selects it whole (an @mention chip, a topic tag, a card placeholder) - **derive from `StuffObjBase` directly**, not from `CStuffObjTxtSeg` (that is text, and the caret can go inside). The Demo's `CStuffObjMention` (`Demo/OutSideStuffObjs/`) is the complete example; regression R29 `AtomicObject` locks the engine's contract for such objects. On the host side you need:

- **Geometry and drawing**: `GetHeight / GetLength / Show / GetZoomScale`. Measure with the canvas font: canvas `SetFont(fontId)` then `DrawText(..., DT_CALCRECT | DT_SINGLELINE)` (restore the canvas font afterwards); when zoomed, measure/draw with the exported `CreateZoomScaledFontId(root, fontId, &zoomed)`
- **Layout**: `_CreateLocationMetaData` places the whole block (when it does not fit, let the base `_IsNeedNewCanvasLine` wrap - do not return FALSE here); `_IsNeedMoreSpace` reports the width while unplaced; `_ReleaseSpace` resets the length; `_DeleteLocationMetaData` is empty
- **Selection**: `_MarkPickDistrict` uses the **exported** `StuffObjBase::IsInRange` - `HMEditorData::GetStuffObjIndex` is not exported and hosts cannot call it (do not copy the way objects inside the DLL do it)
- **Caret / PosObj need no override**: the base returns NULL and the engine synthesises the Stone carets (before and after) as a fallback
- **Click**: `IsSupportClickPick()` returns TRUE; in `_OnWndMsg` check "down and up both inside my rectangle" (`_GetRect`) and notify the host on the up (the Demo uses a static callback `(userId, pParam)`)
- **Font reference**: the TxtSeg convention - `AddFontRef` before construction, the object owns that reference, `ReleaseFontRef` in the destructor
- **JSON round trip (copy / paste / drag / `ExportDataJson` all go through it)**: two halves - (1) the object overrides `Accept(CDataExportJson*)` and, when in range (`IsInRange`), writes its own node `{"type":"<your type string>","data":{…}}` (`FillTStringToJsonNode` for strings); (2) the receiving editor calls `RegStuffObjCreator("<type string>", factory)`, and the factory builds the object from the `data` node the way the built-in factories do (strings via `CHMUTF82T`; the canvas from `pDataImportJson->GetHMEditorRoot()->m_pEditorView->GetCanvas()`). With both halves in place the object round-trips natively on every JSON path and drag-move is no longer refused by the guard (the guard asks `IsJsonExportable` - remember to override it to TRUE). A host that touches `Json::Value` compiles jsoncpp's three .cpp files into its own project (the DLL and the Demo both do)
- **Metadata on send**: since the chip travels in the JSON anyway, `EnumStuffObjs` (document order) only has to recognise chips by `GetType()`, read the ids through accessors and build a separate mention list (the payload shape of a real IM). See the Demo's `CollectMentionIds` / `DoSend`. To detect that the user typed `@`: watch `WM_CHAR` through `RegWMMItem`

### 7.2 Emojis: colour emoji = inline picture

GDI+ text rendering has monochrome glyphs only, so colour emoji have to be pictures: the host does `InsertStuffObj( pos, new CStuffObjPicGdiplus( emojiImagePath ) )`, sized to the line height (the inline-picture capability is locked by R24; the 240x240 clamp does not affect 20 px-class emoji). Monochrome Unicode emoji go in as plain text. On send, `EnumStuffObjs` maps the picture objects back to your emoji code points the same way. Nothing new is needed on the DLL side.

## 8. Clipboard / drag-and-drop formats

| Format | Copy writes | Paste reads | OLE drag out | OLE drop in |
| --- | --- | --- | --- | --- |
| CF_UNICODETEXT | yes (Windows synthesises CF_TEXT from it) | yes | no | yes |
| CF_TEXT | - (covered by the system synthesis above) | yes (via synthesis; the code does not read it directly) | no | yes |
| CF_BITMAP / HBITMAP | no | yes (DataImportHBITMAP) | no | no |
| `HMEditorDataExportJson` (RegisterClipboardFormat) | yes | yes | yes | yes |

Note: the drag-out path (`PickEngineStateMoveStuffObj` -> `DoDragDrop`) offers only the private JSON format today, so dropping on an external plain-text target such as Notepad yields no text - add `CF_UNICODETEXT` there if you need it. **Drag-move** (select, then drag to another position): the drop data is the JSON export, so whenever the selection contains an object that is **not exportable** (`IsJsonExportable` FALSE, i.e. a custom object without `Accept` + factory) the DLL refuses the whole drag - nothing is deleted, the selection stays as it was (R30 DragGuard); custom objects with both halves (the Demo's @mention chip) drag-move normally. The format names are in `HMEditorDefs.h`.

## 9. Exported functions of HMEditorMisc.h

Only the ones marked `HMEDITOR_API` (the project has no .def; the rest of that header - `GetCanvasFontCellHeight`, `IsGifFile`, `IsDirectory`, `IsSameFont`, `GetAsyncKeyStateOverride`, `HMEditorDoCopy`, ... - is internal; hosts go through the Gateway). Most take an `HMEditorRoot*` first: `GetGateway()->GetEditorRoot()`.

| Function | Description |
| --- | --- |
| **Fonts / metrics** | |
| `GetDeskTopDCYPPI()` | The screen's logical Y DPI (`GetDeviceCaps(LOGPIXELSY)`) |
| `GetPTHeightFromLogFont(const LOGFONT&)` | The **point height** of a LOGFONT (pt, `MulDiv(…, 72, screen YPI)`): for `lfHeight<0` the character height in pixels converted; for `lfHeight≥0` the internal/external leading is subtracted first |
| `CalcInternalAndExternalLeadingOfFont(HFONT, unsigned int&)` | Measures InternalLeading + ExternalLeading of an HFONT |
| `GetInternalAndExternalLeadingOfLogFont(const LOGFONT&, unsigned int&)` | The same by LOGFONT, with a static cache |
| `CreateZoomScaledFontId(root, fontIdOrigin, &fontIdScaled)` | A new font id derived for the editor's current zoom (`ZOOMSCALE_RAW` is the base); creates an object in the font depository |
| **Font / colour at a position** | |
| `GetCurCaretHitTestFont(root, &fontId)` / `GetCurCaretHitTestTextColor(root, &clr)` | Font id / text colour at the current caret |
| `GetPosObjHitTestFont(root, pos, &fontId)` / `GetPosObjHitTestTextColor(root, pos, &clr)` | Font id / text colour at any PosObj |
| **Clipboard plain text** | |
| `SetClipboardTextT(const tstring&)` | Write plain text to the clipboard (the CF_UNICODETEXT fallback of `DoCopy` uses it) |
| **JSON export helpers** | |
| `ExportDataJson(root, begin, end, std::string&)` | The std::string edition of the §5 export (the Gateway's `ExportDataJson` is the two-call buffer protocol) |
| `GetPureTextFromDataExport(const Json::Value&, tstring&)` | Plain text out of an export JSON |
| `GetImagePathFromDataExport(const Json::Value&, uIndexImage, tstring&)` | The file path of the n-th image in an export JSON |
| `HMEditorDataExportJson2ClipBoard(const std::string&)` | Put an export JSON on the clipboard in the private format |
| **Position / insert / selection** | |
| `CreatePosObj(root, ptInCanvas, &pos)` | A PosObj from canvas coordinates (with the Gateway's `CreatePosObj(x, y, &pos)`, two wrappers over the same `LayoutEngine::CreatePosObj`) |
| `InsertRawTextT(root, pos, text, fontId, color, bSetPickState=FALSE)` | Insert raw text at a PosObj; `bSetPickState` selects the inserted result |
| `SetPickState(root, idForward, idBackward)` | Set the selection by object ids |
| `GetPickedStuffObjIds(root, deque<unsigned int>&)` | The object ids inside the current selection |
| **Built-in JSON factories** (signature of `fnCreateStuffObjType`; already registered in CfgParam; fine as templates for custom factories) | |
| `CreateStuffObjString / CreateStuffObjTab / CreateStuffObjImage / CreateStuffObjLineFeed(const Json::Value&, StuffObjBase**, CDataImportJson*)` | Build the built-in object from a §5 `data` node |
| **Test seam** (used by the regression harness; hosts do not need it) | |
| `HMEditorSetKeyStateOverride(vk, nState)` | Every Shift / Ctrl decision in the engine goes through the internal `GetAsyncKeyStateOverride()`: this override table first, then `GetAsyncKeyState`. `nState`: 1 = force down, 0 = force up, -1 = clear. Production code never sets an override, so the behaviour equals reading the system key state directly |
