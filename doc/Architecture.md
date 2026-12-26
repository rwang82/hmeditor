# HMEditor 核心框架架构

> 面向扩展开发者：各系统如何协作、每个核心基类的虚函数契约（派生类必须实现什么、  
> 参数语义）。签名照抄自头文件；定位靠"文件名 + 函数名/类名"（不标行号——行号随改动漂移）。

## 1. 分层总览

```
┌────────────────────────── 宿主窗口（引擎不建窗） ──────────────────────────┐
│  WndProc 显式转发消息 → GetWndMsgSink()->OnWndMsg(...)                     │
│                                                                           │
│  ┌─ 门面层 ──────────────────────────────────────────────────────────┐   │
│  │ HMEditor（对外入口）→ HMEditorGateway（唯一宿主 API 面）           │   │
│  │                        HMEditorRoot（聚合根：new 全部 21 组件）     │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 消息系统 ────────────────────────────────────────────────────────┐   │
│  │ HMEditorWndMsgSink（消息汇=Subject）                              │   │
│  │   └─ 广播 HMEDITORWNDMSGSINK_EVENT_MSG 给全部 WMP* 观察者          │   │
│  │      WMPKeyboardInput / WMPIME / WMPClipboard / WMPCaretObj /      │   │
│  │      WMPCursor / WMPZoomScale / WMPStuffObj / WMPCmd / WMPMisc     │   │
│  │ EditorWndMsgHook（宿主消息监听桥，Gateway RegWMMItem 注册）        │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 数据层 ──────────────────────────────────────────────────────────┐   │
│  │ HMEditorData（deque<StuffObjBase*>，Subject，插删发事件）          │   │
│  │ StuffObjBase+派生 │ StuffObjAttributeBase+派生 │ PosObjBase+派生   │   │
│  │ HMEditorController + HMEditorCmdBase（undo/redo 命令栈,上限 200）  │   │
│  │ DataImport（Json/RawText/HBITMAP）│ DataExport（仅 Json）          │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 排版/绘制层 ─────────────────────────────────────────────────────┐   │
│  │ HMEditorLayoutEngine（行表+HitTest；舞蹈在 LineLayoutUtil）        │   │
│  │ HMEditorView（宿主窗口上的视口矩形，宽度变化 180ms 去抖）          │   │
│  │ HMEditorCanvas（内存 DC 画布 + dirty 区 + canvas↔client 换算）     │   │
│  │ HMEditorDrawStuffObjTrigger（事件→受影响行重画）                   │   │
│  │ FontDepository（字体引用计数仓库）│ PicObjDepositoryTS（图片仓库） │   │
│  └────────────────────────────────────────────────────────────────────┘   │
│  ┌─ 光标/选取/焦点层 ────────────────────────────────────────────────┐   │
│  │ CaretObjBase+派生（逻辑插入位）│ HMEditorCaretEngine + HMPhyCaret  │   │
│  │ HMEditorPickEngine + PickEngineStateBase 状态机（Init/Success/Move）│  │
│  │ HMEditorFocusEngine + HMEditorFocusHive（跨实例焦点房,进程级单例） │   │
│  └────────────────────────────────────────────────────────────────────┘   │
└───────────────────────────────────────────────────────────────────────────┘
```

事件总线贯穿全层：`HMSubject::Notify(id,p1,p2)` → 顺序回调注册的  
`HMObserver::Update(subject,id,p1,p2,&bContinue)`；`*pbContinue=FALSE` 截断广播。  
全部事件 id 及 p1/p2 语义见 `inc/HMEditorEventDefs.h`（逐条注释）。

对外两种形态：`HMEditor`（不带滚动条）与 `HMEditorScrollable` = `HMEditor` + `HMScrollBar`  
（ScrollDecorator/，组合而非继承）：Scrollable 持 `m_pEditor` + 竖向 `m_pScrollBarV`，用一组静态回调  
（画布尺寸 CSCC / 视口原点 VLTOCC / 光标位置 COCC / 消息监视 WMM，及滚动条侧的位置、按钮回调）  
把编辑器状态喂给滚动条，再把滚动条消息翻回编辑器消息（`HMSBWndMsg2EditorWndMsg`）；  
滚轮归谁处理由 `_IsDealMouseWheel` 决定。滚动条自绘皮肤（`HMScrollBarImageAdaptorBase` 换肤），  
区域分 Start/End 按钮、两端空白、Thumb 滑块（`ENUMSBDISTRICT`）。

## 2. 启动装配线

