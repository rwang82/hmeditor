# HMEditor 设计文档

> 本文只记**决策与取舍**、已知问题与手工回归清单。类/成员职责、运行时流程、基类契约看
> `Architecture.md`;宿主调用的签名与格式看 `HMEditorAPI.md`。
>
> **范围(2026-12-20 定)**:hmeditor 只做**聊天输入框**;消息显示框 / 历史列表不在本项目
> (宿主用列表控件另行实现)。"只画可视区 / 深文档性能"随之不再作为方向。

## 1. 关键取舍一览

| 取舍 | 得到 | 代价 / 对策 |
|---|---|---|
| 附着而不创建窗口(引擎不建窗、不子类化) | 集成面只有一块矩形 + 转发消息;同一窗口可并排多个实例 | 宿主必须按清单转发消息,含三条私有消息(HMEditorAPI.md §1/§6) |
| 只做聊天输入框 | 输入框做扎实;输出/历史列表由宿主用列表控件另做 | 不提供消息块、长历史虚拟化等能力 |
| 全部内容合成到一张内存位图 | 滚动是一次 BitBlt,不是重排 | WM_SIZE 全量重排 → 宽度变化 180ms 防抖 + 位图按 64px 带增长;输入框文档短,不做"只画可视区"(2026-12-20 定) |
| 写操作只走命令(见 §2) | 撤销/重做,命令对象所有权清晰 | 撤销栈有界(200),超出丢最老 |
| 文本按断行机会切段(见 §6) | 拉丁词不拦腰截断、CJK 字间可断、禁则(行首/行尾标点,2026-12-20) | 行尾空格悬挂留待后续 |
| JSON 交换走访问者(见 §5) | 跨实例拷贝保留字体/颜色/图片;自定义对象做了 Accept + 工厂后也往返(2026-12-20) | 自定义对象默认不往返 |

## 2. 总体架构(MVC)与写边界

| 角色 | 类 |
|---|---|
| Model | HMEditorData(存放全部内容对象) |
| View | HMEditorView / HMEditorCanvas / HMEditorDrawStuffObjTrigger |
| Controller | HMEditorController(命令容器) |

**核心原则**:对 HMEditorData 的**写操作只能由** HMEditorController 持有的 Command 执行;其他对象只能用读接口(查询等)。HMEditorData 内部对象发生增/删/属性变化时抛出事件,DrawStuffObjTrigger 接收事件并把受影响对象画到 Canvas,最终由 Canvas 贴到 Windows 窗口。

**唯一例外**:`Gateway::ClearAllContent()`(运行期清空整篇文档)绕过命令直接 `DeleteAllStuffObj()`——它先 `ClearCmdCache()` 丢弃可能持有对象指针/所有权的撤销/重做命令,再走事件化擦除,让光标/GIF/布局等观察者安全撤离。

## 3. 三个入口类

| 类 | 职责 |
|---|---|
| HMEditorScrollable | 导出给外部用的编辑器实例类(带滚动条;= HMEditor + HMScrollBar 的组合,见 Architecture.md §1) |
| HMEditor | 不带滚动条的编辑器(加滚动条即组合成 Scrollable) |
| HMEditorRoot | 每个编辑器的资源根节点(HMEditor 的成员)。**拿到它就能访问所有内部资源的公开接口**——外部深层次扩展必经之路(经 `Gateway::GetEditorRoot()`) |

HMEditor 对内持 `HMEditorRoot*`(内部资源),对外持 `HMEditorGateway*`(功能封装成的易用接口);HMEditorMisc.h 中另有若干 C 接口给外部使用(HMEditorAPI.md §9)。Root 聚合的 21 个组件、装配顺序与观察者接线见 Architecture.md §1/§2;内部类之间的观察者事件机制与事件速查见 Architecture.md §1/§6。

## 4. 命令模式

