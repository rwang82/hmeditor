# HMEditor 对外接口(API)

> 头文件:`hmeditor/inc/HMEditor.h`、`HMEditorGateway.h`、`HMEditorMisc.h`、`ScrollDecorator/HMEditorScrollable.h`
>
> 英文版:[HMEditorAPI.en.md](HMEditorAPI.en.md)(章节编号一致,可对照阅读)。

## 1. 宿主接入步骤

```cpp
#include "HMEditor.h"
#include "HMEditorScrollable.h"                  // 在 ScrollDecorator/ 下,HMEditor.h 不包含它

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
g_editor.UpdateView( hDC, rect );   // Scrollable 无 Update2Wnd(那是裸 HMEditor 的方法)

// 6) 退出前(GDI+ 关闭之前!)
HMEditorShutdown();
Gdiplus::GdiplusShutdown( token );
```

**GDI+ 契约**:GDI+ 生命周期归宿主(宿主负责 `GdiplusStartup/GdiplusShutdown`)。宿主**必须在 `GdiplusShutdown` 之前调用 `HMEditorShutdown()`**(清空 DLL 缓存的全部 GDI+ 图片),否则进程退出时可能崩溃。

## 2. HMEditor / HMEditorScrollable

| 方法                                                    | 说明                                            |
| ----------------------------------------------------- | --------------------------------------------- |
| `AttachWindow(HWND)`                                  | 附着宿主窗口                                        |
| `Move(X, Y, W, H, bRepaint=FALSE)`                    | 视口定位;**宽度变化会触发全量重排**,连续拖拽时内部自动 180ms 防抖合并。注意:Scrollable 的 `Move` 只有四参(无 bRepaint) |
| `GetRect(RECT&)`                                      | 取视口矩形                                         |
| `UpdateView(HDC, RECT)`                               | 把画布内容贴到窗口;`Update2Wnd()` 为 HMEditor 方法,Scrollable 未提供。注意:若物理光标可见且落在矩形内,贴图后它也会被画到**传入的 DC** 上(刷新后恢复光标的钩子)——往内存 DC 离屏渲染时先 `SetPhyCaretVisible(FALSE)` |
| `GetWndMsgSink()`                                     | 消息入口(见 §1)                                    |
| `GetGateway()`                                        | 取全部编辑操作接口(见 §3)                               |
| `FlushPendingLayout()`(Gateway)                       | 宽度防抖未结算时立即结算;Move 后需要即时读画布尺寸/内容高度时调用          |
| `SetScrollBarImageAdaptor(p)` / `SetWheelScrollLines(n)` | Scrollable 专属:滚动条皮肤、滚轮单次滚动行数(默认取系统设置);回车行为在 Gateway:`SetEnterNeedCtrl(b)` |

## 3. HMEditorGateway(编辑操作,全部公开方法:59 个名字、61 个含重载)

**插入/删除**

- `InsertRawTxtData(pos, fontId, color, text)` — 插入文字
- `InsertStuffObj / InsertStuffObjs(pos, obj…)` — 插入对象
- `InsertJsonData(pos, jsonString)` — 按 §5 JSON 导入
- 以上插入类接口与 `ExportDataJson` 收到非法参数(NULL pos / NULL 对象 / 未知字体 id)时:`OutputDebugString` 日志(`HMEditor:` 前缀)+ 返回 FALSE,不断言、不崩溃
- 图片文件加载失败(路径不存在、文件不可读)时同样不崩:`InsertStuffObj / InsertStuffObjs` 拒绝插入(日志 + FALSE,文档不变,被拒对象由引擎释放;整批含一张死图则整批拒绝),`InsertJsonData` 跳过该图片节点、其余内容照常导入。宿主想提前知道可问 `CStuffObjPicGdiplus / CStuffObjPicGif::IsValid()`(R35)
- `DelStuffObjs(index, count)` / `DelStuffObjsPicked()`

**位置(PosObj)**

- `CreatePosObj(x, y, &pos)` / `CreateCurCaretPosObj(&pos)` / `DestroyPosObj(pos)`
- `SetNewCaretPos(pos 或 点)` / `UpdateCaretPos()`
- 插入点只能是 CPosObjStone / CPosObjTxtSeg / CPosObjBegin 三种——**不能把对象插入自定义对象内部**

**查询**