```
宿主: new HMEditor()
  ├─ HMEditor::HMEditor()                          src/HMEditor.cpp
  │   ├─ new HMEditorRoot()                        逐个 new 全部组件
  │   │   src/HMEditorRoot.cpp
  │   │   └─ _Initial() 全部观察者注册（装配线）    src/HMEditorRoot.cpp
  │   │       Data->Register( PickEngine/LayoutEngine/CaretEngine/
  │   │                     DrawStuffObjTrigger/DrawGifEngine )
  │   │       WndMsgSink->Register( WMPMisc/WMPCursor/WMPZoomScale/PickEngine/
  │   │         CaretEngine/DrawGifEngine/FocusEngine/WMPCaretObj/WMPStuffObj/
  │   │         WMPCmd/WMPClipboard/WMPKeyboardInput/WMPIME )
  │   │         ★ WMP 注册顺序 = 消息处理优先级
  │   │       View->Register( LayoutEngine/CaretEngine/DrawGifEngine/DrawTrigger )
  │   │       Canvas->Register( CaretEngine/ViewOriginEngine )
  │   │       PickEngine->Register( CaretEngine/ViewOriginEngine )
  │   │       CaretEngine->Register( ViewOriginEngine/PickEngine )
  │   │       CfgParam->Register( LayoutEngine/DrawStuffObjTrigger/CaretEngine/Controller )
  │   └─ new HMEditorGateway(root)                 src/HMEditorGateway.cpp
  │       └─ _Init(): Canvas->Register(CanvasMonitor);
  │                   WndMsgSink->Register(EditorWndMsgHook);
  │                   CaretEngine->Register(CaretMonitor); DropTarget 注册 3 格式
  ├─ AttachWindow(hWnd)   → View 记 HWND + 发 ATTACHWINDOW 事件
  └─ Move(x,y,w,h)        → 宽度变化去抖后发 VIEW_EVENT_MOVE → LayoutEngine 首排

销毁: ~HMEditorRoot 先对 7 个 Subject EraseAllRegister() 割断观察者链，
      再逐个 delete（防悬垂分发，src/HMEditorRoot.cpp）
进程收尾: HMEditorShutdown() 清图片缓存 —— 必须在 GdiplusShutdown 之前
```

### 2.1 WMP 职责（按注册顺序 = 消费优先级，先到先吃）

| WMP | 职责 |
|---|---|
| `HMEditorWMPMisc` | 焦点、左右键杂项 |
| `HMEditorWMPCursor` | 光标下对象的机会处理 |
| `HMEditorWMPZoomScale` | Ctrl+滚轮缩放 |
| `HMEditorWMPCaretObj` | 当前光标对象处理消息（"删整段还是删一个字符"由它决定） |
| `HMEditorWMPStuffObj` | 每个内容对象都有机会处理消息（自定义对象响应点击的入口） |
| `HMEditorWMPCmd` | 撤销/重做触发 |
| `HMEditorWMPClipBoard` | 剪贴板交换（Ctrl+C/V/X） |
| `HMEditorWMPKeyboardInput` | 键盘输入（WM_CHAR / BACK / DELETE / RETURN / TAB…） |
| `HMEditorWMPIME` | 输入法合成窗位置 |

通用形态：校验焦点 → 置 `m_bEatWndMsg` → 调 Controller 命令或引擎 API（边界细节见 §3.6）。

## 3. 运行时核心流程

### 3.1 字符输入（输入 'a'）

```
宿主 WndProc → WndMsgSink->OnWndMsg(...)              Demo/Demo.cpp
  → HMEditorWndMsgSink::OnWndMsg                       src/HMEditorWndMsgSink.cpp
     构造 HMEditorWndMsg（含 m_bEatWndMsg/m_lRes 回写通道）→ Notify 广播
  → HMEditorWMPKeyboardInput::Update                   src/HMEditorWMPKeyboardInput.cpp
     WM_CHAR 分支 _On_WM_CHAR():
       1. FocusHive->IsIAmHere(KEYBOARD)? 非键盘焦点直接丢弃
       2. 过滤控制字符/Ctrl 组合
       3. CaretEngine->GetCurCaretObj()->GetInsertPoint(uInsertPoint)
          （有选区先 ExecuteCmd<CCmdDeletePickedObjs> 再取）
       4. new CStuffObjTxtSeg(字符, 当前 FontId/TextColor, Canvas)
       5. Controller->ExecuteCmd<CCmdInsertStuffObjArray>(...)
          → HMEditorData::InsertStuffObjs（复数：数组一次入容器）  src/HMEditorData.cpp
          → Notify(INSERT_STUFFOBJS, &容器, uIndex)
          （单数 InsertStuffObj / INSERT_STUFFOBJ 不在此链路上）
       6. 事件扇出:
          LayoutEngine 排版（委托 LineLayoutUtil 协商，见 §3.7）
          DrawStuffObjTrigger 重画受影响行（pStuffObj->Show(...)）
          CaretEngine 光标前移
```

