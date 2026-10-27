# HMEditor

**中文** | [English](README.md)

**一个以 DLL 形态交付、附着在*你自己的*窗口上工作的 Win32 C++ 富文本编辑器**——它不创建自己的窗口,不依赖任何 UI 框架,从文字、图片到光标全部自己绘制。面向即时通讯类内容编辑场景:聊天输入框、消息显示框、聊天记录浏览器。

| | Win32 RichEdit(通用控件) | 内嵌浏览器跑 HTML 编辑器 | **HMEditor** |
|---|---|---|---|
| 部署形态 | 系统组件,版本随 OS漂移 | 要带上浏览器运行时(CEF / WebView2) | ✓ **一个小 DLL + 导入库**,再无其他 |
| 行内自定义对象 | OLE 对象,制作成本高 | HTML/JS 控件,活在另一个世界里 | ✓ **从 `StuffObjBase` 派生的 C++ 类**——文档的一等公民 |
| 渲染掌控力 | 控件自绘,主题能力有限 | CSS + 浏览器合成器 | ✓ **每个像素归你**:内存画布架构,GDI+ 渲染 |
| 滚动与滚动条 | 系统滚动条 | 浏览器原生 | ✓ **自绘皮肤滚动条**(图片适配器定制外观),滚动只是一次贴图 |
| 数据模型/交换 | OLE 剪贴板格式、TOM | DOM / HTML 大杂烩 | ✓ **扁平对象流** + 干净的 JSON 交换格式 |
| 撤销/重做 | TOM 撤销栈(黑盒) | contenteditable 撤销(脆弱) | ✓ **命令模式栈**,每个变更都是 `Execute()/Rollback()` 对 |

> 一句话:**附着到窗口,喂给它对象,得到一个编辑器**——带字体/颜色的文字段、静态图片、GIF 动画、制表符、换行符,以及你自定义的对象类型,全部画在一块自绘画布里;光标、选取、输入法、剪贴板、拖放和无限撤销开箱即用。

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

g_editor.Update2Wnd();                // 4) 绘制(WM_PAINT 或自管)
```

**同一个窗口上可以并排跑多个编辑器**——Demo 工程就在一个 HWND 上跑两个独立实例,证明互不干扰。

### 一切皆 StuffObj

文档是一个扁平的对象流。内置类型:

| 类型 | 类 | 说明 |
|---|---|---|
| 文字段 | `StuffObjTxtSeg` | 富文本 run:逐段指定字体 + 颜色 |
| 静态图片 | `StuffObjPicGdiplus` | GDI+ 支持的全部格式(bmp/jpg/png/…) |
| GIF 动画 | `StuffObjPicGif` | 由专用线程驱动帧 |
| 制表符 | `StuffObjTab` | 制表位 |
| 换行符 | `StuffObjLineFeed` | |
| **自定义** | *从 `StuffObjBase` 派生* | 见[自定义对象](#自定义对象) |

### 画布架构(滚动 = 一次贴图)

全部内容合成到一块大内存位图上,视口只是映射它的一个矩形,所以滚动是一次 `BitBlt`,不是一次重排。画布按 64 像素带增长,宽度变化内置 180ms 防抖合并——拖拽宿主窗口不会触发重排风暴。

### 是完整的编辑内核,不只是个文本框

- **光标引擎**——三种光标类(`CaretObjBegin`/空文档锚点、`CaretObjTxtSeg`/字符串内部、`CaretObjStone`/图片等"实心"对象前后的锚点),配合粘滞 X 命中测试,跨越不同高度对象时光标行为符合直觉。闪烁光标**由独立线程自绘**——不用系统 Caret,不与操作系统争抢光标所有权。
- **选取(Pick)引擎**——鼠标与键盘选取可跨混合对象类型;自定义对象可自主决定"部分选取"语义。
- **段式断行**——文字按断行机会切段:空格与 CJK 字符处可断,拉丁单词整词换行不再拦腰截断;超宽长词自动回退逐字符填充。
- **撤销/重做**——命令模式:每个变更都是带 `Execute()`/`Rollback()` 的命令;撤销栈有界(默认 200),超限先丢最老。
- **剪贴板与 OLE 拖放**——复制写 `CF_UNICODETEXT`(系统会自动合成 `CF_TEXT`)与私有 JSON 格式(完整保留字体、颜色与图片);粘贴/拖入读 `CF_TEXT` / `CF_UNICODETEXT` / `CF_BITMAP` 与私有格式;OLE 拖出仅提供私有格式(拖到外部纯文本目标拿不到文本)。
- **输入法**——合成窗位置受管,中文输入可用。
- **缩放**——Ctrl+滚轮整体缩放文档。

### JSON 交换

整篇文档(或选取区间)可通过紧凑的 JSON 格式往返——字体表 + 颜色表 + 数据数组,对象以索引引用表项:

```json
{ "description": "hmeditor_data_exchange_output_format",
  "ver": "1.0.0.1",
  "fonts":  [ { "lfFaceName": "微软雅黑", "lfHeight": 24 }, ... ],
  "colors": [ { "R": 255, "G": 100, "B": 0 }, ... ],
  "datas":  [ { "type": "string", "data": { "string": "abc", "font": 0, "txtcolor": 1 } },
              { "type": "image",  "data": { "filepath": "c://x.gif", "rawwidth": 120, "rawheight": 80 } } ] }
