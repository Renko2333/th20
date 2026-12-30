# th20 构建指南

在 Windows x64 上构建 Win32 Release。公开版构建无需原版 EXE。若要逐字节复现原版，请自行提供对应的 EXE。两种模式均不需要游戏数据包。以下命令都在仓库根目录的 PowerShell 中执行。

## 准备环境

- 安装 [Visual Studio 2022 或 Build Tools 2022](https://learn.microsoft.com/en-us/visualstudio/releases/2022/release-history)，选择[使用 C++ 的桌面开发](https://learn.microsoft.com/en-us/cpp/build/walkthrough-compiling-a-native-cpp-program-on-the-command-line?view=msvc-170)，包括 MSBuild、v143 x86/x64 工具和 Windows SDK。
- 准备 Python 3.10 或更新版本及 `curl.exe`。脚本只使用 Python 标准库。工具包由微软提供，使用时应具备相应许可。

首次构建运行以下命令。先确认第一条成功，再执行第二条。

~~~powershell
python -I tools/prepare.py
python -I tools/build.py
~~~

[准备脚本](tools/prepare.py)从微软的 Visual Studio 下载站和 NuGet 下载九个包，逐包校验 SHA-256，在 `.local/msvc` 中解包并生成 C++/WinRT 头文件。它不会安装或替换系统工具。以后重新构建只需第二条命令。

| 组件 | 固定版本 |
|---|---|
| MSVC、CRT 与 LINK | VS 2022 17.14.7 清单，工具目录 14.44.35207，HostX64 到 x86 |
| Windows SDK 头文件、工具和 x86 库 | [Microsoft.Windows.SDK.CPP](https://www.nuget.org/packages/Microsoft.Windows.SDK.CPP/10.0.26100.3916) 和 [CPP.x86](https://www.nuget.org/packages/Microsoft.Windows.SDK.CPP.x86/10.0.26100.3916) 10.0.26100.3916 |
| C++/WinRT | [Microsoft.Windows.CppWinRT 2.0.250303.1](https://www.nuget.org/packages/Microsoft.Windows.CppWinRT/2.0.250303.1) |
| D3DX | [Microsoft.DXSDK.D3DX 9.29.952.8](https://www.nuget.org/packages/Microsoft.DXSDK.D3DX/9.29.952.8) |

离线准备时，把先前下载的 `.local/packages` 目录带到本机，运行 `python -I tools/prepare.py --offline .\packages`，将路径替换为包含五个 VSIX 和四个 NUPKG 的目录。已经备好同一套解包目录时，也可直接将环境变量 `TH20_KIT` 指向包含 tools、sdk、cppwinrt、d3dx 的目录。使用仓库默认位置时请勿设置该变量。

## 选择构建方式

两个模式都使用同一份 [Win32 Release 工程](src/th20.vcxproj)。脚本通过 vswhere 定位 MSBuild，执行全量 `Rebuild`，由 CL、RC 和 LINK 原生构建。两种模式只在资源编译时使用不同的图标。

### 公开版

仓库只提供 [32 × 32 的纯黑占位图标](src/th20.ico)。全新检出后直接运行 `python -I tools/build.py` 即可。即使本地备有原版，也可以显式选择公开版。

~~~powershell
python -I tools/build.py --public
~~~

验收副本为 `bin/Public/th20.exe`。固定的 SHA-256 为

~~~text
69d8bb19851216964d6edd7813f24eaf2b3cf3dd9fca707f2318610b30000ca0
~~~

### 原版匹配

使用自己持有的 1.00c 版 `th20.exe`。可以在仓库根目录新建 `original` 文件夹并将原版放入其中，脚本会自动发现 `original/th20.exe`。这个目录由 Git 忽略，脚本不会向仓库的上级目录查找。也可以用 `--original` 指定其他位置的文件。下面两条命令任选其一。

~~~powershell
python -I tools/build.py
python -I tools/build.py --original ".\original\th20.exe"
~~~

显式指定的路径优先。脚本在编译前验证原版的 SHA-256，版本不符会停止。原版仅作为文件读取，不会运行。脚本从 PE 资源目录读取图标组和图标图像，生成临时 ICO 供 RC 使用。临时目录位于 `out/`，构建结束后自动清理。不会覆盖 `src/th20.ico`，也不会把原版的程序代码用作链接输入。

原版和验收副本 `bin/Matched/th20.exe` 必须具有以下 SHA-256，脚本还会比较二者的全部字节。

~~~text
e6c4371e214c95dd4dbcaaf6818c79c5e89881270f65b62b8c3c965b65851e2d
~~~

如使用默认原版位置，可另行复核。

~~~powershell
fc.exe /b .\original\th20.exe .\bin\Matched\th20.exe
~~~

## 原生输出与验收

两种模式最近一次原生链接的结果位于 `bin/Release/th20.exe`，调试时配合同目录的 PDB、MAP 使用。运行 `python -I tools/build.py --native-only` 只生成原生输出，可与上述任一模式组合。请将原版放在构建输出目录 `bin/` 和 `out/` 之外。

[验收脚本](tools/release.py)根据 [PE32 结构](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format)，只在内存副本中恢复 COFF 时间戳、四个调试目录时间戳以及 CodeView RSDS 的 GUID 和 Age。两种验收副本均为 1,858,560 字节。每次都对完整文件验证对应的 SHA-256，图标也在校验范围之内。两份副本相差 2,669 字节，全部位于图标像素区。

原生输出保留本次构建的时间戳和 PDB 标识，验收副本无法配用本次的 PDB。切换模式只更新所选模式的验收结果。若目标路径已有不同内容或校验失败，脚本会报错并保留旧文件。请以当前命令的退出状态和输出哈希为准。

## 如何复核编译设置

工具目录名为 `14.44.35207`，其中 CL 报告的版本为 `19.44.35211`，LINK 为 `14.44.35211.0`。准备脚本采用 VS 2022 17.14.7 清单中的工具包。原作者安装的 IDE 补丁版本仍无法确定。

工程使用 Win32 Release，关闭编译优化（`/Od`），以 `/MT` 静态链接运行库。下表记录在同一份源码和工具链上逐项改变设置的结果。排查构建差异时，可以先核对编译命令、MAP 和调试目录，再检查源码。

| 工程设置 | 对照结果 |
|---|---|
| [预编译头](https://learn.microsoft.com/en-us/cpp/build/reference/yu-use-precompiled-header-file?view=msvc-170) | `core/stdafx.cpp` 用 `/Yc` 创建预编译头，其余 102 个单元用 `/Yu` 读取。保留全部 103 个输入并关闭预编译头后，MAP 中的 `identityMatrix` 从 9 份增至 103 份，调试目录中 `.rdata` 分组的长度从 224,800 增至 231,072 字节。 |
| [语言模式](https://learn.microsoft.com/en-us/cpp/build/reference/permissive-standards-conformance?view=msvc-170) | `/std:c++20` 隐含 `/permissive-`，工程在其后指定 `/permissive`。去掉后一个选项，MAP 中少了 283 个 `std::forward` 和 106 个单参数 `std::move` 实例。 |
| [异常处理](https://learn.microsoft.com/en-us/cpp/build/reference/eh-exception-handling-model?view=msvc-170) | `/EHsc` 生成的 MAP 有 814 个 `__ehhandler$` 符号。改用 `/EHs` 后增至 863 个，改用 `/EHa` 增至 1,307 个。在 `/EHsc` 上加 `/EHr` 则增至 3,863 个。 |
| [浮点模式](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior?view=msvc-170) | `/fp:strict` 保留了 [ShotInf::InitDriftAngle](src/game/plyshot.cpp) 中 `PI / 18` 的运行时除法。改用 `/fp:precise` 后，编译器提前计算了这个常量。 |
| [SDL 检查](https://learn.microsoft.com/en-us/cpp/build/reference/sdl-enable-additional-security-checks?view=msvc-170) | 用 `LINK /dump /headers` 查看原版和原生输出，调试目录的 `feat` 记录都显示 `/sdl=103`。关闭该选项后计数为 0，多个类的构造过程随之改变。 |

在命令行单独试编时也要留意这两个语言选项的先后顺序。以 [CharaScoreInf](src/game/score.h) 的排行榜为例，编译器展开首行 10 项的初始化，再为剩余 60 项调用数组构造例程。按工程的选项顺序编译，`score.obj` 在这里引用 `HighScoreEntry` 的默认构造函数。去掉 `/permissive` 后，同一处改为调用 `__builtin_array_init_helper<HighScoreEntry>`。这两种生成方式在链接前就能区分。

可用工具包的 `ehdata.h` 和 `ehdata_values.h` 核对原版异常处理记录。按本次 MAP 解析，814 个带异常处理的函数名对应 738 个函数地址。它们登记了 252 个处理入口，最后都跳转到 `__CxxFrameHandler3`。这些入口引用的 225 份 `FuncInfo` 覆盖了原版 `.rdata` 中全部以 `EH_MAGIC_NUMBER3` 开头的记录。

判断 `noexcept` 时还需检查调用方。例如 [FVector](src/core/vector.h) 的默认构造函数本身没有单独的处理入口。只去掉这个构造函数的 `noexcept`，MAP 中会少 9 个处理符号，同时多出 24 个。给两个带参构造函数加上 `noexcept` 则仍能匹配。单凭入口缺失不能判断原稿有没有写异常说明。

### 预编译头里的精灵定义

可以用 `Select-String -LiteralPath bin/Release/th20.map -SimpleMatch identityMatrix` 查看九份单位矩阵。在原版中搜索相同的 64 字节浮点矩阵也能找到这九个位置。只有四份在最终代码中有直接引用，分别对应 `sprtanim.obj`、`sprtdraw.obj`、`ascii.obj`、`background.obj`。

另外五份中，一份来自创建预编译头的 `stdafx.obj`。[精灵重置函数](src/core/sprtlib.h)在 `sprtlib.obj`、`bullet.obj`、`laser.obj`、`smallscore.obj` 中各引用一份矩阵，链接后这些调用都指向 `sprtanim.obj` 中的定义。用工具包的 `LINK /dump /relocations` 检查 `out/game/Win32/Release` 中的目标文件，统计代码节中指向 `identityMatrix` 的 `DIR32` 重定位，共有 15 处。链接后保留 10 处。

若将重置函数的定义移入 `sprtanim.cpp`，入口仍在 `0x4299D0`，矩阵却只剩四份。保留头文件内的定义、仅从预编译头移除 `sprtlib.h` 时，矩阵增至 81 份。这个对照有助于排查代码入口一致而只读数据顺序不同的情况。

## 如何复核链接输入

在当前 PowerShell 会话中设置 `$env:TraceLinkLibraries = 'true'` 后运行构建命令，可查看 [LINK 搜索库和装入成员的记录](https://learn.microsoft.com/en-us/cpp/build/reference/verbose-print-progress-messages?view=msvc-170)。完成后用 `Remove-Item Env:TraceLinkLibraries` 恢复默认输出。本工程从导入库中解析了 264 个函数，其中 53 个未进入最终导入表。核对最终导入时，以 EXE 的导入表和本次生成的 MAP 为准。

[项目文件](src/th20.vcxproj)先继承系统库，再列出 DirectX 等附加库。[`mother.cpp`](src/game/mother.cpp) 用 `#pragma comment(lib, "gdiplus.lib")` 引入 GDI+。[LINK 会先搜索命令行显式列出的库](https://learn.microsoft.com/en-us/cpp/build/reference/defaultlib-specify-default-library?view=msvc-170)。将继承项移到附加库之后，首个导入的 DLL 会从 `KERNEL32.dll` 变为 `DINPUT8.dll`。

只把 GDI+ 改成显式库列表的最后一项，12 个 DLL 的顺序与 211 个导入项均不变，但 10 个 GDI+ 跳转入口都会前移。可以在 MAP 中查找 `_GdipAlloc@4`，原版对应入口为 `0x543DE0`，上述改法会移到 `0x5406CC`。把同一条 `#pragma` 移到 `mother.h` 仍能匹配，无法据此确定原作者把它写在哪个文件里。

## 工程约定

- 源文件采用 UTF-8，执行字符集为代码页 932。CL 用 `/pathmap` 映射 `__FILE__`，LINK 用 `/PDBALTPATH` 写入发布时的 PDB 路径。在固定的 CL 版本中，关掉 `/experimental:deterministic` 会产生 D9007 警告，路径映射也会被忽略。
- 分配记录包含实际行号和类型名，移动调用会影响产物。`NEW_OBJECT` 共用一个按值接收构造参数的模板。省略构造参数时，工程使用的 [MSVC 传统预处理器](https://learn.microsoft.com/en-us/cpp/preprocessor/variadic-macros?view=msvc-170)会去掉 `__VA_ARGS__` 前的逗号。
- LINK 会提示 `/LTCG` 没有需要生成的代码。工程关闭了编译器的全程序优化，但保留链接器的 `/LTCG:incremental`。在这版工具链上，移除该选项会丢失原版调试目录中的类型 14 记录。
- 目标为 32 位 x86。`FrontInf::startMessage` 开头用 MSVC 内联汇编直接表达 `FINIT`，保留原版的浮点初始化行为。原作者是否使用相同的源码写法仍未确定。
- 本仓库只构建主程序。外部游戏资源、存档和回放均不参与构建或逐字节验收。
