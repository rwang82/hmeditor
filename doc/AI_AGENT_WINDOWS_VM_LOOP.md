# 给 AI 智能体：怎么从 Mac 连上 Windows 虚拟机，并在上面编译 / 测试 / 验证

> 这是 hmskin 项目的智能体在 2026-11 ~ 12 之间跑了几百轮构建 + 门禁总结出来的回路，
> 照抄可用。所有「坑」都真的踩过，每条都写了症状和解法。
> 读完先做 §9 的核对清单，再开始第一条命令。
>
> **本机实际值不入库**：文中的 `<VM_IP>` `<MAC_IP>` `<SMB_USER>` `<SMB_PASS_FILE>` `<MAC_SHARE>` `<MAC_REPO>`
> 是占位符，真实值放在同目录的 `AI_AGENT_WINDOWS_VM_LOOP.local.md`（`.gitignore` 已排除 `doc/*.local.md`）。
> 第一次接管：没有这个文件就按 §1 的表填一份，再照抄命令。

## 0. 一句话

仓库在 **Mac 的磁盘**上；Windows 虚拟机通过 **SMB 共享盘**直接编译这份文件（不拷贝）；
你在 Mac 上用 **ssh（ControlMaster 复用连接）**向虚拟机发命令，输出回流到 Mac；
Mac 和虚拟机看到的是**同一份文件**——日志、PNG 都在 Mac 侧直接读。

```
Mac（本机，Claude Code 跑在这里）
  │  ssh  <SMB_USER>@<VM_IP>   ───────►  Windows 11 ARM64（Parallels 虚拟机）
  │                                    │  pushd \\<MAC_IP>\data_windows\hmeditor
  │  SMB  \\<MAC_IP>\data_windows ◄┘  （= Mac 的 <MAC_SHARE>）
  └── <MAC_REPO>   ← 同一份文件
```

## 1. 环境（事实）

| 项 | 值 |
|---|---|
| 虚拟机 | Parallels 里的 **Windows 11 ARM64**（和 Mac 同架构，cl.exe 原生 ARM64） |
| 虚拟机 IP | `<VM_IP>`（Parallels 共享网络；Mac 在这个网络里是 `<MAC_IP>`） |
| ssh | Windows 上的 OpenSSH Server，**密钥登录**，账号 `<SMB_USER>`；`<SMB_USER>@<VM_IP>` |
| 共享盘 | Mac 的文件夹「data_windows」通过 SMB 共享；虚拟机里是 `\\<MAC_IP>\data_windows` |
| 仓库路径 | Mac：`<MAC_REPO>` ↔ 虚拟机：`\\<MAC_IP>\data_windows\hmeditor` |
| SMB 密码 | Mac 上的文件 `<SMB_PASS_FILE>`（**只从文件读，不要写进命令、不要打印**） |
| 编译器 | Visual Studio 2022/2026（用 `vswhere.exe` 找，别写死路径）；MSBuild |
| 控制台编码 | 中文 Windows：控制台和日志是 **GBK** |
| hmeditor 的门禁 | `run_regression.cmd [ARM64\|x64\|Win32] [Release\|Debug]`，默认 ARM64 Release：编 `hmeditor.sln` 的 `hmeditor;HMEditorRegression` → 跑 `ARM64\<配置>\HMEditorRegression.exe`，**退出码 = 失败用例数，0 = 全绿**，日志 `regression.log` 在仓库根。Win32 平台不跑门禁（用户 2026-12-20 定，有需求再说）；Debug 版开着断言，涉及销毁/观察者生命周期必跑 |

## 2. 建 ssh 主连接（每次 Mac 重启后一次；空闲 8 小时会过期）

```bash
mkdir -p /tmp/hmssh                       # Mac 重启后 /tmp 清空，socket 目录要先建
ssh -M -S /tmp/hmssh/%r@%h-%p -o ControlPersist=8h -o StrictHostKeyChecking=no -o BatchMode=yes -fN <SMB_USER>@<VM_IP>
ssh -O check -o ControlPath=/tmp/hmssh/%r@%h-%p <SMB_USER>@<VM_IP>     # 要看到 "Master running"
```

**为什么要主连接**：没有它，每条 ssh 命令各开一个新连接 = 一个新的 Windows 登录会话，
SMB 会话 / 盘符映射不跨会话，还会出现「`>nul` 重定向失效、连 `echo hi >nul` 都报找不到路径」
这种时好时坏的怪状态。**症状 = `net use` 报用户名或密码不正确 / `pushd` 报找不到路径 → 先重建主连接。**