WM_KEYDOWN 的 BACK/DELETE/RETURN/TAB/INSERT 分支同文件（`_On_VK_*`）。  
删除键特殊：先让 `pStuffObj->CreateCaretObj(...)->OnWndMsg(...)` 有机会吃消息  
（"删整段还是删一个字符"由 CaretObj 决定）。

### 3.2 绘制与 dirty

```
写入: StuffObj::Show(root, canvas) → Canvas::DrawText/DrawImage/...
        每个 Draw* 先画到内存 DC → 与视口求交:
          bUpdate2View==TRUE → 立即 BitBlt 上屏
          否则               → _AddDirtyArea(rc) 只记脏区
                            src/HMEditorCanvas.cpp
提交: Canvas::UpdateCanvas2View()                    src/HMEditorCanvas.cpp
        → 全部脏区并集 ∩ 视口 → BitBlt 到窗口 DC（`_UpdateRect2View`）
        → 前后发 UPDATERECT2VIEW_BEGIN/END
          （CaretEngine 只在 END 重画落在刷新区内的物理光标；BEGIN 处理为空——
            闪烁线程只 PostMessage，贴图期间不会直接画，src/HMEditorCaretEngine.cpp）
抑制: AddStopUpdate2ViewRefCount/Release...（批量绘制暂停上屏）
```

### 3.3 选取（PickEngine 状态机）

```
                    LBUTTONDOWN(点在已选内容上)
        ┌──────────────────────────────────────┐
        ▼                                      │
  ┌─ EPICKSTATE_INIT ──拖选/Shift+方向键──┐    │
  │  未选取态:                            │    │
  │   LBUTTONDOWN→定起点                  │    │
  │   MOUSEMOVE→_HitTestPickEnd           │    │
  │   Ctrl+A→PickAll                     ▼    ▼
  │                          ┌─ EPICKSTATE_PICK_SUCCESS ─┐
  │  起终点存在且不等 ──────→│  已选取态: 点击重置/方向键 │
  │                          │  调端点/复制剪切          │
  │                          └────────┬─────────────────┘
  │                                   │ 按住已选内容拖动
  │                                   ▼ (m_ptLBtnDownMoveBegin 有值)
  │                        ┌─ EPICKSTATE_MOVE_STUFFOBJ ─┐
  └──── 起终点相等/清空 ←──│  OLE DragDrop 拖放         │
                           └────────────────────────────┘
  迁移判定: _CheckPickEngineState()  src/HMEditorPickEngine.cpp
  差量重绘: _DrawStuffObjState() 对新旧命中集合调
            pStuffObj->_MarkPickDistrict/_ClearPickDistrict + Show
  数据联动: PickEngine 也观察 Data 的插删事件——被删对象是选区端点时收缩/取消
```

### 3.4 IME

```
WndMsgSink → HMEditorWMPIME::Update                   src/HMEditorWMPIME.cpp
  WM_IME_STARTCOMPOSITION / IMN_OPENCANDIDATE
    → MoveCandiateWindow2CaretPos()
       → CurCaretObj->CalcPosition(ptInCanvas, h)     ← CaretObjBase 纯虚在此被用
       → Canvas::PointCanvas2Client
       → ImmSetCompositionWindow(CFS_POINT, 光标底部)
       → ImmSetCompositionFont(缩放后字体)
  WM_IME_COMPOSITION: ImmGetCompositionString(GCS_COMPSTR) 驱动候选窗跟随
  确认串最终以 WM_CHAR 序列回流 3.1 流程
```

### 3.5 剪贴板

```
Ctrl+C/V/X → WMPClipboard 置 m_bEatWndMsg → HMEditorDoCopy/DoPaste/DoCut
复制: HMEditorDoCopy                                        src/HMEditorMisc.cpp
      PickEngine::GetPickRange → ::ExportDataJson(range) → CDataExportJson::Visit
      → 各对象 Accept(Visitor)（不走 CloneInRange）→ 私有 JSON 格式 + CF_UNICODETEXT 回退
粘贴: ClipBoardPasteEngine::DoPaste     src/ClipboardPasteEngine.cpp
        1. 按 builder 优先级遍历（Json > UnicodeText > HBITMAP）
        2. importer->CanImport2Editor()
        3. 有选区先删除
        4. CurCaretObj->CreatePosObj() → importer->DoImport2Editor(pPosObj)
```

### 3.6 与宿主的边界（WMP* 前缀的真相）

- 引擎**不建窗、不子类化**：宿主 WndProc 显式调 `GetWndMsgSink()->OnWndMsg(..., &bEat)`，  
  `bEat==TRUE` 时宿主不 DefWindowProc