- `GetStuffObjCount / HasStuffObj / EnumStuffObjs(回调)`
- `CalcAllStuffObjTotalHeight(width, &h)` / `GetCurAllStuffObjTotalHeight()`
- `GetCanvasSize()` / `GetViewLTOriginInCanvas()` / `SetViewLTOriginInCanvas(pt)`
- `FlushPendingLayout()` — 结算宽度防抖(说明见 §2)
- `MoveViewLines(n, bPaint)` — 滚动
- `GetPickRange(&fwd, &bwd)` / `GetCurCaretHitTestStuffObj` / `GetCurCursorHitTestStuffObj`
- `IsFocusOwner(type) / HasFocusOwner(type)` — 是否持有 / 是否存在指定类型焦点(`EFOCUSTYPE_KEYBOARD` 等)
- `GetCanvas()` — 画布对象 `HMEditorCanvas*`(位图、绘制原语、画布↔客户区换算;自绘对象与高级宿主用)
- `GetEditorRoot()`(`const` / 非 `const` 两重载)— 引擎根,扩展开发者用(见 doc/Architecture.md)

**焦点与光标显示**(2026-10 聊天骨架新增)

- `HoldKeyboardInputFocus()` — 让本实例持有键盘焦点(策略决定权在宿主:工具栏按钮明确要操作哪个编辑器)。光标闪烁由引擎规则自动跟随(见下一条),宿主不用再藏谁的光标。**注意它只切换编辑器内部的键盘焦点,不是 Windows 焦点**:从工具栏按钮等子窗口的处理函数里插入内容后,Windows 焦点还停在那个按钮上,按键到不了编辑器——宿主要自己 `::SetFocus(宿主窗口)`(鼠标点进编辑器视图时 DLL 会代做,按钮路径不会)
- `IsPhyCaretVisible()` / `SetPhyCaretVisible(b)` — **闪烁规则在引擎里(2026-12-20,R32 锁定):光标只为持有键盘焦点的实例闪烁**——只读显示区不持有键盘焦点,所以从不闪,宿主零参与;焦点切换(点击路径与 `HoldKeyboardInputFocus` 路径)由引擎重新裁定两边光标;光标对象因结构性变化重建后仍服从规则。`SetPhyCaretVisible(FALSE)` 降级为显式覆盖:"即使持有焦点也别闪"(重建后仍保持),`TRUE` 清除。只影响闪烁,不影响选取与滚动
- `SetReadOnly(b)` / `IsReadOnly()` — 禁用输入(被禁言等):消息汇入口直接丢弃键盘、IME 与粘贴/剪切类消息(白名单只放行鼠标移动、左键按下/抬起/双击、滚轮、光标、焦点与三条私有消息——**右键也被丢弃**,只读下点击右键不取焦点;不广播也不吃掉,宿主仍可处理);只读期间没有文字光标(进入即清掉,点击不产生);拖放目标拒绝(`DragEnter/DragOver/Drop` 直接 `DROPEFFECT_NONE`);选取与 `DoCopy` 照常;宿主经 Gateway 插入内容照常(撤销栈的即用即弃见 §3 命令/剪贴板)。**只读显示区的 Ctrl+C 要宿主自己接**:键盘消息在入口就被丢弃,到不了 `WMPClipBoard`——在 WndProc 里判断"该实例是键盘焦点持有者 && Ctrl+C"就调它的 `DoCopy()`(宿主的只读显示区建议就这么接,顺便接 Ctrl+A→`PickAll()`;芯片随 JSON 复制,R33 锁定)

> **选区模式语义**:`GetCurCaretHitTestStuffObj` 在选区活跃时返回 FALSE——选区模式下编辑器**没有文字光标**(光标引擎处于空挡),键盘操作作用于选区本身(退格/删除=删选区)。撤销"删除选区"命令会**恢复选区**(回到选区模式),此时同样无光标,属预期行为而非缺陷(回归用例 **R18 的 A5 子项**锁定:撤销删除选区后恢复选区、无光标,坐标 `SetAttributes` 不依赖光标;R19 覆盖选区删除命令行为。R10 锁的是另一件事——撤销 DELETE 后对象恢复、光标回到对象上)。

**命令/剪贴板**

