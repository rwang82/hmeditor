# HMEditor 设计文档


## 1. 总体架构(MVC)

| 角色 | 类 |
|---|---|
| Model | HMEditorData(存放全部内容对象) |
| View | HMEditorView / HMEditorCanvas / HMEditorDrawStuffObjTrigger |
| Controller | HMEditorController(命令容器) |

**核心原则**:对 HMEditorData 的**写操作只能由** HMEditorController 持有的 Command 执行;其他对象只能用读接口(查询等)。HMEditorData 内部对象发生增/删/属性变化时抛出事件,DrawStuffObjTrigger 接收事件并把受影响对象画到 Canvas,最终由 Canvas 贴到 Windows 窗口。

## 2. 三个入口类

| 类 | 职责 |
|---|---|
| HMEditorScrollable | 导出给外部用的编辑器实例类(带滚动条) |
| HMEditor | 不带滚动条的编辑器(加滚动条即组合成 Scrollable) |
| HMEditorRoot | 每个编辑器的资源根节点(HMEditor 的成员)。**拿到它就能访问所有内部资源的公开接口**——外部深层次扩展必经之路(经 `Gateway::GetEditorRoot()`) |

HMEditor 对内持 `HMEditorRoot*`(内部资源),对外持 `HMEditorGateway*`(功能封装成的易用接口);HMEditorMisc.h 中另有若干 C 接口给外部使用。

## 3. Root 成员职责表

| 成员 | 职责 |
|---|---|
| HMEditorData* | 存放内部所有对象 |
| HMEditorView* | 显示区域;其成员 HMEditorCanvas 缓存全部内容位图 |
| HMEditorController* | 内容修改命令的容器(Undo/Redo) |
| HMEditorWndMsgSink* | 把 Windows 消息引进来驱动编辑器 |
| HMEditorLayoutEngine* | 所有对象的布局(排版)信息 |
| HMEditorCaretEngine* | 光标的产生和销毁 |
| HMEditorDrawStuffObjTrigger* | 决定内容何时需要画出 |
| HMEditorPickEngine* | 选取/点选操作的封装 |
| HMEditorCfgParam* | 编辑器参数 |
| HMEditorDrawGifEngine* | 负责画 GIF 对象(独立线程驱动帧) |
| HMEditorViewOriginEngine* | 调整哪部分内存 DC 映射到窗口(视口原点/滚动) |
| HMEditorFocusEngine* | 键盘焦点的获取与释放 |
| HMEditorWMP*(9 个) | 各类"窗口消息处理器"(见 §5) |

## 4. 观察者事件机制

内部对象之间大部分是**观察者(HMObserver)与被观察者(HMSubject)**关系:

- HMSubject 抛出各种 `HMEDITOR*_EVENT_XXX` 事件(定义于 HMEditorEventDefs.h)
- HMObserver 在 `virtual void Update(...)` 中接收并处理
- 全部绑定关系集中在 `HMEditorRoot::_Initial()` 中完成(数据/消息汇/视图/画布/选取引擎/光标引擎/配置 各自 Register 自己的观察者)

析构时由 `HMEditorRoot::~HMEditorRoot()` 开头统一 `EraseAllRegister()` 剪断全部观察者链接,避免拆卸期间的事件悬垂分发。

## 5. 消息流

**入口**:`HMEditor::GetWndMsgSink()` / `HMEditorScrollable::GetWndMsgSink()` 抛出 `WndMsgSinkBase` 接口,宿主在自己的 WndProc 里调用:

```cpp
virtual LRESULT WndMsgSinkBase::OnWndMsg(
    HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam, BOOL* pbEatWndMsg ) = 0;
```

**分发**:WndMsgSink 广播 `HMEDITORWNDMSGSINK_EVENT_MSG`,各 WMP(WndMsg Processor)按注册顺序消费,可置 `m_bEatWndMsg` 吃掉消息:

| WMP | 职责 |
|---|---|
| HMEditorWMPKeyboardInput | 键盘输入 |
| HMEditorWMPCmd | 监控是否触发 Undo/Redo 命令 |
| HMEditorWMPCaretObj | 当前光标对象处理消息 |
| HMEditorWMPCursor | 光标对象的机会处理 |
| HMEditorWMPStuffObj | 让每个内容对象都有机会处理消息 |
| HMEditorWMPZoomScale | 内容放大/缩小(Ctrl+滚轮) |
| HMEditorWMPClipBoard | 与剪贴板交换内容 |
| HMEditorWMPIME | 输入法合成窗位置 |
| HMEditorWMPMisc | 其他杂项(左/右键、焦点) |