- 只读闸门在广播**之前**（`HMEditorWndMsgSink::OnWndMsg` → `_IsAllowedInReadOnly`）：只读期间白名单之外的消息（键盘、IME、粘贴/剪切键路径、右键……）直接丢弃——不广播也不吃掉，宿主仍可处理；白名单与宿主要自己接的 Ctrl+C 见 HMEditorAPI.md §3
- **WMP* 系列 = hmeditor 版的 WndMsgProcessor**：不是继承一个 WMP 基类，而是若干  
  HMObserver 具体类，各认领一组消息；通用形态 = "校验焦点 → 置 m_bEatWndMsg →  
  调 Controller 命令或引擎 API"
- 三条内部线程消息（GIF 定时器/光标闪烁；基址 `WM_USER+2026`，实际为 +2027..+2029）Post 回宿主 WndProc  
  再进同一条广播链（Demo/Demo.cpp 必须转发）：`WM_HMEDITOR_DRAWGIFTRIGGER /
  WM_HMEDITOR_PHYCARET_BLINK1FRAME / WM_HMEDITOR_PHYCARET_DRAW2ORIGIN`
- 光标闪烁规则（R32）：只为键盘焦点持有者闪烁（`_IsPhyCaretWanted`：FocusHive + 宿主覆盖位），每次光标移动/重建重新裁定；键盘焦点切换统一走 `FocusEngine::TakeKeyboardFocus()`（点击路径与 `Gateway::HoldKeyboardInputFocus` 共用），它重新裁定前一个持有者与本实例的两边光标
- 修饰键（Shift / Ctrl）读取统一经 `GetAsyncKeyStateOverride`（HMEditorMisc.h：先查测试覆盖表，再回退 `::GetAsyncKeyState`）；回归 harness 用导出 `HMEditorSetKeyStateOverride` 注入按住/放开
- 多编辑器路由策略（Demo/Demo.cpp 现为单编辑器形态，路由骨架不变）：键盘/IME 只发给 KEYBOARD 焦点拥有者，鼠标/焦点/GIF 广播给全部；只读显示区作为持有者时宿主自己应答 Ctrl+C / Ctrl+A，其余吞掉

### 3.7 排版（LayoutEngine 委托 LineLayoutUtil；TxtSeg 按 TxtBreaker 断段）

```
触发: Data 插删 / 缩放变化 / View MOVE → LayoutEngine::Update 分发     src/HMEditorLayoutEngine.cpp
      _OnHMEDITORDATA_EVENT_INSERT_STUFFOBJS() / _INSERT_STUFFOBJ()
      _OnHMEDITORDATA_EVENT_ZOOMSCALE_CHANGE() / _OnHMEDITORVIEW_EVENT_MOVE() 等
重排: HMEditorLayoutEngine::_CalcStuffObjPosition(container)
        → _Clear() 清旧行表（LineLayoutUtil::Clear）
        → 逐对象 _CalcNewStuffObjPosition(pStuffObj, 画布宽)
          → LineLayoutUtil::CalcStuffObjPosition(obj, root, 画布宽, 缩放, 行表)
            （Common/LineLayoutUtil.h：纯静态工具——编辑器行表与"消息块内部布局"
              共用同一份 offer / new-line / eat 舞蹈与行表簿记）

一行内的协商（Common/LineLayoutUtil.cpp）:
  _ReleaseSpace() 清上次布局 → _SetZoomScale(缩放, root)
  while _IsNeedMoreSpace(&uSpaceNeed):
      _IsNeedNewCanvasLine(uPosStart, uSpaceOffer, uSpaceNeed)? → PushBackNewLine()
      _EatSpace(uLineIndex, uPosStart, uSpaceOffer, &uSpaceEat)             src/StuffObjBase.cpp
        → _CreateLocationMetaData(...)  对象回吐 uSpaceEat（吃不完 = 下轮要新行）
  行表 = deque<CanvasLineInfo>；GetLineCount / GetLineTopPositon / GetTotalHeight /
  LineInfo2LineIndex 供 HitTest、光标定位、滚动、选取统一查询

TxtSeg 的段式断行（2026-10 落地，R15/R16 锁定）:
  Common/TxtBreaker::Break → deque<TxtBreakSeg>，缓存在 CStuffObjTxtSeg::m_containerSeg
                                              （_UpdateAllCharWidth 内重建，StuffObjTxtSeg.cpp）
    段分类规则（SPACE / CJK / WORD / PUNCT）与取舍见 Design.md §6；禁则（PUNCT 段的两个标志）
    落在两处：`_CreateLocationMetaData` 里推移（回退本次填充的最后一段）与前瞻，
    `_IsNeedNewCanvasLine` 里按两段算宽度——保证协商循环在吃之前就换行（R28 Kinsoku）
  CStuffObjTxtSeg::_CreateLocationMetaData                                  StuffObjTxtSeg.cpp
    贪心整段填充；整段放不下 → 逐字符应急填充（行首强制放入首字）
```