- `DoUndoCmd / DoRedoCmd / GetCanUndoCmdCount / GetCanRedoCmdCount / ClearCmdCache`
- 只读期间(`SetReadOnly(TRUE)`):命令照常执行但即用即弃,`GetCanUndoCmdCount()` 不增长;进入只读时清空既有撤销/重做缓存
- `ClearAllContent()` — 运行期清空整篇文档:内部先弃撤销/重做命令(它们可能持有对象指针/所有权),再走事件化擦除,观察者(光标/GIF/布局)安全撤离
- `DoCopy / DoPaste / DoCut / PickAll`——`DoPaste` 需要当前光标作为插入点(刚 `ClearAllContent` 还没点击时没有光标:日志 + 不动作,R33)
- `ExportDataJson(begin, end, buf, size)` — 导出 §5 JSON
- `SetAttributes(begin, end, attrs, bSetPickState)` — 批量设置字体/颜色

**回调注册**(Reg 返回 id,UnReg 按 id 注销)

- `RegCSCCItem` / `UnRegCSCCItem` — 画布尺寸变化
- `RegVLTOCCItem` / `UnRegVLTOCCItem` — 视口原点变化
- `RegWMMItem` / `UnRegWMMItem` — 消息监视
- `RegCOCCItem` / `UnRegCOCCItem` — 光标位置变化

**其他**

- `SetImageCacheTmpDirPath(path)` — 图片缓存临时目录
- `GetDropTarget()` — OLE 拖放目标
- `RegStuffObjCreator(typeString, fnCreateStuffObjType)` — 给**本编辑器实例**注册一种自定义类型的 JSON 导入工厂(按 `type` 字符串查表,与内置四类同一机制);接收该类型 JSON(粘贴/拖入/`InsertJsonData`)的每个编辑器都要注册。与对象侧的 `Accept` 覆写配对(§7.1)
- `SetEnterNeedCtrl(b)` — 回车是否需 Ctrl
- `SetViewOriginEngineNeutralGear(b)` / `IsViewOriginEngineInNeutralGear()` — 视口原点引擎"空挡"(可嵌套计数):置位后引擎不再为跟随光标 / 显示新行而自动滚动,滚动位置交由宿主 `SetViewLTOriginInCanvas` / `MoveViewLines` 控制(`MoveViewLines` 内部也会临时进入;画布尺寸变化时的原点夹取不受空挡影响)

## 4. 导出目标与约束

- 内置只导出 **string / image / linefeed**(及 tab);自定义对象**默认**不导出(`Accept` 空体),覆写 `Accept` 写自己的节点并在接收方编辑器上 `RegStuffObjCreator` 注册工厂后即可往返(R31 CustomRoundTrip)
- 没做 `Accept` + 工厂的自定义对象不出现在导出结果中;继承内置类型的(如 `CStuffObjLinkAddr`)按父类型导出——两种情况下**自定义类型都无法恢复**,拷贝到其他 HMEditor 实例时得到的是内置对象或什么都没有。做了两件套的(Demo 的 `CStuffObjMention`)原样往返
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

1. 从 `StuffObjBase` 派生,实现 10 个纯虚函数(契约全表见 Architecture.md §4.1);更省力的是继承一个内置类型再改行为(示例:Demo 工程的 `CStuffObjLinkAddr` 超链接对象,继承 `CStuffObjTxtSeg`)
2. 通过 `InsertStuffObj` 插入;注册 `fnCreateStuffObjType` 工厂后可参与 JSON 导入
3. 注意 §4 的导出限制:自定义对象不参与 JSON 导出/导入

### 7.1 原子对象(芯片):`@mention` 的做法

需要"光标只能在前后、退格一下整块删、点击整体选中"的对象(@mention 芯片、话题标签、卡片占位),**直接派生 `StuffObjBase`**,不要继承 `CStuffObjTxtSeg`(那是文字,光标能进去)。Demo 的 `CStuffObjMention`(`Demo/OutSideStuffObjs/`)是完整样例,回归 R29 `AtomicObject` 锁住了引擎给这类对象的契约。宿主侧只需:

- **几何与绘制**:`GetHeight / GetLength / Show / GetZoomScale`。尺寸用画布字体量:画布 `SetFont(fontId)` 后 `DrawText(..., DT_CALCRECT | DT_SINGLELINE)`(量完把画布字体换回去);缩放时用导出的 `CreateZoomScaledFontId(root, fontId, &zoomed)` 量/画
- **布局**:`_CreateLocationMetaData` 整块放入(放不下交给基类 `_IsNeedNewCanvasLine` 换行,不要在这里返回 FALSE);`_IsNeedMoreSpace` 未放置时报宽度;`_ReleaseSpace` 重置长度;`_DeleteLocationMetaData` 空实现
- **选区**:`_MarkPickDistrict` 用**导出的** `StuffObjBase::IsInRange`——`HMEditorData::GetStuffObjIndex` 没有导出,宿主调不到(DLL 内部对象的写法不能照抄)
- **光标 / PosObj 不用覆写**:基类默认返回 NULL,引擎自动兜底合成 Stone 光标(前后两档)
- **点击**:`IsSupportClickPick()` 返回 TRUE;`_OnWndMsg` 里自己判"按下和抬起都在我的矩形内"(矩形用 `_GetRect`),抬起时通知宿主(Demo 用一个静态回调 `(userId, pParam)`)
- **字体引用**:沿用 TxtSeg 约定——构造前 `AddFontRef`,对象接管这一引用,析构 `ReleaseFontRef`
- **JSON 往返(复制 / 粘贴 / 拖动 / `ExportDataJson` 都走它)**:两件套——① 对象覆写 `Accept(CDataExportJson*)`,范围内(`IsInRange`)时写自己的节点 `{"type":"<你的类型串>","data":{…}}`(`FillTStringToJsonNode` 写字符串);② 接收方编辑器 `RegStuffObjCreator("<类型串>", 工厂)`,工厂按内置工厂的写法读 `data` 节点造对象(字符串用 `CHMUTF82T`,画布取 `pDataImportJson->GetHMEditorRoot()->m_pEditorView->GetCanvas()`)。做完这两步,自定义对象在所有 JSON 路径上原生往返,拖动移动也不再被守卫拦(守卫问 `IsJsonExportable`,记得覆写为 TRUE)。宿主侧用 Json::Value 需要把 jsoncpp 的三个 .cpp 编进宿主工程(DLL 和 Demo 都这么做)
- **发送时取元数据**:芯片既已随 JSON 走,`EnumStuffObjs`(文档顺序)只需按 `GetType()` 认出芯片、经访问器读 id,组成独立的 mention 列表(真实 IM 的载荷形态)。Demo 的 `CollectMentionIds` / `DoSend`。检测用户输入了 `@`:用 `RegWMMItem` 监视 `WM_CHAR`

### 7.2 表情:彩色表情 = 内联图片

GDI+ 的文字渲染只有单色字形,彩色 emoji 只能走图片:宿主 `InsertStuffObj( pos, new CStuffObjPicGdiplus( 表情图路径 ) )`,尺寸跟行高一致(内联图片能力由 R24 锁定,240×240 钳制对 20px 级别的表情图无影响);单色 Unicode 表情当普通文字插入即可。发送时同样靠 `EnumStuffObjs` 把图片对象映射回自己的表情码点。DLL 侧不需要新增任何东西。

## 8. 剪贴板 / 拖放格式

| 格式                                                | 复制写出                            | 粘贴读入              | OLE 拖出 | OLE 拖入 |
| ------------------------------------------------- | ------------------------------- | ----------------- | ------ | ------ |
| CF_UNICODETEXT                                    | ✓(Windows 自动由此合成 CF_TEXT)     | ✓                 | ✗      | ✓      |
| CF_TEXT                                           | —(由上行的系统合成覆盖)                | ✓(经系统合成,代码不直接读) | ✗      | ✓      |
| CF_BITMAP / HBITMAP                               | ✗                               | ✓(DataImportHBITMAP) | ✗      | ✗      |
| `HMEditorDataExportJson`(RegisterClipboardFormat) | ✓                               | ✓                 | ✓      | ✓      |

注:拖出路径(`PickEngineStateMoveStuffObj` → `DoDragDrop`)目前只提供自家 JSON 格式,拖到记事本等外部纯文本目标拿不到文本——需要时可为其增补 `CF_UNICODETEXT`。**拖动移动**(选中后按住拖到另一个位置):拖放数据就是 JSON 导出,所以选区里只要含**不可导出**的对象(`IsJsonExportable` 为 FALSE,即没做 `Accept` + 工厂的自定义对象),DLL 拒绝整次拖动——什么都不删,选区保持原样(R30 DragGuard);做了两件套的自定义对象(如 Demo 的 @mention 芯片)可以正常拖动移动。格式名定义见 `HMEditorDefs.h`。

