# HMEditor 对外接口(API)

> 头文件:`hmeditor/inc/HMEditor.h`、`HMEditorGateway.h`、`HMEditorMisc.h`、`ScrollDecorator/HMEditorScrollable.h`

## 1. 宿主接入步骤

```cpp
#include "HMEditor.h"

HMEditorScrollable g_editor;                       // 全局或成员均可

// 1) 附着到宿主窗口
g_editor.AttachWindow( hWnd );

// 2) 定位视口(客户区坐标)
g_editor.Move( x, y, width, height );

// 3) WndProc 里把消息转发进编辑器
case WM_IME_STARTCOMPOSITION:
case WM_LBUTTONDOWN:  case WM_LBUTTONUP:  case WM_RBUTTONDOWN:
case WM_MOUSEMOVE:    case WM_MOUSEWHEEL:
case WM_SETFOCUS:     case WM_KILLFOCUS:
case WM_KEYDOWN:      case WM_CHAR:       case WM_SETCURSOR:
case WM_HMEDITOR_DRAWGIFTRIGGER:                  // 编辑器私有消息(见 §6)
case WM_HMEDITOR_PHYCARET_BLINK1FRAME:
case WM_HMEDITOR_PHYCARET_DRAW2ORIGIN:
    {
        BOOL bEat = FALSE;
        LRESULT lRes = g_editor.GetWndMsgSink()->OnWndMsg( hWnd, message, wParam, lParam, &bEat );
        if ( bEat ) return lRes;
    }
    break;

// 4) WM_SIZE 里调整视口
g_editor.Move( 新位置 );

// 5) 绘制(WM_PAINT 或宿主自管)
g_editor.UpdateView( hDC, rect );   // 或 Update2Wnd()

// 6) 退出前(GDI+ 关闭之前!)
HMEditorShutdown();
Gdiplus::GdiplusShutdown( token );
```

**GDI+ 契约**:GDI+ 生命周期归宿主(宿主负责 `GdiplusStartup/GdiplusShutdown`)。宿主**必须在 `GdiplusShutdown` 之前调用 `HMEditorShutdown()`**(清空 DLL 缓存的全部 GDI+ 图片),否则进程退出时可能崩溃。

## 2. HMEditor / HMEditorScrollable

| 方法                                                    | 说明                                            |
| ----------------------------------------------------- | --------------------------------------------- |
| `AttachWindow(HWND)`                                  | 附着宿主窗口                                        |
| `Move(X, Y, W, H, bRepaint=FALSE)`                    | 视口定位;**宽度变化会触发全量重排**,连续拖拽时内部自动 100~180ms 防抖合并。注意:Scrollable 的 `Move` 只有四参(无 bRepaint) |
| `GetRect(RECT&)`                                      | 取视口矩形                                         |
| `UpdateView(HDC, RECT)`                               | 把画布内容贴到窗口;`Update2Wnd()` 为 HMEditor 方法,Scrollable 未提供 |
| `GetWndMsgSink()`                                     | 消息入口(见 §1)                                    |
| `GetGateway()`                                        | 取全部编辑操作接口(见 §3)                               |
| `FlushPendingLayout()`(Gateway)                       | 宽度防抖未结算时立即结算;Move 后需要即时读画布尺寸/内容高度时调用          |
| `SetScrollBarImageAdaptor(p)` / `SetWheelScrollLines(n)` | Scrollable 专属:滚动条皮肤、滚轮单次滚动行数(默认取系统设置);回车行为在 Gateway:`SetEnterNeedCtrl(b)` |

## 3. HMEditorGateway(编辑操作,节选)

**插入/删除**

- `InsertRawTxtData(pos, fontId, color, text)` — 插入文字
- `InsertStuffObj / InsertStuffObjs(pos, obj…)` — 插入对象
- `InsertJsonData(pos, jsonString)` — 按 §5 JSON 导入
- `DelStuffObjs(index, count)` / `DelStuffObjsPicked()`

**位置(PosObj)**

- `CreatePosObj(x, y, &pos)` / `CreateCurCaretPosObj(&pos)` / `DestroyPosObj(pos)`
- `SetNewCaretPos(pos 或 点)` / `UpdateCaretPos()`
- 插入点只能是 CPosObjStone / CPosObjTxtSeg / CPosObjBegin 三种——**不能把对象插入自定义对象内部**

**查询**

- `GetStuffObjCount / HasStuffObj / EnumStuffObjs(回调)`
- `CalcAllStuffObjTotalHeight(width, &h)` / `GetCurAllStuffObjTotalHeight()`
- `GetCanvasSize()` / `GetViewLTOriginInCanvas()` / `SetViewLTOriginInCanvas(pt)`
- `MoveViewLines(n, bPaint)` — 滚动
- `GetPickRange(&fwd, &bwd)` / `GetCurCaretHitTestStuffObj` / `GetCurCursorHitTestStuffObj`
- `IsFocusOwner / HasFocusOwner`