### 3.8 数据交换（导出 visitor / 导入器 / 拖放）

```
导出（访问者）: Gateway::ExportDataJson(range) → ::ExportDataJson → CDataExportJson::Visit(pStuffObj)
                → pStuffObj->Accept(this)，每种对象自己输出        DataExport/DataExportJson.cpp
                基类 HMEditorDataExportBase 只有纯虚 Visit；要出别的格式（xml / 二进制）：
                派生 CDataExportXXX，并给 StuffObjBase 加对应 Accept(CDataExportXXX*) 虚函数
                只携带 string / image / tab / linefeed；自定义对象默认不参与（Accept 空体）
导入:            HMEditorDataImportBase 派生三个：DataImportJson / DataImportRawTextT / DataImportHBITMAP
                剪贴板适配 ClipBoardDataImportBuilder{Json,UnicodeText,HBITMAP}，粘贴按此优先级遍历
                CanImport2Editor → DoImport2Editor（流程见 §3.5）     src/HMEditorMisc.cpp
                JSON 导入的对象工厂按类型注册（fnCreateStuffObjType，内置四个见 API 文档 §9）
拖放（OLE）:     Drag 侧 HMEditorDragData(IDataObject) / HMEditorDropSource(IDropSource)
                / HMEditorEnumFormateEtc(IEnumFORMATETC)，仅提供私有 JSON 格式
                                                         src/PickEngineStateMoveStuffObj.cpp
                Drop 侧 HMEditorDropTarget + CFDropTargetBase 派生三个 target：
                CCFHMEditorJsonDropTarget / CCFUnicodeTextDropTarget / CCFTextDropTarget
                （三入口在只读下直接 DROPEFFECT_NONE）
                                                                src/HMEditorGateway.cpp
```

## 4. 核心基类虚函数契约（扩展点）

### 4.1 StuffObjBase —— 内容对象根类（inc/StuffObjBase.h）

**公开纯虚（必须实现）**

| 签名                                                                                                              | 参数语义                                                                         | 派生类义务                       |
| --------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------------------- | --------------------------- |
| `virtual unsigned int GetHeight() = 0;`                                                                         | —                                                                            | 返回当前缩放下占用的行高（px）            |
| `virtual unsigned int GetLength() = 0;`                                                                         | —                                                                            | 返回 X 向占宽（px）或长度度量           |
| `virtual void Show( HMEditorRoot* pEditorRoot, HMEditorCanvas* pEditorCanvas, BOOL bUpdate2View = FALSE ) = 0;` | root=引擎上下文；canvas=用其 DrawText/DrawImage/FillRect 绘制；TRUE=立即上屏，FALSE=只记 dirty | 把自绘内容画到 canvas              |
| `virtual unsigned int GetZoomScale() = 0;`                                                                      | —                                                                            | 返回当前缩放（ZOOMSCALE_RAW=10 基准） |

**受保护纯虚（框架 friend 调用，必须实现）**

| 签名                                                                                                                                                                 | 语义                                                                                                                                                      |
| ------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `virtual void _DeleteLocationMetaData( void* pMetaData ) = 0;`                                                                                                     | 释放 `_CreateLocationMetaData` 产出的行级布局元数据                                                                                                                 |
| `virtual BOOL _CreateLocationMetaData( unsigned int uLineNum, unsigned int uPosStart, unsigned int uSpaceOffer, unsigned int& uSpaceEat, void** ppMetaData ) = 0;` | **排版回调**：排版时经 `StuffObjBase::_EatSpace`（src/StuffObjBase.cpp）调用，舞蹈本体在 `LineLayoutUtil::CalcStuffObjPosition`（§3.7）。uLineNum=行号；uPosStart=行内起始 x；uSpaceOffer=本行剩余可用宽。经 `uSpaceEat` 回吐实际吃掉的宽（吃不完=要折行）；`ppMetaData` 输出行级元数据（如 TxtSeg 记录本行放了哪些字符） |
| `virtual void _MarkPickDistrict( HMEditorRoot* pEditorRoot, const PosObjBase* pPosObjForward, const PosObjBase* pPosObjBackward, BOOL& bStateChanged ) = 0;`       | 选区 [forward,backward] 与本对象求交，标记内部被选区间（TxtSeg 记字符区间）；`bStateChanged` 回写是否变化（供差量重绘）                                                                       |
| `virtual void _ClearPickDistrict() = 0;`                                                                                                                           | 清选取标记并恢复普通显示                                                                                                                                            |
| `virtual void _SetZoomScale( unsigned int uZoomScale, HMEditorRoot* pEditorRoot ) = 0;`                                                                            | 缩放变化时重建内部度量（字体/图片尺寸）                                                                                                                                    |
| `virtual void _SetAttribute( const StuffObjAttributeBase* pStuffObjAttribute, HMEditorRoot* pEditorRoot ) = 0;`                                                    | 应用一个属性（dynamic_cast 判型，不认识的返回不应用）                                                                                                                       |