## 3. 每条远端命令的固定形状（整个回路里最大的坑）

`net use`（连共享）+ `pushd`（进仓库）+ 你的命令 + `popd` **必须在同一条 ssh 调用里**：

```bash
PW=$(cat <SMB_PASS_FILE> | tr -d '\r\n')
ssh -o ControlPath=/tmp/hmssh/%r@%h-%p <SMB_USER>@<VM_IP> \
  "net use \\\\<MAC_IP>\\data_windows /user:<SMB_USER> $PW 2>&1 & taskkill /IM HMEditorRegression.exe /F 2>&1 & pushd \\\\<MAC_IP>\\data_windows\\hmeditor && run_regression.cmd & popd"
```

- 外层用**双引号**（让 `$(cat …)` 在 Mac 本地展开）；UNC 路径的反斜杠在 bash 双引号里写成 `\\\\`。
- `pushd` 到 UNC 路径会自动映射一个会话级盘符（`Y:`），`popd` 结束；不要自己去 `net use Z:`。
- `taskkill` 先清上次残留的回归 exe（它可能还占着输出文件）；没有就报「找不到进程」，无害。
- **不要带 `>nul`**，用 `2>&1`（见 §2）。
- 门禁退出码 = 失败用例数；`build.cmd` / `run_regression.cmd` 的构建错误 = 100。

## 4. 读输出

1. **控制台是 GBK**：`… 2>&1 | iconv -f GBK -t UTF-8`。但 MSBuild 的日志经 iconv 可能变乱码，
   查编译错误直接对日志文件 `grep -a -nE "error C|error LNK|fatal" regression.log`（`-a` 按 ASCII 找，忽略编码）。
2. **日志文件就在 Mac 这边**（共享盘）：`regression.log`、`build.log` 在仓库根，`ls -la` 看 mtime 判断是否在跑，`tail`/`grep -a` 直接读。
3. **长任务**（全量门禁 10 ~ 20 分钟）：用后台运行（Claude Code：Bash 工具的 `run_in_background`），
   等完成通知再用 `TaskOutput` 取结果。**不要** `| iconv | tail`（管道缓冲到 EOF 才出字），
   **不要** `sleep` 轮询；中途想看进度：VM 上的进程或日志 mtime（§7）。
4. exe 自己的输出最好在 .cmd 里重定向到文件再 `type`（§6 的 `.cmd` 写法）；经 ssh 直接跑一个 exe，控制台输出有时看不到。

## 5. hmeditor 的门禁怎么跑（以仓库里的 `run_regression.cmd` 为准）

```bash
# 全量门禁（默认 ARM64 Release；涉及销毁 / 观察者生死的改动，再跑一遍 Debug：run_regression.cmd ARM64 Debug——Release 会把 UB 放过）
PW=$(cat <SMB_PASS_FILE> | tr -d '\r\n')
ssh -o ControlPath=/tmp/hmssh/%r@%h-%p <SMB_USER>@<VM_IP> \
  "net use \\\\<MAC_IP>\\data_windows /user:<SMB_USER> $PW 2>&1 & pushd \\\\<MAC_IP>\\data_windows\\hmeditor && run_regression.cmd & popd" \
  > /tmp/hmeditor_gate.txt 2>&1; echo "exit $?"; tail -3 /tmp/hmeditor_gate.txt
grep -a -nE "REGRESS|FAIL|passed" <MAC_REPO>/regression.log | tail -5
```

- 快速迭代（只改了一处、想快点看结果）：写一个临时 `tmp_quick.cmd`（§6）= 只编回归工程 + 跑 exe，1 ~ 2 分钟一轮；用完删掉 .cmd 和 .tmp。
- 回归 exe 是控制台程序、里面会建窗口：**ssh 会话里建窗口、GDI / GDI+ / Direct2D / DirectWrite 画图、`PrintWindow` / `BitBlt` 进内存 DIB 都能用**
  （hmskin 的无头门禁和所有 spike 都这样跑，几百轮）。但 ssh 启动的进程落在**没有 window station 的会话**里，窗口不可见——
  需要**人眼看的 GUI、真实键鼠输入、拖动**，只能让用户在 VM 桌面上双击一个 `.cmd` 来做。第一次接管先跑一遍门禁，若有用例必须可见桌面，和用户分工。

## 6. 从 Mac 往 VM 发复杂命令：写成 .cmd 文件