从外部插入的每个内容,添加/修改/删除都是**一个命令**(`Execute()` 应用 / `Rollback()` 撤销)。这是撤销/重做的基石,也划清了所有权:命令拥有它分离或删除掉的对象,回滚时原样放回(回归 R18 以引用计数探针锁定)。

- 撤销栈上限 `HMEditorController::MAX_CMD_CACHE_COUNT`(200),超出丢弃最老命令——栈有界,撤销本身始终可用
- 9 个命令类及各自 Rollback 要点见 Architecture.md §4.5
- 写边界的唯一例外(`ClearAllContent`)见 §2

## 5. 数据交换的取舍

- **导出走访问者**(`CDataExportXXX : HMEditorDataExportBase`,`Visit → StuffObj::Accept`),格式可插拔;目前只实现 JSON。要输出其他格式(xml / 二进制):派生 `CDataExportXXX`,并给 StuffObjBase 增加对应 `Accept(CDataExportXXX*)` 虚函数。调用链、导入器与拖放对象的清单见 Architecture.md §3.8
- **内置类型由 JSON 携带(string / image / tab / linefeed)**;自定义对象默认不参与(`Accept` 空体),要往返就覆写 `Accept` 写节点 + 在接收方编辑器注册导入工厂(`Gateway::RegStuffObjCreator`,2026-12-20 补的口子——此前 `HMEditorCfgParam` 未导出,宿主调不到,文档比代码乐观)。继承内置类型的(如 `CStuffObjLinkAddr`)不覆写就按父类型导出、拷贝后失去原类型。两件套的做法见 API §7.1,Demo 的 `CStuffObjMention` 是样例(R31 CustomRoundTrip 锁定)
- 剪贴板 / 拖放的格式矩阵见 HMEditorAPI.md §8。拖出目前只提供自家 JSON 格式(外部纯文本目标拿不到文本)——这是现状,需要时可增补 `CF_UNICODETEXT`

## 6. 文字断行模型(段式断行)

`CStuffObjTxtSeg` 的文本由 `Common/TxtBreaker` 按**断行机会**切成段,`_CreateLocationMetaData` 按段贪心填充行空间(与 LineLayoutUtil 的协商流程见 Architecture.md §3.7):

| 段种类 | 构成 | 断行行为 |
|---|---|---|
| SPACE | 连续 U+0020 / 全角空格 U+3000 / 零宽空格 U+200B(零宽断点,归属前行) | 归属前行,段后可断 |
| CJK | 汉字(基本区/扩展 A/兼容区)与假名,每字一段 | 字间皆可断 |
| WORD | 其余连续 run(拉丁词、数字、ASCII 标点、代理对) | 段内不可断,整段换行 |
| PUNCT | CJK / 全角标点,每个自成一段,带两个禁则标志(禁行首:收尾类 ,。！？；）」』】等;禁行尾:起始类 （「『【等) | 见下方禁则 |

取舍与约束:

- **禁则(2026-12-20 落地,R28 `Kinsoku` 锁定)**:行首禁则——放不下的收尾标点不能去下一行开头,改为**推移**:把本次填充刚放的最后一段连同标点一起推到下一行(`_CreateLocationMetaData` 回退最后一段;至少两段在同一次填充里,或是空行)。不选"悬挂",因为悬挂的标点会落在布局宽度之外、被视口裁掉,看起来像消失。行尾禁则——起始标点只有在"后面一段也放得下"时才留在本行,否则带着后面的内容一起下去(前瞻)。两条规则同时写进 `_IsNeedNewCanvasLine` 的宽度需求(按两段算),保证协商循环在**吃之前**就换行——否则推移之后再次进入同一行会把字放回去、甚至撞上"一行有内容却放不下"的断言。ASCII 标点仍是 WORD,跟着词走。**局限**:禁则只在同一个文字对象内部生效——标点若是另一个 TxtSeg 的开头(宿主分多次插入),前面的对象推不动,它仍会开头顶格;窄到放不下两格的行也只能破例
- 整段宽 ≤ 剩余行宽才吃进;行首放不下的 WORD 回退逐字符应急填充,保证任意输入不溢出死锁
- 段表与段宽(=段内字符宽之和)缓存在对象内,与字符游标同步复位;改文本/字体/缩放统一经 `_UpdateAllCharWidth` 重建
- 行尾空格悬挂留待后续版本
- 回归锁定:R15 `TxtSegWordBreak`(词原子性 + 应急断词)、R16 `TxtSegWrapMatrix`(多行/CJK/混排/边界宽度/空格段/代理对/段内编辑/改宽重排)、R28 `Kinsoku`(行首禁则推移、行尾禁则前瞻,像素探针断言)