## 6. 命令模式

```cpp
template< class cls_cmd_derive, typename... >
BOOL HMEditorController::ExecuteCmd( param... );   // 最多 5 参重载
BOOL UndoCmd();
BOOL RedoCmd();
void ClearCmdCache();
unsigned int GetCanUndoCmdCount() / GetCanRedoCmdCount();
```

每个命令实现两个接口:

```cpp
virtual BOOL Execute() = 0;
virtual BOOL Rollback() = 0;
```

现有命令:CCmdDeletePickedObjs / CCmdDeleteStuffObj / CCmdDeleteStuffObjArray / CCmdDeleteStuffObjById / CCmdDeleteTxtDataInTxtSeg / CCmdInsertStuffObjArray / CCmdInsertStuffObjArrayToTxtSeg / CCmdInsertTxtDataToTxtSeg / CCmdSetAttribute。

撤销栈上限为 `HMEditorController::MAX_CMD_CACHE_COUNT`(200),超出丢弃最老命令。

## 7. 自定义对象扩展点(StuffObjBase)

从 StuffObjBase 派生可实现自定义可插入对象(参考 Demo 工程的 StuffObjLinkAddr 超链接对象)。关键接口:

```cpp
// 必须实现
virtual unsigned int GetHeight() = 0;
virtual unsigned int GetLength() = 0;
virtual void Show( HMEditorRoot*, HMEditorCanvas*, BOOL bUpdate2View = FALSE ) = 0;
virtual unsigned int GetZoomScale() = 0;

// 可选覆盖(节选)
virtual BOOL CloneInRange( const PosObjBase*, const PosObjBase*, HMEditorRoot*, StuffObjBase** ) const;
virtual BOOL CloneForwardHalfPart / CloneBackwardHalfPart( ... ) const;
virtual unsigned int GetType() const;          // 默认 STUFFOBJTYPE_UNKNOWN
virtual BOOL IsSupportClickPick();
virtual void Accept( CDataExportJson* ) const; // 数据导出(访问者)
virtual void GetAttributes( stuffobjattri_container_type&, const HMEditorRoot* ) const;
```

## 8. 数据导出 / 导入 / 拖放

**导出(访问者模式)**:框架上支持任意格式,目前实现了 JSON:

```cpp
void CDataExportJson::Visit( const StuffObjBase* pStuffObj ) {
    pStuffObj->Accept( this );   // 每种对象把自己的内容输出
}
```

想输出其他格式(xml/二进制):实现 `CDataExportXXX : public HMEditorDataExportBase`,并给 StuffObjBase 增加对应 `Accept(CDataExportXXX*)` 纯虚函数。

**导入**:DataImportHBITMAP(HBITMAP)/ DataImportJson(自家 JSON)/ DataImportRawText(TCHAR 文本),另有 ClipBoardDataImportBuilder 系列做剪贴板格式适配。

**拖放(OLE)**:Drag 侧实现 IDataObject/IDropSource/IEnumFORMATETC;Drop 侧 CCFTextDropTarget(CF_TEXT)、CCFUnicodeTextDropTarget(CF_UNICODETEXT)、CCFHMEditorJsonDropTarget(自定义剪贴板格式 `HMEditorDataExportJson`)。

## 9. 文字断行模型(段式断行)

`CStuffObjTxtSeg` 的文本由 `Common/TxtBreaker` 按**断行机会**切段,`_CreateLocationMetaData` 按段贪心填充行空间:

| 段种类 | 构成 | 断行行为 |
|---|---|---|
| SPACE | 连续 U+0020 / 全角空格 U+3000 / 零宽空格 U+200B(零宽断点,归属前行) | 归属前行,段后可断 |
| CJK | 汉字(基本区/扩展 A/兼容区)与假名,每字一段 | 字间皆可断 |
| WORD | 其余连续 run(拉丁词、数字、标点、代理对) | 段内不可断,整段换行 |

CJK 标点(、。!? 等)归 WORD 类:与后续 run 合并成段,且可出现在行首——禁则处理留待后续版本。