cmd 的 `%VAR%`、反引号、`for /f`、`%ProgramFiles(x86)%` **不能经 bash 直接传**（bash 会吃掉 `$`、反引号、`%`）。
把命令写成 **.cmd 文件放到共享盘的仓库根**，再 ssh 去调它。

- **行尾必须是 CRLF**。写法：Python `open(p,'w',newline='')` + 字符串里用 `\r\n`；或 `printf '...\r\n' > x.cmd`；或写完 `sed -i '' 's/$/\r/' x.cmd`。
- 找 MSBuild 的标准写法（vswhere）：

```bat
@echo off
setlocal
cd /d %~dp0
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -property installationPath`) do set "VSPATH=%%i"
"%VSPATH%\MSBuild\Current\Bin\MSBuild.exe" Test\HMEditorRegression\HMEditorRegression.vcxproj /t:Build /p:Configuration=Release /p:Platform=ARM64 /p:SolutionDir=%~dp0 /nr:false /v:m > tmp_build.log 2>&1
if errorlevel 1 exit /b 99
ARM64\Release\HMEditorRegression.exe > tmp_run.txt 2>&1
echo exit %errorlevel%
```

  要点：`/p:SolutionDir=%~dp0` 显式给（没有 .sln 上下文时它会退化成工程自己的目录，共享的输出布局就乱了）；
  `/nr:false` 关 node 复用（残留的 MSBuild 节点会空转 15 分钟，占用内存）；
  **先看 `tmp_build.log` 有没有 error 再信 exe 的结果**——构建失败时旧 exe 还在，会跑出误导的「全绿」。

- 调用：`ssh … "net use … & pushd \\\\<MAC_IP>\\data_windows\\hmeditor && tmp_quick.cmd & popd"`。
- 一次性的探针程序（spike）同理：`call "%VSPATH%\VC\Auxiliary\Build\vcvarsall.bat" ARM64` → `cl /nologo /EHsc /DUNICODE /D_UNICODE spike.cpp /Fe:spike.exe`
  （库用 `#pragma comment( lib, … )`）→ `spike.exe > out.txt 2>&1`；用完删。

## 7. 判断「在编译吗」、处理残留

- `MSBuild.exe` 有 4 个不代表在构建（node 空转）；看 `cl.exe` / `link.exe` 是否有新的 CreationDate，或日志 mtime（`build.cmd` 一启动就重写它）。
- 查进程：
  `ssh … "powershell -Command \"Get-CimInstance Win32_Process -Filter \\"name='cl.exe' or name='link.exe' or name='msbuild.exe' or name='cmd.exe'\\" | Select Name,ProcessId,ParentProcessId,CreationDate\""`
- **本地杀掉 ssh ≠ 远端死**：用户中断 / Claude 重启只杀本地客户端，VM 上的 cmd / msbuild / link 进程树继续跑并占着共享。
  恢复前先按 CreationDate 找到根 cmd，`taskkill /F /T /PID <根 pid>` 清干净，再 `timeout 15 ssh … dir` 探一下共享是否响应，然后才重跑。
- **构建/测试不要并行**：两个 msbuild 同时写同一个输出目录会互踩；门禁前 `taskkill` 残留。

## 8. 视觉验证怎么做（无头）

1. 回归程序里把窗口画进 32 位 DIB（`PrintWindow` 或 `WM_PRINT` 到内存 DC），像素直接断言（数某种颜色的像素、墨迹包围盒）。
2. 同时存 PNG 到共享盘（GDI+ `Bitmap::Save`，`image/png` 编码器用 `GetImageEncoders` 找 CLSID）。
3. **Mac 侧直接看图**：Claude Code 的 Read 工具能看 PNG；看细节用 `sips -c 高 宽 --cropOffset y x in.png --out crop.png` 裁剪，`sips -z 高 宽` 放大 3 倍。
   hmskin 的教训：**改了量宽 / 绘制一定要看 PNG**——有一次门禁全绿却把「车位」画成了「车」（布局矩形刚好等于步进宽时丢了末字），是 PNG 抓到的。
4. 像素探针别落在抗锯齿边上（离边 ≥ 2px）；底色已知的用「与底色差 > 容差」找墨迹。

## 9. 第一次接管的核对清单（做完再开工）