```

## 架构

经典 MVC,外加一条铁律:**对模型的写操作只能走控制器持有的命令**;其余对象只用读接口。模型变更以观察者事件驱动渲染。

| 角色 | 类 |
|---|---|
| Model | `HMEditorData`——存放全部内容对象 |
| View | `HMEditorView` / `HMEditorCanvas` / `HMEditorDrawStuffObjTrigger` |
| Controller | `HMEditorController`——命令容器(撤销/重做) |

每个编辑器实例持有一个 `HMEditorRoot`,聚合全部引擎:

| 引擎 | 职责 |
|---|---|
| `HMEditorView` + `HMEditorCanvas` | 视口;缓存全内容位图 |
| `HMEditorLayoutEngine` | 全部对象的排版/布局 |
| `HMEditorCaretEngine` | 光标的产生与销毁 |
| `HMEditorPickEngine` | 选取与点选 |
| `HMEditorController` | 命令容器,撤销/重做 |
| `HMEditorWndMsgSink` | 把 Windows 消息引进编辑器 |
| `HMEditorDrawStuffObjTrigger` | 决定何时(重)画什么 |
| `HMEditorDrawGifEngine` | GIF 帧驱动(独立线程 → UI 线程) |
| `HMEditorViewOriginEngine` | 画布哪部分映射到窗口(滚动) |
| `HMEditorFocusEngine` | 键盘焦点的获取与释放 |
| `HMEditorCfgParam` | 编辑器参数 |
| 9 × `HMEditorWMP*` | 窗口消息处理器(见下) |

### 消息流

```
宿主 WndProc
  → WndMsgSink::OnWndMsg()
      → 广播 HMEDITORWNDMSGSINK_EVENT_MSG
          → 各 WMP 按注册顺序消费(可"吃掉"消息):

  HMEditorWMPKeyboardInput   键盘输入
  HMEditorWMPCmd             撤销/重做触发
  HMEditorWMPCaretObj        当前光标对象处理消息
  HMEditorWMPCursor          光标下对象的机会处理
  HMEditorWMPStuffObj        每个内容对象都有机会处理消息
  HMEditorWMPZoomScale       Ctrl+滚轮缩放
  HMEditorWMPClipBoard       剪贴板交换
  HMEditorWMPIME             输入法合成窗位置
  HMEditorWMPMisc            焦点、左右键杂项
```

内部接线基于观察者模式(`HMSubject` / `HMObserver`);全部订阅在
`HMEditorRoot::_Initial()` 里建立,并在析构函数开头一次性剪断——拆卸期间绝不向半死对象分发事件。

## 快速接入

```cpp
#include "HMEditor.h"

HMEditorScrollable g_editor;

// 1) 附着 + 定位(客户区坐标)
g_editor.AttachWindow( hWnd );
g_editor.Move( x, y, w, h );

// 2) 转发消息(完整清单见 doc/HMEditorAPI.md §1)
case WM_LBUTTONDOWN: case WM_MOUSEMOVE: case WM_MOUSEWHEEL:
case WM_KEYDOWN:     case WM_CHAR:       case WM_IME_STARTCOMPOSITION:
case WM_HMEDITOR_DRAWGIFTRIGGER:              // 私有消息,
case WM_HMEDITOR_PHYCARET_BLINK1FRAME:        // 原样转发即可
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

完整 API 参考:**`doc/HMEditorAPI.md`**;设计深读:**`doc/Design.md`**。