**带默认体（可选覆写）**

| 签名                                                                                                  | 默认行为                                  |
| --------------------------------------------------------------------------------------------------- | ------------------------------------- |
| `virtual unsigned int GetType() const`                                                              | 返回 `STUFFOBJTYPE_UNKNOWN`（应覆写返回类型 ID） |
| `virtual BOOL IsSupportClickPick()`                                                                 | FALSE（图片类覆写 TRUE=支持点击整体选取）            |
| `virtual void Accept( CDataExportJson* ) const`                                                     | 空（导出 Visitor 钩子，要导出的类型覆写）             |
| `virtual BOOL IsJsonExportable() const`                                                             | FALSE（内置五类覆写 TRUE；拖动移动的守卫问它——不能随 JSON 走的对象不移动）            |
| `virtual BOOL CloneInRange( PosObj 始, PosObj 终, root, StuffObjBase** 出 ) const`                     | FALSE（**支持复制/克隆区间则必须覆写**）             |
| `virtual BOOL CloneForwardHalfPart / CloneBackwardHalfPart( PosObj, root, 出 ) const`                | cpp 有默认实现（折行对象的前/后半克隆）                |
| `virtual BOOL GetBeginPos / GetEndPos( unsigned int& uCLIndex, unsigned int& uXPosInCanvas ) const` | 行号与画布 x 坐标输出                          |
| `virtual void GetAttributes( stuffobjattri_container_type&, const HMEditorRoot* ) const`            | 空（导出属性集；调用方负责清容器）                     |
| protected: `_CreateCaretObj(uLineNum, xPosHitInCanvas, root)`                                       | 默认返回 NULL（Stone 由 CaretEngine 兜底合成）；TxtSeg 覆写造字符级光标、LineFeed 覆写造 Stone |
| protected: `_CreatePosObj(uLineNum, xPosHitInCanvas, root)`                                         | 命中本对象时的 PosObj 工厂                     |
| protected: `_IsNeedNewCanvasLine / _ReleaseSpace / _IsNeedMoreSpace`                                | 折行协商钩子                                |
| protected: `_OnWndMsg( HMEditorWndMsg*, HMEditorRoot* )`                                            | 空；HitTest 命中本对象后回调（如链接对象响应点击）         |
| protected: `_GetHCursor()`                                                                          | NULL；悬停本对象时的光标句柄                      |

已知派生：`CStuffObjTxtSeg / CStuffObjPicGdiplus / CStuffObjPicGif /
CStuffObjLineFeed / CStuffObjTab`（hmeditor/StuffObjs/）、`CStuffObjLinkAddr`
（Demo/OutSideStuffObjs/，继承 `CStuffObjTxtSeg`、只覆写 Show/GetType/点选等，证明可在 DLL 外扩展）。

### 4.2 CaretObjBase —— 逻辑光标（inc/CaretObjBase.h）

构造注入 `HMEditorRoot*` + `uXPosHitTest`（命中 x）。核心接口全纯虚（必须实现）：

| 签名                                                                                             | 语义                                                                                                                            |
| ---------------------------------------------------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------- |
| `virtual BOOL CalcPosition( POINT& ptCaretInCanvas, unsigned int& uCaretHeightInCanvas ) = 0;` | 输出画布坐标系的光标位置与高度（物理光标与 IME 候选窗定位都靠它）                                                                                           |
| `virtual BOOL GetInsertPoint( unsigned int& uStuffObjIndex ) = 0;`                             | 输入插入点：新对象插到 HMEditorData 容器的哪个下标                                                                                              |
| `virtual BOOL GetBackPoint( unsigned int& uStuffObjIndex ) = 0;`                               | Backspace 删除点下标                                                                                                               |
| `virtual BOOL GetDeletePoint( unsigned int& uStuffObjIndex ) = 0;`                             | Delete 删除点下标                                                                                                                  |
| `virtual BOOL GetHitStuffObjId( unsigned int& uStuffObjId ) = 0;`                              | 光标命中的 StuffObj id                                                                                                             |
| `virtual PosObjBase* CreatePosObj() = 0;`                                                      | 把光标位置固化成 PosObj（调用方 delete）                                                                                                   |
| `virtual BOOL _MoveStep( ENUMDIRECTIONTYPE eDirection ) = 0;`（private，friend CaretEngine）      | 左右方向键步进（EDIRECTION_FORWARD/BACKWORD）                                                                                          |
| `virtual void OnWndMsg( HWND, message, wParam, lParam, long* plFlag )`（**带默认体**）               | CaretObj 参与当前键盘消息：`*plFlag` 置 `CARETOBJ_OWMFLAG_EATWNDMSG` 吃掉消息（TxtSeg 用于决定"删整段还是删一个字符"，src/HMEditorWMPKeyboardInput.cpp） |