- [ ] `ssh -O check …` 显示 Master running；否则按 §2 重建。
- [ ] `net use` + `pushd … && dir /b` 能列出仓库（同一条 ssh）。
- [ ] 密码文件 `<SMB_PASS_FILE>` 存在（不存在就问用户）。
- [ ] `vswhere` 能找到 MSBuild（在 .cmd 里跑一次 `/t:Build` 看日志）。
- [ ] 跑一遍 `run_regression.cmd`：记录基线（退出码、日志里的 passed/failed 行、耗时）。
- [ ] 跑一遍 `run_regression.cmd ARM64 Debug`：Debug 开着断言；harness 用 SIGABRT+longjmp 兜住 assert，被中止的用例会点名 `FAIL (an assert() ...)`，看到就要查。
- [ ] 确认回归 exe 在 ssh 会话里能跑完（hmeditor 现已全自动 33/33）；将来若有必须真实输入桌面的用例 → 按 §12 的交互式计划任务配方投桌面会话跑。
- [ ] 把上面的事实（IP、路径、基线数字、必须桌面的用例）写进**你自己的记忆文件**，下次会话直接用。

## 10. 故障速查

| 症状 | 原因 | 解法 |
|---|---|---|
| `net use` 报「系统错误 86」/「用户名或密码不正确」 | Mac 改过密码后共享「选项」里的账号勾选状态失效；或主连接断了 | Mac「系统设置 → 通用 → 共享 → 文件共享 → 选项…」把 <SMB_USER> 取消勾选再勾选；重建主连接；Mac 刚重启 SMB 可能拒绝几分钟，重试 |
| `pushd` 报「系统找不到指定的路径」 | `net use` 和 `pushd` 不在同一条 ssh；或没主连接 | 合并到一条；重建主连接 |
| `echo hi >nul` 都报错 | 没主连接的新会话 | 重建主连接；命令里别用 `>nul` |
| `link.exe` 挂死几分钟、之后所有访问共享的命令静默阻塞 | 走了 Parallels 共享文件夹 `\\Mac\…`（prl_fs） | **门禁一律走 SMB `\\<MAC_IP>\data_windows`，ssh 会话里禁用 `\\Mac\…`**；挂死只能重启 VM |
| 构建报 C3859 / C1076（PCH 虚拟内存不够） | 并行 / 残留的 cl.exe 和 MSBuild 节点 | `/nr:false`、`/t:` 只编需要的工程、串行；先清残留 |
| 日志中文乱码 / grep 不到 error | GBK | `iconv -f GBK -t UTF-8`，或 `grep -a` 只找 ASCII |
| exe 跑了但「全绿」可疑 | 构建失败后跑的是旧 exe | 先 `grep -a "error" build.log`，再信 exe |
| `LNK1104 无法打开 hmeditor.dll` | 桌面上还跑着 Demo.exe，它占着 DLL，链接器写不了（`run_regression.cmd` 本身不杀任何进程；§3 命令行里的 `taskkill` 只清回归 exe，不清 Demo） | 构建前 `taskkill /IM Demo.exe /F`——给人看的 Demo 要先关掉再重建 |
| 刚构建完的 exe 第一跑很慢、时序测试失败 | Defender 扫描新 exe（`Sleep(15)` 实际 ~50ms） | 时序敏感的测试给慢机器留余量；单独重跑一次确认是不是偶发 |
| `cd` 之后文件建到了别处 | Claude Code 的 Bash 工具 cwd 跨命令保持 | **所有路径用绝对路径**，或每条命令先 `cd` 到仓库根 |
| 多行 Edit 老匹配不上 | 源文件里 tab / 空格混用 | 用 Python 按锚点切（`s.index` + 断言 count==1） |
| ssh 直接跑 exe 看不到输出 | 控制台没挂上 | 在 .cmd 里 `exe > out.txt 2>&1` 再读文件 |

## 11. 工作约定（hmskin 的做法，建议沿用）

- 任何提交前 `run_regression.cmd` 必须全绿，无例外；涉及销毁 / 观察者生死的改动再加跑 `run_regression.cmd ARM64 Debug`。
- 先在计划里写清楚要量什么（S0 实测），再写功能；「原生行为」的断言必须实测，不凭记忆。
- 不自动提交：报告结果 → 用户验收（GUI 的由用户在 VM 桌面双击 .cmd 看）→ 用户说「提交」再提交，说「推送」再推送。
- 回归源码保持纯 ASCII（中文 / emoji 用 `\u` / `\U0001xxxx` 转义），避免 GBK / UTF-8 混编的编译问题。
- 用完的临时文件（`tmp_*.cmd`、`*.tmp`、spike 的 .exe / .obj）立刻删；它们不在 .gitignore 里。

## 12. hmeditor 实测补记（2026-12-20）