- 整段宽 ≤ 剩余行宽才吃进;行首放不下的 WORD 回退逐字符应急填充,保证任意输入不溢出死锁
- 段表与段宽(=段内字符宽之和)缓存在对象内,与字符游标同步复位;改文本/字体/缩放统一经 `_UpdateAllCharWidth` 重建
- 行尾空格悬挂、禁则(行首/行尾标点)留待后续版本
- 回归锁定:R15 `TxtSegWordBreak`(词原子性 + 应急断词)、R16 `TxtSegWrapMatrix`(多行/CJK/混排/边界宽度/空格段/代理对/段内编辑/改宽重排)


| 状态 | 问题 | 备注 |
|---|---|---|
| 设计语义(2026-10-26 查明) | 撤销"删除选区"后无文字光标 | 非缺陷:Rollback 恢复选区范围 → 选取态 PICK_SUCCESS → 光标引擎空挡(EnterNeutralGear 销毁光标)——选区模式下键盘作用于选区。已回归锁定(R10),API 文档已注明 |
| 已修(审阅验证) | RECT(0,0,0,0) 在 Dirty Area 列表中未被清除 | 2026-10-26 审阅确认:零矩形入表被拒(`_AddDirtyArea` → `IsAvaliableRect`,HMEditorCanvas.cpp:256),残留的不可用矩形在 `_UpdateDirtyAreaRecords` 中删除清除(:614-617);Dirty Area 无对外可观察接口,不建回归用例 |
| 考虑中 | Dirty Area 是否改用单个 Union Rect 表示 | |
| 已有对策 | WM_SIZE 时把所有对象画到 memory bitmap,对象多时拉伸卡 | 宽度变化自动防抖合并 + 位图按 64px 带增长,重排频率大幅降低;深文档可进一步做"只画可视区" |
| 已修(回归锁定) | 首行放 LineFeed 后加字符,改字符字体高度再拉伸窗口,首行高度会意外变化 | 2026-10-26 行为验证:[LF][abc] 布局 + SetAttributes 加高字体 + 两次宽度拉伸,总高度稳定;回归用例 R14 FirstLineHeightStability |
| 未验证 | 插入/删除/擦除对象时后方对象的背景残影 | |
| 已修(回归锁定) | 两字符串相连,光标在第二个串内按 VK_BACK 到前串末尾后,继续按会删掉整个前串(应只删最后一个字符) | 2026-10-26 行为验证:跨段委托机制(CreateCaretObj+OnWndMsg)有效;回归用例 R8 VKBackAcrossSegs(逐字删/删空段原子移除/文档起点退格无操作) |
| 已修(回归锁定) | 鼠标按在行首字符左半边,光标跑到上一行末尾 | 2026-10-26 行为验证:行首左半边点击光标正确落在本行;回归用例 R12 LineStartClick(两行文本,点击第二行行首,断言光标命中第二行段落对象) |
| 已修(回归锁定) | CCmdDeleteStuffObj 的 Rollback 需区别 BACK/DELETE,以正确恢复光标位置 | 2026-10-26 审阅确认:Rollback 已按 EOPTYPE 分支恢复(BACK→对象尾,DELETE→对象首,含 Stone 兜底);回归用例 R10 |
| 已修(回归锁定) | Delete 一张图片后再 Delete,删的不是后一个字符而是后面整个字符串 | 2026-10-26 行为验证:回归用例 R9 DeleteAfterPic(删图后第二次 DELETE 恰删首字符) |
| 建议 | 擦除对象时按被删对象的上一个对象的位置擦背景更靠谱 | |
| 已修(人工验证) | 输入法合成窗一直停在最下面,未用 ImmSetCompositionWindow 指定位置 | 2026-10-26 核实:WMPIME::MoveCandiateWindow2CaretPos 已完整实现并挂接 WM_IME_STARTCOMPOSITION/WM_IME_COMPOSITION/IMN_OPENCANDIDATE 三处(光标定位+ImmSetCompositionWindow+合成字体),Demo 转发 WM_IME_* 全家;中文输入人工验证正常。IMR_* 空壳为被动应答式 API,主动定位方案下无需实现 |
| 已修(回归锁定) | Shift+Up 跨大图片场景无法继续向上选取 | 2026-10-26 行为验证:三行布局(文本/大图/文本),Shift+Up×2 选区起点行号持续上爬跨过图行;回归用例 R13 ShiftUpAcrossPic(keybd_event 伪造 Shift) |