派生：`CaretObjTxtSeg / CaretObjStone / CaretObjBegin`。  
物理闪烁光标是 `HMPhyCaret`（非多态类，独立线程 XOR 闪烁）。

### 4.3 PosObjBase —— 文档位置锚点（inc/PositionObj.h）

全纯虚。文档位置的"可执行锚点"：既能量化为坐标也能直接执行插入。

| 签名                                                                              | 语义             |
| ------------------------------------------------------------------------------- | -------------- |
| `GetType()`                                                                     | POSOBJTYPE\_*  |
| `HitTest( unsigned int& uStuffObjIndex )`                                       | 该位置命中的容器下标     |
| `GetPickStartStuffObjIndex / GetPickEndStuffObjIndex`                           | 选取起/终下标        |
| `GetPosition( uCLIndex&, uXPosInCanvas&, uStuffObjHeight&, root )`              | 量化为行号+画布 x+对象高 |
| `Clone()`                                                                       | 深拷贝（调用方接管）     |
| `MoveStep( ENUMDIRECTIONTYPE, root )`                                           | 方向键步进          |
| `InsertStuffObj( root, StuffObjBase* )` / `InsertStuffObjs( root, ary, count )` | 在此位置执行插入       |

派生：`CPosObjTxtSeg / CPosObjStone / CPosObjBegin`。

### 4.4 StuffObjAttributeBase —— 属性（inc/StuffObjAttributeBase.h）

```cpp
virtual unsigned int GetType() const = 0;          // STUFFOBJATTRIBUTETYPE_FONT/_TEXT_COLOR
virtual StuffObjAttributeBase* Clone() const = 0;  // 深拷贝，调用方接管所有权
```

派生：`StuffObjAttriFont / StuffObjAttriTxtClr`。

### 4.5 HMEditorCmdBase —— 命令（undo/redo 单元，inc/HMEditorCmdBase.h）

```cpp
virtual BOOL Execute() = 0;    // 应用：改数据（必须经 HMEditorData API，从而发事件）
virtual BOOL Rollback() = 0;   // 撤销恢复
```

Controller 的 `ExecuteCmd<cls,args...>` 负责 new 命令→执行→成功入栈（上限 `MAX_CMD_CACHE_COUNT` = 200，超限先丢最老）。  
派生（hmeditor/EditorCmds/，共 9 个）：

| 命令 | 效果 | Rollback 要点 |
|---|---|---|
| `CCmdInsertTxtDataToTxtSeg` | 在已有文字段内插入文字 | 恢复原段 |
| `CCmdInsertStuffObjArray` | 向文档插入一组对象 | 移除插入的对象 |
| `CCmdInsertStuffObjArrayToTxtSeg` | 在文字段内部位置插入对象数组（原段被拆开） | 合回原段 |
| `CCmdDeleteStuffObj` | 删一个对象（`EOPTYPE_BACK` / `EOPTYPE_DELETE`） | 按 BACK/DELETE 把光标放回对象尾/首 |
| `CCmdDeleteStuffObjById` | 按 id 删一组对象 | 恢复对象 |
| `CCmdDeleteTxtDataInTxtSeg` | 删文字段内一段字符 | 恢复文字 |
| `CCmdDeleteStuffObjArray` | 删一段连续区间内的对象 | 恢复对象（取消选区；不触碰光标） |
| `CCmdDeletePickedObjs` | 删当前选区 | 恢复选区（回到选区模式，无文字光标） |
| `CCmdSetAttribute` | 批量设置字体/颜色属性 | 恢复原属性 |

### 4.6 PickEngineStateBase —— 选取状态机状态（inc/HMEditorPickEngine.h）

```cpp
virtual void On_HMEDITORWNDMSGSINK_EVENT_MSG( void* pSubject, UINT idEvent,
    LPARAM pEventParam, LPARAM pEventParam2, BOOL* pbContinue ) = 0;
    // pEventParam = HMEditorWndMsg*；*pbContinue=FALSE 终止后续观察者链
virtual void ReSet() = 0;
```

派生恰好三个：`CPickEngineStateInit / PickSuccess / MoveStuffObj`（见 §3.3 状态图）。

### 4.7 WndMsgSinkBase / HMObserver —— 消息与事件（inc/WndMsgSinkBase.h）

```cpp
// 消息汇（引擎与宿主窗口的边界）
virtual LRESULT OnWndMsg( HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam,
    BOOL* pbEatWndMsg ) = 0;   // *pbEatWndMsg=TRUE → 宿主不再 DefWindowProc；返回值=消息结果

// 事件观察者（Common/PatternObserver.h）
virtual void Update( void* pSubject, UINT idEvent, LPARAM pEventParam,
    LPARAM pEventParam2, BOOL* pbContinue ) = 0;   // *pbContinue=FALSE 截断广播
```