- **当前基线（2026-12-27）**：harness 共 35 个用例（R1–R35，2026-12-27 加 `InsertMissingPicture`：图片文件缺失时插入被拒、不崩），ssh 会话 ARM64 Release / Debug 均 35/35，x64 Release 由 CI 把关；`regression.log` 只保留最近一次运行，本节其余数字是 2026-12-20 各阶段的记录（用例数当天从 22 → 33）。
- 整轮门禁（增量构建 + 当时 25 个用例）约 **75 秒 ~ 2 分钟**（ssh 会话与桌面会话一样）。
- **ssh 包装后的 exit code 永远是 0**（§3 那一行的末尾是 `popd`），拿不到门禁自己的退出码——结果只认
  `regression.log` 里的 `HMEditor: REGRESS summary N pass, M fail` / `REGRESS FAILED` 行；构建错误先
  `grep -a -cE "error C[0-9]+|error LNK|fatal error" regression.log`，为 0 再信 exe 的结果。
- **靠修饰键的三条用例**：`ShiftUpAcrossPic`(R13)、`CmdBehavior`(R19)、`ZoomScale`(R21)——它们要"按住 Shift / Ctrl"。
  原来用 `keybd_event`，而 ssh 会话没有输入桌面，异步键状态推不动，ssh 里确定性 22 pass / 3 fail（不是偶发）。
  **2026-12-20 已去桌面化**：引擎全部 31 处 Shift / Ctrl 判断改走 `GetAsyncKeyStateOverride()`（`HMEditorMisc.h`：先查覆盖表，
  没覆盖就 `::GetAsyncKeyState`），harness 用测试缝 `HMEditorSetKeyStateOverride( vk, 1 / -1 )` 按住 / 放开
  （helper：`HoldModifier` / `ReleaseModifier`）。改完当时 **ssh 会话 Release / Debug 都是 26/26 全绿**（用例当日续增至 33，同样全绿），门禁全自动；
  新用例需要修饰键时用这两个 helper，别再用 `keybd_event`。
- **桌面会话配方（备用）**：人眼验证、或将来又出现必须真实输入桌面的用例时，用"交互式计划任务"把程序投进桌面会话
  （`qwinsta` 里 rom 已登录、运行中的 `console` 会话）。做法（文件全是临时的，用完删）：
  1. 共享盘仓库根写 `tmp_desktop_gate.cmd`（CRLF）：`pushd \\<MAC_IP>\data_windows\hmeditor` →
     `call run_regression.cmd > C:\Users\<SMB_USER>\hm_gate.txt 2>&1` → `echo exit %errorlevel% >> 同一文件` → `popd`
  2. 写 `tmp_hm_task.ps1`（CRLF）：
     `$a = New-ScheduledTaskAction -Execute cmd.exe -Argument ('/c "' + $cmd + '"')`（`$cmd` = 上面 .cmd 的 UNC 路径）；
     `$p = New-ScheduledTaskPrincipal -UserId $env:USERNAME -LogonType Interactive -RunLevel Limited`；
     `Register-ScheduledTask -TaskName hmeditor_agent_gate -Action $a -Principal $p -Force`；
     `Start-ScheduledTask -TaskName hmeditor_agent_gate`
  3. ssh 跑这个 .ps1（`powershell -NoProfile -ExecutionPolicy Bypass -File tmp_hm_task.ps1`），之后每隔 20s
     `findstr /B exit C:\Users\<SMB_USER>\hm_gate.txt`，出现 `exit N` 即结束（N = 门禁退出码）。
  4. 收尾：`Unregister-ScheduledTask -TaskName hmeditor_agent_gate -Confirm:$false`，删 VM 上的 `hm_gate.txt` 与共享盘上的临时文件。
  桌面会话访问 SMB 共享不需要额外凭据（先用 `dir \\<MAC_IP>\data_windows\hmeditor > C:\Users\<SMB_USER>\hm_probe.txt` 投个探针确认）；
  **别用 Z:**（那是 Parallels 共享文件夹 `\\Mac\…`，见 §10）。前提：桌面已登录且**未锁屏**——锁屏时 `GetAsyncKeyState` 仍读到 0。
  2026-12-20 实测：桌面会话 26/26（当时用例数）；去桌面化之后 ssh 会话同样全绿，此配方只在上述备用场景才需要。
