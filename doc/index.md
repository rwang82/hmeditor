# HMEditor

**A Win32 C++ rich-text editor delivered as a DLL that attaches to *your*
window** — it creates no window of its own, has no UI framework dependency, and
renders every glyph, image and caret itself. Built for one scenario: the **chat
input box**.

[![Demo](images/demo.gif)](https://github.com/rwang82/hmeditor)

One DLL of **~0.5 MB** (x64 Release 493 KB, ARM64 567 KB) with no runtime
dependency beyond Windows itself. Win32 / x64 / ARM64, Visual Studio 2022+,
a fresh `git clone` builds as is. 35 automated regression cases gate every
change on GitHub Actions.

<div class="grid cards" markdown>

-   :material-rocket-launch:{ .lg .middle } **Get it**

    ---

    Runnable x64 / ARM64 demo packages and the source: [Releases](https://github.com/rwang82/hmeditor/releases) · [README](https://github.com/rwang82/hmeditor#readme) · [README 中文](https://github.com/rwang82/hmeditor/blob/master/README.zh-CN.md)

-   :material-code-braces:{ .lg .middle } **Integrate**

    ---

    [API reference - English](HMEditorAPI.en.md): attach, message forwarding, the Gateway, the JSON exchange, custom objects. [API 中文版](HMEditorAPI.md) - same section numbers.

-   :material-layers-triple:{ .lg .middle } **Understand**

    ---

    [Architecture 中文](Architecture.md): layers, assembly, runtime flows, the virtual contracts. [Design notes 中文](Design.md): the trade-offs, known issues, the regression log.

-   :material-robot-outline:{ .lg .middle } **Contribute**

    ---

    [CONTRIBUTING](https://github.com/rwang82/hmeditor/blob/master/CONTRIBUTING.md): build, the regression gate, style, PRs. [Changelog](https://github.com/rwang82/hmeditor/blob/master/CHANGELOG.md). [How this repo is worked with AI agents 中文](AI_AGENT_WINDOWS_VM_LOOP.md).

</div>

## What the engine does

- Attach to a rectangle in your own window and forward messages - that is the
  whole integration surface.
- A flat stream of objects: rich-text runs (font + colour per segment), static
  images, animated GIFs, tabs, line feeds, and **your own C++ object types**
  derived from `StuffObjBase` - first-class in layout, selection, caret
  navigation, undo and the JSON interchange.
- Self-drawn skinned scrollbar; scrolling is a single blit on a memory canvas.
- Caret, selection, IME (Chinese input verified), clipboard, OLE drag-and-drop,
  a bounded command-pattern undo stack (200 commands).
- **JSON interchange**: `ExportDataJson` / `InsertJsonData` is the data model
  in and out.
- Read-only mode, engine-side caret rule, callback hooks for canvas size,
  viewport origin, caret position and message monitoring.

The message list / transcript is the host's job - the Demo shows one way
(a plain hand-written list control). MIT licensed.