### 4.8 PicObjBase —— 图片对象（inc/PicObjBase.h）

```cpp
virtual BOOL IsValid() = 0;
virtual SIZE GetSize() = 0;
virtual unsigned int GetType() = 0;   // PICOBJTYPE_BMP/GIF/GDIPLUS
```

派生：`PicBmpObject / PicGdipObject / PicGifObject`。

## 5. 宿主接线（指针）

接入步骤、必须转发的消息清单、GDI+ 契约以 **doc/HMEditorAPI.md §1** 为准，这里不重复。Demo 里的对应落点都在 `Demo/Demo.cpp`：实例 `g_editorInput`（Scrollable 包装，聊天输入框）；`InitInstance` 里 `AttachWindow` / `Move` / `SetEnterNeedCtrl(FALSE)` / `RegCOCCItem`（回调里**只**在空↔非空翻转时重绘输入卡片：发送键颜色、placeholder——这个回调每次光标位置变化都发，不只翻转；不加判断就是每个字符一次全卡片重画，2026-12-26 的闪烁回归就是这么来的）。重画模型：引擎从不 `InvalidateRect` 宿主，打字路径是引擎把脏矩形直接 Blt 到屏；宿主的 `WM_PAINT` 整帧离屏 compose 后一次 `BitBlt`（中间态不上屏），且只 compose 更新区涉及的部分（滚动条淡出 tick 每 30ms 一次，不能付整帧的代价）/ 注册 `CStuffObjMention` 的 JSON 工厂；`WndProc` 里键盘/IME 只路由给焦点拥有者、"@" 图标按钮插入芯片、Enter 直接发送（Shift+Enter 换行交给引擎）；输入卡片高度跟 `GetCurAllStuffObjTotalHeight()` 走——引擎画布只增不减（`GrowToCover`），内容变矮时 CSCC 不触发，所以宿主用 120ms 轻量 tick 读这个 O(1) 缓存值而不是靠回调；`_tWinMain` 消息循环结束后 `HMEditorShutdown()` 在 `GdiplusShutdown` 之前；芯片点击回调 `OnMentionClicked`；发送 `DoSend` 走 `ExportDataJson` → 宿主 `ParseMessageJson`（string / image / mention 三类节点）→ `CChatList` 渲染气泡，`CollectMentionIds`（`EnumStuffObjs` 回调）只收集 id 做元数据（芯片本身随 JSON 走）。消息列表 `CChatList`（Demo/ChatList.cpp，约 450 行）是宿主代码，不在 DLL 内——与 README 的定位一致：DLL 只管输入框。

## 6. 事件总线速查（HMEditorEventDefs.h）

| 事件                                                             | p1 / p2                  | 主要订阅者                                           |
| -------------------------------------------------------------- | ------------------------ | ----------------------------------------------- |
| `WNDMSGSINK_EVENT_MSG`                                         | `HMEditorWndMsg*` / —    | 全部 WMP*、PickEngine、FocusEngine                  |
| `DATA_EVENT_INSERT_STUFFOBJ(S)`                                | `StuffObjBase*` / uIndex | LayoutEngine、DrawTrigger、CaretEngine、PickEngine |
| `DATA_EVENT_ERASING_STUFFOBJ(S)`                               | 同上                       | 同上                                              |
| `DATA_EVENT_ZOOMSCALE_CHANGE`                                  | —                        | 全局重排重绘                                          |
| `CFGPARAM_EVENT_READONLY_CHANGE`                               | 新只读态 / 旧只读态        | CaretEngine（进入只读即清光标；`_SetNewCaretPos` 在只读下拒绝任何光标）、Controller（进入只读清缓存并停止缓存命令） |
| `CANVAS_EVENT_UPDATERECT2VIEW_BEGIN/END`                       | rect                     | CaretEngine（END 时重画物理光标；BEGIN 无动作）          |
| `CARETENGINE_EVENT_CARETOBJ_CHANGING/MOVE/UPDATECARETPOS`      | —                        | ViewOriginEngine、CaretMonitor                   |
| `PICKENGINE_EVENT_STATE_CHANGED/SETPICKENDPOS/PICKENDPOS_MOVE` | —                        | CaretEngine、ViewOriginEngine                    |
| `VIEW_EVENT_MOVE/SIZE/ATTACHWINDOW`                            | rect / hwnd              | LayoutEngine 等                                  |
| `CANVAS_EVENT_CANVASSIZE/SETVIEWLTORIGININCANVAS`              | —                        | 视口滚动联动                                          |