- 复跑不重编：`pushd … && ARM64\Release\HMEditorRegression.exe > tmp_run.txt 2>&1 & popd`，Mac 侧直接读 `tmp_run.txt`，用完删。
- **x64 门禁**（`run_regression.cmd x64`）：2026-12-20 首跑全绿（当时 26/26；首次全量编译约 2 分钟，产物在 `x64\Release\`）。Win32 平台不跑门禁。
- **像素探针**（§8 的无头视觉验证）：harness 里已有 `CountInkPixels( pEditor, rcView, rcProbe, &rcInk )`（R27 EraseResidue）——内存 DC 走 `UpdateView` 贴图,数与画布底色不同的像素并给出墨迹包围盒,渲染期间自动藏光标。要看外观(芯片、底色、残留)直接复用它,别再自己搭。可选尾参 `unsigned int* puSoft`（R34）再数"既非底色也非文字色"的**抗锯齿像素**——位图字体/无平滑渲染下为 0,用它判断文字是否平滑。
- **留图取证**：`SaveProbeBmp( 名字, 编辑器, 视口矩形 )` 在设了环境变量 `HMEDITOR_REGRESS_DUMP=<输出目录>` 时把编辑器渲染成 32bpp BMP（`.cmd` 里 `set HMEDITOR_REGRESS_DUMP=%~dp0tmp_dump`），不设则什么都不写；Mac 侧 `sips -s format png x.bmp --out x.png`、`sips -c 高 宽 --cropOffset y x` 裁剪、`sips -z` 放大后用 Read 看。2026-12-21 打字锯齿（R34）的修前/修后图就是这么取的：先 `git stash` 掉 DLL 修复跑一遍（用例红 + 存图），`stash pop` 再跑一遍（绿 + 存图）。
- **Demo 桌面截图配方（备用，给用户看的"人眼证据"）**：交互式计划任务里跑 PowerShell——`Start-Process` UNC 路径的 `ARM64\Release\Demo.exe`（Demo.exe 与 hmeditor.dll 同在 `$(SolutionDir)ARM64\Release\`，门禁重建 DLL 后 Demo 直接用新 DLL，不必重编 Demo）→ `SetForegroundWindow` → `GetWindowRect` 算输入框位置（窗口底边上 60px）→ **`mouse_event` 真点一下**（输入框拿到键盘焦点）→ `SendKeys.SendWait` 打字 → `Graphics.CopyFromScreen` 存 PNG 到共享盘 → `CloseMainWindow`。注意 VM 的中文 IME 开着时 `SendKeys` 的拉丁字母会被 IME 吃成汉字（2026-12-21 的截图里就混进了汉字，正好当 CJK 样本）；要纯英文先切输入法——脚本里可用 `ImmGetDefaultIMEWnd(hWnd)` 拿到 Demo 线程的默认 IME 窗口，`SendMessage(hIME, 0x0283 /*WM_IME_CONTROL*/, 2 /*IMC_SETCONVERSIONMODE*/, 0)` 切成英文模式（2026-12-26 验证，`SendKeys` 的字母原样进编辑器）。
- **宿主重画计数**：启动前 `$env:HMEDITOR_DEMO_PAINT_COUNT='1'`，Demo 会把 `WM_PAINT` 次数写在标题栏（`[host paints: N]`），脚本用 `GetWindowText` 读——用来实证"打字不触发宿主重画"（2026-12-26：打第 1 个字 +1（空↔非空翻转），之后 9 个字 +0；退格删空 +1）。
- **Debug 门禁**（`run_regression.cmd ARM64 Debug`，2026-12-20 跑通）：产物在 `ARM64\Debug\`，全量重编+运行约 2 分钟。
  第一次跑发现它根本跑不完：harness 的 R2 故意传 NULL 给 `InsertJsonData`，DLL 里的 `assert(FALSE)` 在 Debug 下触发 →
  CRT `abort()` → 进程 exit code 3，脚本把 3 误读成"3 个用例失败"，后面的用例全没跑。修法：① harness `main` 装 `SIGABRT`
  处理器 + 每用例 `setjmp/longjmp`，断言中止的用例点名 `FAIL (an assert() in the DLL aborted the case)` 后继续跑，
  `_set_error_mode(_OUT_TO_STDERR)` 让 assert 不弹对话框（桌面会话也不弹）；② Gateway 5 处参数校验 `assert(FALSE)`
  （NULL pos / 未知字体 id）改为 `OutputDebugString` 日志 + 返回 FALSE——宿主传错参数是环境错误，不断言。
  结果：Debug 23/3（同样三条 keybd 用例，去桌面化后 33/33），**Debug 下零内部断言**。