## 7. 已知问题与待办

> 截至 2026-12-20 收工:范围内功能(禁用/只读状态、@mention 芯片含 JSON 往返)与编辑器欠账(残影验证、禁则、光标规则、只读显示区)已全部落地并推送。2026-12-21 补修打字锯齿(R34),2026-12-27 补修死图插入崩溃(R35);回归 R1–R35,门禁 ARM64 Release/Debug 与 x64 Release 全绿。未关闭的只有下表两行。

| 状态 | 问题 | 备注 |
|---|---|---|
| 设计语义(2026-10-26 查明) | 撤销"删除选区"后无文字光标 | 非缺陷:Rollback 恢复选区范围 → 选取态 PICK_SUCCESS → 光标引擎空挡(EnterNeutralGear 销毁光标)——选区模式下键盘作用于选区。已回归锁定(R18 的 A5 子项:撤销删除选区后恢复选区、无光标,坐标 SetAttributes 不依赖光标;R19 覆盖选区删除命令行为),API 文档已注明 |
| 已修(审阅验证) | RECT(0,0,0,0) 在 Dirty Area 列表中未被清除 | 2026-10-26 审阅确认:零矩形入表被拒(HMEditorCanvas.cpp 的 `_AddDirtyArea` → `IsAvaliableRect`),残留的不可用矩形在 `_UpdateDirtyAreaRecords` 中删除清除;Dirty Area 无对外可观察接口,不建回归用例 |
| 暂不做(用户 2026-12-20 定) | 行尾空格悬挂:换行处的空格段整段去下一行,把下一行缩进一格 | 修法已想好:放不下的 SPACE 段悬挂在本行(空格无墨迹,溢出被视口裁掉),`_CreateLocationMetaData` 约 5 行 + 像素探针用例;等实际输入里碰到再做 |
| 考虑中 | Dirty Area 是否改用单个 Union Rect 表示 | 建议不做(输入框文档短,收益低) |
| 已有对策 | WM_SIZE 时把所有对象画到 memory bitmap,对象多时拉伸卡 | 宽度变化自动防抖合并 + 位图按 64px 带增长,重排频率大幅降低;输入框场景文档短,"只画可视区"不再作为方向(2026-12-20) |
| 已修(回归锁定) | 首行放 LineFeed 后加字符,改字符字体高度再拉伸窗口,首行高度会意外变化 | 2026-10-26 行为验证:[LF][abc] 布局 + SetAttributes 加高字体 + 两次宽度拉伸,总高度稳定;回归用例 R14 FirstLineHeight(`TestCase_FirstLineHeightStability`) |
| 已验证(回归锁定 R27) | 插入/删除/擦除对象时后方对象的背景残影 | 2026-12-20 像素探针(`CountInkPixels`:内存 DC 走 `UpdateView` 贴图,数与画布底色不同的像素):行内删字符、删行首图片、`ClearAllContent` 整篇清空三个场景,腾出的区域**零残留**。探针期间必须藏光标——`UPDATERECT2VIEW_END` 钩子会把可见光标画到任何传入 `UpdateView` 的 DC 上 |
| 已修(回归锁定 R32) | 光标闪烁规则不完整:宿主用 `SetPhyCaretVisible(FALSE)` 藏的光标在光标对象重建后恢复可见(Demo 每次 append 后都要重新藏);点击路径切焦点时前一个持有者的光标也不隐藏 | 2026-12-20 用户指出"光标该是引擎内部的事":规则收进引擎——**只为键盘焦点持有者闪烁**,每次光标移动/重建重新裁定;焦点切换统一走 `FocusEngine::TakeKeyboardFocus()`(点击路径与 Gateway 路径共用),重新裁定两边;`SetPhyCaretVisible(FALSE)` 降级为显式覆盖且跨重建保持。Demo 的两处 `SetPhyCaretVisible(FALSE)` 删除,宿主零参与 |
| 已修(回归锁定) | 两字符串相连,光标在第二个串内按 VK_BACK 到前串末尾后,继续按会删掉整个前串(应只删最后一个字符) | 2026-10-26 行为验证:跨段委托机制(CreateCaretObj+OnWndMsg)有效;回归用例 R8 VKBackAcrossSegs(逐字删/删空段原子移除/文档起点退格无操作) |
| 已修(回归锁定) | 鼠标按在行首字符左半边,光标跑到上一行末尾 | 2026-10-26 行为验证:行首左半边点击光标正确落在本行;回归用例 R12 LineStartClick(两行文本,点击第二行行首,断言光标命中第二行段落对象) |
| 已修(回归锁定) | CCmdDeleteStuffObj 的 Rollback 需区别 BACK/DELETE,以正确恢复光标位置 | 2026-10-26 审阅确认:Rollback 已按 EOPTYPE 分支恢复(BACK→对象尾,DELETE→对象首,含 Stone 兜底);回归用例 R10 |
| 已修(回归锁定) | Delete 一张图片后再 Delete,删的不是后一个字符而是后面整个字符串 | 2026-10-26 行为验证:回归用例 R9 DeleteAfterPic(删图后第二次 DELETE 恰删首字符) |
| 建议 | 擦除对象时按被删对象的上一个对象的位置擦背景更靠谱 | |
| 已修(人工验证) | 输入法合成窗一直停在最下面,未用 ImmSetCompositionWindow 指定位置 | 2026-10-26 核实:WMPIME::MoveCandiateWindow2CaretPos 已完整实现并挂接 WM_IME_STARTCOMPOSITION/WM_IME_COMPOSITION/IMN_OPENCANDIDATE/WM_IME_NOTIFY 四处(光标定位+ImmSetCompositionWindow+合成字体),Demo 转发 WM_IME_* 全家;中文输入人工验证正常。IMR_* 空壳为被动应答式 API,主动定位方案下无需实现 |
| 已修(回归锁定) | Shift+Up 跨大图片场景无法继续向上选取 | 2026-10-26 行为验证:三行布局(文本/大图/文本),Shift+Up×2 选区起点行号持续上爬跨过图行;回归用例 R13 ShiftUpAcrossPic(harness 经 DLL 测试缝 `HMEditorSetKeyStateOverride` 按住 Shift——`HoldModifier` helper;原先的 keybd_event 在 ssh 会话里推不动键状态,2026-12-20 改) |
| 已修(2026-12-20) | Debug 版门禁跑不完:第一个 assert 就让整个 run 以 exit code 3 退出,脚本误读为"3 个用例失败" | harness 装 SIGABRT + setjmp/longjmp 兜住断言并点名用例;Gateway 5 处参数校验 assert 改为日志 + 返回 FALSE;Debug 门禁当时 23/3(同样三条 keybd 用例)——随后修饰键改走测试缝去桌面化,现在 Release/Debug 均 33/33,零内部断言 |
| 已修(回归锁定 R30) | 拖动移动含自定义对象的选区会丢掉自定义对象:拖放数据是 JSON 导出(只有内置类型),而移动是"先删源、落点再插 JSON" | 2026-12-20 Demo 里拖动 @mention 芯片复现(间歇性 = 取决于按下后手有没有动)。修法:`PickEngineStateMoveStuffObj` 在导出/删除之前检查选区,含 `IsJsonExportable()` 为 FALSE 的对象就整次拒绝拖动,什么都不动;做了 Accept + 工厂的自定义对象可正常拖动 |
| 已修(回归锁定 R34) | 打字出来的文字锯齿明显、很粗糙,输出框里的消息却平滑 | 2026-12-21 根因(VM 上 ssh 与桌面会话实测一致):WM_CHAR 给每个字符的是**画布默认字体**,那份 LOGFONT 是 `ANSI_CHARSET` + 一个早已损坏成 U+FFFD 的字体名(原 GBK"微软雅黑"被错误转码),GDI 找不到字体就按 ANSI 回退到位图字体 **MS Sans Serif**(请求 18px 得到 24px 格)——位图字体在任何 `lfQuality` 下都无法抗锯齿:拉丁字全是 1-bit 硬边,汉字无头会话里干脆空白、桌面会话里靠字体链接硬边渲染;Demo 输出框用宿主自建的 ClearType 字体,所以平滑。另 `lfQuality=0`(DEFAULT)把平滑与否交给系统"屏幕字体平滑"开关。修法:三处默认 LOGFONT(画布构造、Tab 兜底、CF_UNICODETEXT 粘贴兜底)统一为 ASCII 字面量 `"Microsoft YaHei"` + `DEFAULT_CHARSET` + `CLEARTYPE_QUALITY`(不是改成灰度抗锯齿)。像素探针:逐字输入修前 1404 墨迹/0 抗锯齿像素,修后 1942/1610,与显式 ClearType 字体整串插入的结果一致。**未改**逐字绘制模型:每字单独 `DrawText`(OPAQUE + 裁剪到字格)相对整串绘制只丢 16/2431 个边缘像素(43 个拉丁字符;汉字 3/1592),1 倍下不可见;改 TRANSPARENT+`DT_NOCLIP` 须同时把选区高亮改成显式 `FillRect`,等真有必要再做 |
| 已修(回归锁定 R35) | 图片文件加载失败(缺失 / 不可读)的对象一旦进了文档就崩:`PicGdipObject::_Init` 本身有保护(日志 + 空图像、`IsValid()`),但进入文档的各条路径(Gateway / JSON 导入 / 命令)都没问过它,布局按未加载的图像量尺寸,Release 下 0xC0000005、Debug 断言 | 2026-12-27 清理示例图时 7cpt.bmp 被误删、7 个用例直接崩溃暴露。修法:`CStuffObjPicGdiplus / CStuffObjPicGif` 加**非虚** `IsValid()`(不改 vtable),`HMEditorData::IsStuffObjInsertable` 统一裁定;`_InsertStuffObj / InsertStuffObjs` 拒绝(日志 + FALSE,不断言,整批原子);`CCmdInsertStuffObjArrayToTxtSeg` 在拆分原文本段**之前**先拒绝——否则被拒命令析构时把原段一起带走,等于丢字;JSON 导入跳过死图节点保留文字;顺带 `m_sizeRawPic` 零初始化 + 显示尺寸 1×1 兜底防除零。回归用例 R35 InsertMissingPicture(段内光标 / 整批 / JSON 粘贴三条路径) |

## 8. 手工回归清单(自动回归 R1–R35 之外)

`run_regression.cmd` 覆盖了数据/命令/布局/剪贴板/滚动等可断言的行为;以下靠人眼在 Demo 上看:

1. 排版是否错乱(长文、中英混排、图片、缩放之后)
2. 光标是否落在正确位置(点击、方向键、跨大图上下移动)
3. 滚动条是否正常、Thumb 长度是否合理
4. 同一窗口上的两个编辑器(聊天骨架:输出框 + 输入框)是否互相影响——键盘只进输入框,闪烁光标只在焦点持有者上出现
5. 内容闪烁(拖拽窗口宽度、快速滚动、GIF 播放时)
