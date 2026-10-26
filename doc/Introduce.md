# HMEditor 简介

## 定位

HMEditor 是一个 Win32 C++ 富文本编辑器 **DLL**,面向即时通讯类客户端的内容编辑场景(聊天输入框 / 消息显示框 / 聊天记录框)。宿主程序把它附着到自己的窗口上使用,不创建自己的窗口。

## 核心结构

```
┌─────────────────── 宿主窗口 ───────────────────┐
│  ┌─ View(视口,宿主窗口上的一块矩形)──────┐    │
│  │   ┌─ Canvas(内存位图画布)────────┐  │    │
│  │   │   全部内容绘制到这块大位图上,   │  │    │
│  │   │   滚动/视口移动只是位图的贴图   │  │    │
│  │   └────────────────────────────┘  │    │
│  │   ScrollBar(自绘皮肤滚动条)        │    │
│  │   ├ Start Button(上/左箭头按钮)    │    │
│  │   ├ End Button(下/右箭头按钮)      │    │
│  │   └ Thumb Button(滑块)             │    │
│  └────────────────────────────────────┘    │
└──────────────────────────────────────────────┘
```

两个对外形态:

- **HMEditor** —— 不带滚动条的编辑器
- **HMEditorScrollable** = HMEditor + HMScrollBar 组合(带皮肤滚动条)

## 可插入的对象类型

| 类型      | 类                  | 说明                           |
| ------- | ------------------ | ---------------------------- |
| 文字      | StuffObjTxtSeg     | 富文本段,支持字体/颜色                 |
| 静态图片    | StuffObjPicGdiplus | gdiplus 支持的格式(bmp/jpg/png…)  |
| GIF 动画  | StuffObjPicGif     | 可播放动画                        |
| Tab 占位符 | StuffObjTab        | 制表位                          |
| 换行符     | StuffObjLineFeed   |                              |
| 自定义对象   | StuffObjBase 派生    | 见 HMEditorAPI.md 与 Design.md |

## 光标对象设计

| 光标类            | 含义                              |
| -------------- | ------------------------------- |
| CaretObjBegin  | 编辑器为空时点击出现的光标(文档起点)             |
| CaretObjStone  | 图片等"内部不可能出现光标"的对象,光标只能在其**前/后** |
| CaretObjTxtSeg | 字符串内部的光标                        |

所有光标都带 `m_uXPosHitTest` 属性:上下移动光标时,以它确定新光标的 X 位置,而不是简单沿用当前 X 坐标——这样跨越不同高度对象(如大图片)时行为符合直觉。

物理闪烁光标由 HMPhyCaret 实现(自绘 + 独立闪烁线程),不使用系统 Caret。

## 命令与 Undo/Redo

从外部插入的每个内容,添加/修改/删除都是**一个命令**:

- CCmdInsertTxtDataToTxtSeg / CCmdInsertStuffObjArray / CCmdInsertStuffObjArrayToTxtSeg
- CCmdDeleteStuffObj / CCmdDeleteStuffObjById / CCmdDeleteTxtDataInTxtSeg / CCmdDeleteStuffObjArray / CCmdDeletePickedObjs
- CCmdSetAttribute

所有操作支持 Undo/Redo(命令模式,上限可配,见 Design.md)。

## 测试关注点

1. 排版是否错乱
2. 光标是否在正确位置
3. 滚动条是否正常、Thumb 长度是否合理
4. 同一窗口上的 2 个 HMEditor 是否互相影响
5. 内容闪烁
