# HMEditor

**中文** | [English](README.md)

[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Platform](https://img.shields.io/badge/platform-Win32%20%7C%20x64%20%7C%20ARM64-0078D6)
[![CI](https://github.com/rwang82/hmeditor/actions/workflows/ci.yml/badge.svg)](https://github.com/rwang82/hmeditor/actions/workflows/ci.yml)
![DLL](https://img.shields.io/badge/DLL-~0.5%20MB-8b949e)

**一个以 DLL 形态交付、附着在*你自己的*窗口上工作的 Win32 C++ 富文本编辑器**——它不创建自己的窗口,不依赖任何 UI 框架,从文字、图片到光标全部自己绘制。只面向一个场景:**聊天输入框**(消息显示框 / 历史列表不在本 DLL 范围,由宿主用列表控件另行实现)。

一个 **~0.5 MB** 的 DLL(x64 Release 493 KB,ARM64 567 KB),运行时除 Windows 自身外零依赖;Win32 / x64 / ARM64;`git clone` 下来用 Visual Studio 2022+ 直接能编,不用装任何别的东西;35 个自动化回归用例是每次改动都要过的门禁。

| | Win32 RichEdit(通用控件) | 内嵌浏览器跑 HTML 编辑器 | **HMEditor** |
|---|---|---|---|
| 部署形态 | 系统组件,版本随 OS漂移 | 要带上浏览器运行时(CEF / WebView2) | ✓ **一个小 DLL + 导入库**,再无其他 |
| 行内自定义对象 | OLE 对象,制作成本高 | HTML/JS 控件,活在另一个世界里 | ✓ **从 `StuffObjBase` 派生的 C++ 类**——文档的一等公民 |
| 渲染掌控力 | 控件自绘,主题能力有限 | CSS + 浏览器合成器 | ✓ **每个像素归你**:内存画布架构,GDI+ 渲染 |
| 滚动与滚动条 | 系统滚动条 | 浏览器原生 | ✓ **自绘皮肤滚动条**(图片适配器定制外观),滚动只是一次贴图 |
| 数据模型/交换 | OLE 剪贴板格式、TOM | DOM / HTML 大杂烩 | ✓ **扁平对象流** + 干净的 JSON 交换格式 |
| 撤销/重做 | TOM 撤销栈(黑盒) | contenteditable 撤销(脆弱) | ✓ **命令模式栈**,每个变更都是 `Execute()/Rollback()` 对 |

> 一句话:**附着到窗口,喂给它对象,得到一个编辑器**——带字体/颜色的文字段、静态图片、GIF 动画、制表符、换行符,以及你自定义的对象类型,全部画在一块自绘画布里;光标、选取、输入法、剪贴板、拖放和 200 步撤销开箱即用。

![HMEditor 聊天示例:打字、@mention 芯片、插入 GIF、发送](doc/images/demo.gif)

*Demo 程序:底部的输入卡片就是引擎(工具栏 → 引擎输入框 → 发送键);上方的消息列表是宿主自己写的 `CChatList`——发送走 `ExportDataJson` → 宿主解析 JSON → 气泡,和真实 IM 的交换方式完全一样。静态帧:[demo-chat.png](doc/images/demo-chat.png)。*

## 亮点

### 附着,而非创建

编辑器从不创建窗口。你只需在自家窗口里给它一块矩形,再把消息转发进去——集成面就这么多:

```cpp
HMEditorScrollable g_editor;          // 全局或成员均可

g_editor.AttachWindow( hWnd );        // 1) 附着到你的窗口
g_editor.Move( x, y, width, height ); // 2) 定位视口

// 3) 在 WndProc 里转发消息
BOOL bEat = FALSE;
LRESULT lRes = g_editor.GetWndMsgSink()->OnWndMsg(
                   hWnd, message, wParam, lParam, &bEat );
if ( bEat ) return lRes;              // 编辑器吃掉了该消息

g_editor.UpdateView( hDC, rc );         // 4) 绘制(WM_PAINT 里;Scrollable 无 Update2Wnd)
```

**同一个窗口上可以并排跑多个编辑器**——每个实例有自己的画布、光标和焦点状态;宿主把键盘/IME 输入只路由给焦点拥有者,鼠标/焦点/GIF 消息广播给全部。

### 一切皆 StuffObj

文档是一个扁平的对象流。内置类型:

| 类型 | 类 | 说明 |
|---|---|---|
| 文字段 | `CStuffObjTxtSeg` | 富文本 run:逐段指定字体 + 颜色 |
| 静态图片 | `CStuffObjPicGdiplus` | GDI+ 支持的全部格式(bmp/jpg/png/…) |
| GIF 动画 | `CStuffObjPicGif` | 由专用线程驱动帧 |
| 制表符 | `CStuffObjTab` | 制表位 |
| 换行符 | `CStuffObjLineFeed` | |
| **自定义** | *从 `StuffObjBase` 派生* | 见[自定义对象](#自定义对象) |

### 画布架构(滚动 = 一次贴图)

全部内容合成到一块大内存位图上,视口只是映射它的一个矩形,所以滚动是一次 `BitBlt`,不是一次重排。画布按 64 像素带增长,宽度变化内置 180ms 防抖合并——拖拽宿主窗口不会触发重排风暴。

### 是完整的编辑内核,不只是个文本框

- **光标引擎**——三种光标类(`CaretObjBegin`/空文档锚点、`CaretObjTxtSeg`/字符串内部、`CaretObjStone`/图片等"实心"对象前后的锚点),配合粘滞 X 命中测试,跨越不同高度对象时光标行为符合直觉。闪烁光标**由独立线程自绘**——不用系统 Caret,不与操作系统争抢光标所有权。
- **选取(Pick)引擎**——鼠标与键盘选取可跨混合对象类型;自定义对象可自主决定"部分选取"语义。
- **段式断行**——文字按断行机会切段:空格与 CJK 字符处可断,拉丁单词整词换行不再拦腰截断;超宽长词自动回退逐字符填充;CJK 禁则——收尾标点不开头一行(前一个字跟着一起下去),起始标点不结尾一行。
- **撤销/重做**——命令模式:每个变更都是带 `Execute()`/`Rollback()` 的命令;撤销栈有界(默认 200),超限先丢最老。
- **剪贴板与 OLE 拖放**——复制写 `CF_UNICODETEXT`(系统会自动合成 `CF_TEXT`)与私有 JSON 格式(完整保留字体、颜色与图片);粘贴读 `CF_UNICODETEXT`(CF_TEXT 源由系统自动合成)/ `CF_BITMAP` 与私有格式;拖入读 `CF_TEXT` / `CF_UNICODETEXT` 与私有格式(位图暂不支持拖入,只能粘贴);OLE 拖出仅提供私有格式(拖到外部纯文本目标拿不到文本)。
- **输入法**——合成窗位置受管,中文输入可用。
- **缩放**——Ctrl+滚轮整体缩放文档。
- **禁用状态**——`SetReadOnly(TRUE)` 一刀切:键盘、IME、粘贴/剪切在消息入口被丢弃,没有光标,不缓存撤销,拒绝拖放;选取、复制与宿主经 Gateway 的插入照常。

### JSON 交换

整篇文档(或选取区间)可通过紧凑的 JSON 格式往返——字体表 + 颜色表 + 数据数组,对象以索引引用表项:

```json
{ "description": "hmeditor_data_exchange_output_format", "ver": "1.0.0.1",
  "fonts":  [ { "lfFaceName": "微软雅黑", "lfHeight": 24 }, ... ],
  "colors": [ { "R": 255, "G": 100, "B": 0 }, ... ],
  "datas":  [ { "type": "string", "data": { "string": "abc", "font": 0, "txtcolor": 1 } }, ... ] }
```

完整字段与各类型节点见 `doc/HMEditorAPI.md` §5。

## 架构

经典 MVC,外加一条铁律:**对模型的写操作只能走控制器持有的命令**(`HMEditorData` 模型 / `HMEditorView` + `HMEditorCanvas` 视图 / `HMEditorController` 命令容器);模型变更以观察者事件驱动渲染。每个编辑器实例持有一个 `HMEditorRoot`,聚合布局、光标、选取、消息汇、GIF、滚动、焦点等引擎和 9 个窗口消息处理器(WMP);宿主转发的消息经 `WndMsgSink` 广播,各 WMP 按注册顺序消费。内部接线基于观察者模式,全部订阅在 `HMEditorRoot::_Initial()` 里建立、析构开头一次性剪断。

分层图、启动装配线、七条运行时流程(输入、绘制、选取、IME、剪贴板、排版、数据交换)、各基类的虚函数契约与事件速查,见 **`doc/Architecture.md`**。

## 快速接入

```cpp
#include "HMEditor.h"
#include "HMEditorScrollable.h"       // 在 ScrollDecorator/ 下,HMEditor.h 不包含它

HMEditorScrollable g_editor;

// 1) 附着 + 定位(客户区坐标)
g_editor.AttachWindow( hWnd );
g_editor.Move( x, y, w, h );

// 2) 转发消息(下面只是示意;完整清单含三条私有消息,见 doc/HMEditorAPI.md §1)
case WM_LBUTTONDOWN: case WM_CHAR: case WM_HMEDITOR_DRAWGIFTRIGGER: /* ... */
    { BOOL bEat = FALSE;
      LRESULT l = g_editor.GetWndMsgSink()->OnWndMsg(
                      hWnd, message, wParam, lParam, &bEat );
      if ( bEat ) return l; }
    break;

// 3) 尺寸变化 → 移动视口(宽度变化内部自动防抖)
case WM_SIZE: g_editor.Move( x, y, NEW_W, NEW_H ); break;

// 4) 经 Gateway 插入内容:插入点取自当前光标(点击/持焦后光标才存在,
//    空文档点击后为文档起点),PosObj 用完必须归还
HMEditorGateway* pGateway = g_editor.GetGateway();
PosObjBase* pPosObj = NULL;
if ( pGateway->CreateCurCaretPosObj( &pPosObj ) ) {
    pGateway->InsertRawTxtData( pPosObj, fontId, clr, _T("hello") );
    pGateway->InsertStuffObj( pPosObj, pMyStuffObj );
    pGateway->DestroyPosObj( pPosObj );
}

// 5) 绘制
case WM_PAINT: g_editor.UpdateView( hDC, rc ); break;
```

**GDI+ 契约**:GDI+ 生命周期归**宿主**(`GdiplusStartup` / `GdiplusShutdown`)。关闭 GDI+ 之前必须先调 `HMEditorShutdown()`,让 DLL 释放缓存的全部 GDI+ 图片——漏掉这一步进程退出时可能崩溃。

完整消息清单、Gateway 全部方法、JSON 格式与剪贴板矩阵:**`doc/HMEditorAPI.md`**;其余文档见[文档导航](#文档导航)。

## 自定义对象

从 `StuffObjBase` 派生,实现几何/绘制契约,对象即成为文档一等公民——布局、选取、撤销/重做、删除、围绕它的光标导航全部自动生效。直接派生要实现 10 个纯虚函数(契约全表见 `doc/Architecture.md` §4.1);更省力的路子是**继承一个内置类型**再改行为——Demo 的超链接就是这么做的:

```cpp
class CStuffObjLinkAddr : public CStuffObjTxtSeg {  // 超链接(来自 Demo)
    void Show( HMEditorRoot*, HMEditorCanvas*, BOOL bUpdate2View = FALSE );  // 换个画法
    unsigned int GetType() const;                    // 返回自定义类型号
    BOOL IsSupportClickPick() { return TRUE; }       // 可点击
    // ... 可选:光标/PosObj 构造、消息处理、鼠标形状、半段克隆、JSON 导出访问者
};
```

自定义对象默认不参与 JSON 往返;覆写 `Accept` 写出自己的节点,并在接收方编辑器上 `RegStuffObjCreator` 注册导入工厂后,复制、粘贴、拖动、`ExportDataJson` 都原生带着它(Demo 的 `CStuffObjMention` 就是这么做的)。

需要"整块"的对象(@mention 芯片、话题标签)则直接派生 `StuffObjBase`:光标只能在前后、退格一下整块删、点击整体选中——Demo 的 `CStuffObjMention` 是完整样例(接法见 `doc/HMEditorAPI.md` §7.1);彩色表情走内联图片(§7.2)。

## 文档导航

在线版:**[rwang82.github.io/hmeditor](https://rwang82.github.io/hmeditor/)**(可搜索、深色模式)。

| 文档 | 读者 | 回答什么 |
|---|---|---|
| 本文(README) | 所有人 | 是什么、为什么选它、怎么跑起来 |
| [`doc/HMEditorAPI.md`](doc/HMEditorAPI.md) — [English](doc/HMEditorAPI.en.md) | 集成者 | 宿主要调什么、转发哪些消息、JSON / 剪贴板 / 拖放格式长什么样(中英两版,章节编号一致) |
| [`doc/Architecture.md`](doc/Architecture.md) | 扩展开发者、贡献者 | 内部怎么转:分层、装配、运行时流程、派生类的虚函数契约 |
| [`doc/Design.md`](doc/Design.md) | 贡献者 | 为什么这样设计、还欠什么(已知问题/待办)、手工回归清单 |
| [`doc/AI_AGENT_WINDOWS_VM_LOOP.md`](doc/AI_AGENT_WINDOWS_VM_LOOP.md) | AI 智能体、维护者 | 怎么从 Mac 连 Windows 虚拟机编译、跑门禁、无头看图(本机实际值放不入库的同名 `.local.md`) |

## 构建

用 **Visual Studio 2026** 打开 `hmeditor.sln`(工具集 **v145**,平台 Win32 / x64 / ARM64,Unicode)直接编。共 5 个工程:

| 工程 | 产物 |
|---|---|
| `hmeditor` | DLL + 导入库 |
| `Demo` | 聊天宿主示例:引擎只管输入框(随内容增高),上方的消息列表是宿主自绘的 `CChatList`(发送 = `ExportDataJson` → 宿主解析 JSON → 气泡);图标工具栏带 tooltip、拖放、自定义超链接 + @mention 对象 |
| [Sample](Test/Sample/Sample.cpp) | 最小接入示例，编辑区随窗口缩放。将 Sample 设为启动项目，按 F5 运行。只需 Sample.exe 和 hmeditor.dll。 |
| `TestHMScrollBar` | 滚动条独立测试(直编源码,不依赖 DLL) |
| `HMEditorRegression` | 自动回归测试:隐藏宿主窗口驱动真实编辑器实例,退出码 = 失败用例数 |

**前置条件**:Visual Studio 2022(“使用 C++ 的桌面开发”)和 Windows SDK,再无其他。唯一的第三方依赖 [jsoncpp](https://github.com/open-source-parsers/jsoncpp) 1.9.6 已随仓库放在 `ThirdParty/jsoncpp/`,直接编进 DLL——`git clone` 下来打开解决方案就能编。

5 张源图片统一放在 `Resources/Image/`。所有平台构建时，MSBuild 会将各工程所需的文件复制到 EXE 同级的 `Image/` 目录。Demo 使用 `SCrollBarPic.png`、`_7cpt.bmp` 和 `baiqiu.gIf`，TestHMScrollBar 只使用 `SCrollBarPic.png`。Sample 和 DLL 均不依赖外部图片。

修 bug / 功能落地后,从仓库根运行 `run_regression.cmd [ARM64|x64] [Release|Debug]`(默认 ARM64 Release):重编 DLL 与回归工程并跑全部用例,退出码 0 = all green;harness 从 EXE 同级 `Image\` 加载 `7cpt.bMp`(故意大小写混写,测扩展名不区分大小写)和 `dwa.GIF`,并在运行时生成 `reg_pic_*.bmp` 测试图片。涉及销毁 / 观察者生命周期的改动再加跑 `ARM64 Debug`(Debug 开着断言,harness 会把被断言中止的用例点名报出)。

## 仓库结构

| 路径 | 说明 |
|---|---|
| `hmeditor/` | 核心 DLL(引擎源码,`inc/` 公共头) |
| `ThirdParty/jsoncpp/` | 唯一的第三方依赖,随仓库带入(头文件 + 三个 .cpp) |
| `Demo/` | 聊天集成示例——输入框(引擎)+ 消息列表(宿主自绘 `CChatList`)、自定义对象、OLE 拖放 |
| `Test/Sample/` | 最小宿主程序 |
| `Test/TestHMScrollBar/` | 滚动条测试 |
| `Test/HMEditorRegression/` | 自动回归测试工程 |
| `doc/` | 文档(API 中英两版,其余中文),分工见[文档导航](#文档导航) |
| `Resources/Image/` | Demo 图片、滚动条皮肤和回归测试图片 |

## 平台与依赖

- **语言**:C++(Win32 API + GDI+),不用 MFC
- **工具集**:Visual Studio 2026(v145),Win32 / x64 / ARM64,Unicode
- **依赖**:jsoncpp 1.9.6(`ThirdParty/jsoncpp/` 随仓库,直接编入 DLL)、ATL 头
- GDI+ 启动/关闭与 OLE 初始化由宿主程序负责

## 备注

- 源码注释基本为 ASCII 英文;个别文件残留 GBK 编码的中文**注释**(如 PatternObserver.h),编辑这些文件时注意编码。**字符串字面量一律 ASCII**:字体名用英文族名(`"Microsoft YaHei"`)——GBK 字面量"微软雅黑"曾被错误转码成无效字体名,让打字文字落到位图回退字体上(2026-12-21,R34)。
- 尚未关闭的条目记录在 `doc/Design.md` §7(行尾空格悬挂——暂不做;Dirty Area 是否改用单个 Union Rect)。
- `Move()` 的宽度变化带防抖;若在 resize 后需要立即读画布尺寸,调用 `GetGateway()->FlushPendingLayout()`。
- 编辑器定义了三个私有窗口消息(基址 `WM_USER + 2026`)用于 GIF 帧推进与光标闪烁——清单见 `doc/HMEditorAPI.md` §1/§6,原样转发即可。

## 更新日志

面向用户的变更见 [CHANGELOG.md](CHANGELOG.md)(英文);引擎行为变更连同回归用例编号记在 `doc/Design.md`。

## 许可证

待定——尚未选定许可证。在添加之前,代码按"保留所有权利"处理。