## 自定义对象

从 `StuffObjBase` 派生,实现几何/绘制契约,对象即成为文档一等公民——布局、选取、撤销/重做、删除、围绕它的光标导航全部自动生效:

```cpp
class CStuffObjLinkAddr : public StuffObjBase {   // 超链接(来自 Demo)
    unsigned int GetHeight();                     // 必须实现
    unsigned int GetLength();                     // 必须实现
    void Show( HMEditorRoot*, HMEditorCanvas*, BOOL bUpdate2View );  // 必须实现
    // ... 可选:点选、半段克隆、JSON 导出访问者
};
```

注册 `fnCreateStuffObjType` 工厂后,自定义类型即可参与 JSON 导入。一个限制:JSON 交换格式目前只携带 string / image / tab / linefeed——自定义对象不参与 JSON 往返。

## 构建

用 **Visual Studio 2026** 打开 `hmeditor.sln`(工具集 **v145**,平台 Win32 / x64 / ARM64,Unicode)直接编。共 6 个工程:

| 工程 | 产物 |
|---|---|
| `hmeditor` | DLL + 导入库 |
| `Demo` | 宿主示例:一个窗口两个编辑器、按钮、拖放、自定义超链接对象 |
| `Sample` | 最小宿主 |
| `TestHMEditorPhyCaret`、`TestHMScrollBar` | 独立组件测试(直编源码,不依赖 DLL) |
| `HMEditorRegression` | 自动回归测试:隐藏宿主窗口驱动真实编辑器实例,退出码 = 失败用例数 |

**前置条件**:[jsoncpp](https://github.com/open-source-parsers/jsoncpp) 1.9.6 须位于**本仓库同级**的 `..\..\ThirdLib\jsoncpp-1.9.6`(解决方案把它的三个 .cpp 直接编入 DLL)。要么在仓库检出目录旁放一个 `ThirdLib` 目录,要么改 `hmeditor/hmeditor.vcxproj` 里的引用路径。

Demo 的运行时皮肤/图片资源源目录在仓库根的 `Debug/Image/` 与 `Release/Image/`(示例 EXE 从同级 `Image\` 目录加载皮肤);64 位输出目录(`x64/`、`ARM64/`)由生成后事件自动从 `Release/Image/` 拷出一份。

修 bug / 功能落地后,从仓库根运行 `run_regression.cmd`:全量重编 DLL 与回归工程(默认 ARM64 Release)并跑全部用例,退出码 0 = 全绿。

## 仓库结构

| 路径 | 说明 |
|---|---|
| `hmeditor/` | 核心 DLL(引擎源码,`inc/` 公共头) |
| `Demo/` | 集成示例——一个窗口两个编辑器、自定义对象、OLE 拖放 |
| `Test/Sample/` | 最小宿主程序 |
| `Test/TestHMEditorPhyCaret/`、`Test/TestHMScrollBar/` | 组件测试 |
| `Test/HMEditorRegression/` | 自动回归测试工程 |
| `doc/` | `Introduce.md` / `Design.md` / `HMEditorAPI.md`(中文) |
| `Debug/Image/`、`Release/Image/` | Demo 宿主的运行时皮肤资源 |

## 平台与依赖

- **语言**:C++(Win32 API + GDI+),不用 MFC
- **工具集**:Visual Studio 2026(v145),Win32 / x64 / ARM64,Unicode
- **依赖**:jsoncpp 1.9.6(同级 `ThirdLib` 检出,直接编入 DLL)、ATL 头
- GDI+ 启动/关闭与 OLE 初始化由宿主程序负责

## 备注

- 源码注释为 ASCII 英文;仅个别文件残留 GBK 编码的中文**字符串字面量**(如字体名"微软雅黑"),编辑这些文件时注意编码。
- 尚未关闭的条目记录在 `doc/Design.md`(插入/删除/擦除对象时后方对象的背景残影未验证、Dirty Area 是否改用单个 Union Rect、深文档 WM_SIZE 全量重画的性能)。
- `Move()` 的宽度变化带防抖;若在 resize 后需要立即读画布尺寸,调用 `GetGateway()->FlushPendingLayout()`。
- 编辑器定义了三个私有窗口消息(基址 `WM_USER + 2026`)用于 GIF 帧推进与光标闪烁——按接入示例原样转发即可。

## 许可证

待定——尚未选定许可证。在添加之前,代码按"保留所有权利"处理。