## 9. HMEditorMisc.h 导出函数

只列带 `HMEDITOR_API` 的(工程无 .def,其余如同文件的 `GetCanvasFontCellHeight` / `IsGifFile` / `IsDirectory` / `IsSameFont` / `GetAsyncKeyStateOverride` / `HMEditorDoCopy` 等为内部函数,宿主请走 Gateway)。多数函数第一参是 `HMEditorRoot*`,用 `GetGateway()->GetEditorRoot()` 取。

| 函数 | 说明 |
| --- | --- |
| **字体 / 度量** | |
| `GetDeskTopDCYPPI()` | 屏幕 Y 向逻辑 DPI(`GetDeviceCaps(LOGPIXELSY)`) |
| `GetPTHeightFromLogFont(const LOGFONT&)` | 返回 LOGFONT 对应的**点高**(pt,`MulDiv(…, 72, 屏幕 YPI)`):`lfHeight<0` 取字符像素高换算;`lfHeight≥0` 先减去内/外行距再换算 |
| `CalcInternalAndExternalLeadingOfFont(HFONT, unsigned int&)` | 实测 HFONT 的 InternalLeading + ExternalLeading 之和 |
| `GetInternalAndExternalLeadingOfLogFont(const LOGFONT&, unsigned int&)` | 同上,按 LOGFONT 查,带静态缓存 |
| `CreateZoomScaledFontId(root, fontIdOrigin, &fontIdScaled)` | 按编辑器当前缩放(`ZOOMSCALE_RAW` 为基准)派生新字体 id(在字体仓库新建对象) |
| **位置处的字体 / 颜色** | |
| `GetCurCaretHitTestFont(root, &fontId)` / `GetCurCaretHitTestTextColor(root, &clr)` | 当前光标处的字体 id / 文字颜色 |
| `GetPosObjHitTestFont(root, pos, &fontId)` / `GetPosObjHitTestTextColor(root, pos, &clr)` | 任意 PosObj 处的字体 id / 文字颜色 |
| **剪贴板纯文本** | |
| `SetClipboardTextT(const tstring&)` | 写纯文本剪贴板(`DoCopy` 的 CF_UNICODETEXT 回退用它) |
| **JSON 导出辅助** | |
| `ExportDataJson(root, begin, end, std::string&)` | §5 JSON 导出的 string 版(Gateway 的 `ExportDataJson` 是两次调用缓冲协议版) |
| `GetPureTextFromDataExport(const Json::Value&, tstring&)` | 从导出 JSON 抽出纯文本 |
| `GetImagePathFromDataExport(const Json::Value&, uIndexImage, tstring&)` | 取导出 JSON 中第 n 张图片的文件路径 |
| `HMEditorDataExportJson2ClipBoard(const std::string&)` | 把一段导出 JSON 写成私有剪贴板格式 |
| **位置 / 插入 / 选取** | |
| `CreatePosObj(root, ptInCanvas, &pos)` | 按画布坐标造 PosObj(与 Gateway 的 `CreatePosObj(x, y, &pos)` 是同一 `LayoutEngine::CreatePosObj` 的两个包装) |
| `InsertRawTextT(root, pos, text, fontId, color, bSetPickState=FALSE)` | 按 PosObj 插入原始文本;`bSetPickState` 是否把插入结果置为选取态 |
| `SetPickState(root, idForward, idBackward)` | 以对象 id 设选区 |
| `GetPickedStuffObjIds(root, deque<unsigned int>&)` | 取当前选区内对象 id 列表 |
| **内置 JSON 工厂**(签名同 `fnCreateStuffObjType`,已在 CfgParam 注册;可作自定义工厂的样例) | |
| `CreateStuffObjString / CreateStuffObjTab / CreateStuffObjImage / CreateStuffObjLineFeed(const Json::Value&, StuffObjBase**, CDataImportJson*)` | 由 §5 JSON 的 `data` 节点造对应内置对象 |
| **测试缝**(回归 harness 用;宿主不需要) | |
| `HMEditorSetKeyStateOverride(vk, nState)` | 引擎所有 Shift / Ctrl 判断经内部 `GetAsyncKeyStateOverride()` 读取:先查此覆盖表,再回退 `GetAsyncKeyState`。`nState`:1 = 强制按下、0 = 强制抬起、-1 = 清除。生产代码从不设置覆盖,行为与直接读系统键状态相同 |