> **选区模式语义**:`GetCurCaretHitTestStuffObj` 在选区活跃时返回 FALSE——选区模式下编辑器**没有文字光标**(光标引擎处于空挡),键盘操作作用于选区本身(退格/删除=删选区)。撤销"删除选区"命令会**恢复选区**(回到选区模式),此时同样无光标,属预期行为而非缺陷(回归用例 R10 锁定)。

**命令/剪贴板**

- `DoUndoCmd / DoRedoCmd / GetCanUndoCmdCount / GetCanRedoCmdCount / ClearCmdCache`
- `ClearAllContent()` — 运行期清空整篇文档:内部先弃撤销/重做命令(它们可能持有对象指针/所有权),再走事件化擦除,观察者(光标/GIF/布局)安全撤离
- `DoCopy / DoPaste / DoCut / PickAll`
- `ExportDataJson(begin, end, buf, size)` — 导出 §5 JSON
- `SetAttributes(begin, end, attrs, bSetPickState)` — 批量设置字体/颜色

**回调注册**(均返回 id,配 UnReg)

- `RegCSCCItem` — 画布尺寸变化
- `RegVLTOCCItem` — 视口原点变化
- `RegWMMItem` — 消息监视
- `RegCOCCItem` — 光标位置变化

**其他**

- `SetImageCacheTmpDirPath(path)` — 图片缓存临时目录
- `GetDropTarget()` — OLE 拖放目标
- `SetEnterNeedCtrl(b)` — 回车是否需 Ctrl

## 4. 导出目标与约束

- 只导出 **string / image / linefeed**(及 tab)三种数据
- 用户自定义对象不会出现在导出结果中——内容拷贝到其他 HMEditor 实例时,**自定义对象无法恢复**
- 选取起点/终点落在自定义对象内部时,要询问对象是否支持"删除部分";此状态下应支持 Copy
- 自定义对象要支持"选取起终点设到内部"及键盘选取

## 5. 数据交换 JSON 格式

标识串:`"hmeditor_data_exchange_output_format"`(代码:DataExportJson.cpp)

结构:字体表 + 颜色表 + 数据数组,对象内以**索引**引用字体/颜色:

```json
{
    "description": "hmeditor_data_exchange_output_format",
    "ver": "1.0.0.1",
    "fonts": [
        { "lfCharSet": 0, "lfClipPrecision": 0, "lfEscapement": 0,
          "lfFaceName": "微软雅黑",        // UTF-8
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
          "data": { "string": "test_data",      // UTF-8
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

## 6. 私有窗口消息(基址 `WM_USER + 2026`,偏移值见 HMEditorDefs.h)

| 消息                               | 用途                  | wParam                 |
| -------------------------------- | ------------------- | ---------------------- |
| WM_HMEDITOR_DRAWGIFTRIGGER       | GIF 帧推进(内部线程→UI 线程) | HMEditorDrawGifEngine* |
| WM_HMEDITOR_PHYCARET_BLINK1FRAME | 光标闪烁一帧              | HMPhyCaret*            |
| WM_HMEDITOR_PHYCARET_DRAW2ORIGIN | 光标恢复为未绘制态           | HMPhyCaret*            |

宿主 WndProc 只需原样转发(§1 清单),编辑器内部自行校验 wParam 归属(同窗口多编辑器互不干扰)。

## 7. 自定义对象接入(摘要)

1. 从 `StuffObjBase` 派生,实现 GetHeight/GetLength/Show/GetZoomScale 等(完整清单见 Design.md §7;示例:Demo 工程的 `CStuffObjLinkAddr` 超链接对象)
2. 通过 `InsertStuffObj` 插入;注册 `fnCreateStuffObjType` 工厂后可参与 JSON 导入
3. 注意 §4 的导出限制:自定义对象不参与 JSON 导出/导入

## 8. 剪贴板 / 拖放格式

| 格式                                                | 复制写出                            | 粘贴读入              | OLE 拖出 | OLE 拖入 |
| ------------------------------------------------- | ------------------------------- | ----------------- | ------ | ------ |
| CF_UNICODETEXT                                    | ✓(Windows 自动由此合成 CF_TEXT)     | ✓                 | ✗      | ✓      |
| CF_TEXT                                           | —(由上行的系统合成覆盖)                | ✓                 | ✗      | ✓      |
| CF_BITMAP / HBITMAP                               | ✗                               | ✓(DataImportHBITMAP) | ✗      | ✗      |
| `HMEditorDataExportJson`(RegisterClipboardFormat) | ✓                               | ✓                 | ✓      | ✓      |

注:拖出路径(`PickEngineStateMoveStuffObj` → `DoDragDrop`)目前只提供自家 JSON 格式,拖到记事本等外部纯文本目标拿不到文本——需要时可为其增补 `CF_UNICODETEXT`。格式名定义见 `HMEditorDefs.h`。
