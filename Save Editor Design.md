# 剑星存档修改器 — 设计文档

## 1. 项目概述

| 项目 | 说明 |
|------|------|
| **项目名称** | 剑星存档修改器（Save Editor） |
| **项目路径** | `D:\Vibe Coding\Save Editor` |
| **用途** | 读取游戏 `.sav` 存档文件（GBK 编码），查找并批量替换其中的 SteamID64 标识符，同时自动创建备份 |
| **目标用户** | 需要批量修改存档中 SteamID64 的游戏玩家 |
| **运行平台** | Windows 桌面（Win32 GUI） |
| **开发语言** | C++（C++11 及以上） |
| **GUI 框架** | Win32 API + Common Controls |
| **许可证** | 未声明 |

---

## 2. 功能需求

### 2.1 核心功能

| 编号 | 功能 | 描述 |
|------|------|------|
| F-01 | 文件选择 | 通过"浏览"按钮调用 Windows 标准文件打开对话框，筛选 `.sav` 存档文件 |
| F-02 | ID 查找 | 在文件内容中正则匹配所有 SteamID64 格式的 ID（`7656119` 开头、17 位数字），自动去重 |
| F-03 | ID 替换 | 将查找到的所有不同 ID 全部替换为用户指定的新 ID |
| F-04 | 备份创建 | 替换前自动复制原文件为 `.bak` 备份，防止数据丢失 |

### 2.2 辅助功能

| 编号 | 功能 | 描述 |
|------|------|------|
| F-05 | 操作日志 | 实时记录读取、查找、替换、备份等每一步操作的详细结果 |
| F-06 | 输入校验 | 新 ID 必须全为数字且为正整数，否则拒绝执行并提示 |
| F-07 | 文件校验 | 执行前检查文件是否存在，未选择文件或文件不存在时弹出提示 |

---

## 3. 技术架构

### 3.1 技术栈

| 层级 | 技术/组件 | 说明 |
|------|-----------|------|
| GUI 框架 | Win32 API | 原生 Windows 窗口、控件、消息循环 |
| 公共控件 | Common Controls (comctl32) | 字体、按钮样式增强 |
| 文件对话框 | Common Dialog (comdlg32) | 标准化文件选择对话框 |
| 正则引擎 | `<regex>` (C++11) | SteamID64 模式匹配与替换 |
| 字符串处理 | `<string>` + Win32 多字节转换 | GBK（代码页 936）与 UTF-16 互转 |
| 文件 I/O | `<fstream>` | 二进制方式读写存档文件 |
| Shell 辅助 | shlwapi | `PathFileExistsW` 文件存在性检查 |

### 3.2 库依赖

```cpp
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shlwapi.lib")
```

| 库 | 用途 |
|----|------|
| `comctl32.lib` | Common Controls 控件支持 |
| `comdlg32.lib` | 文件打开对话框（`GetOpenFileNameW`） |
| `shlwapi.lib` | Shell 轻量 API（`PathFileExistsW`） |

### 3.3 编码方案

- **外部文件编码**：GBK（代码页 936）。存档文件 `.sav` 使用 GBK 编码存储。
- **内部字符串**：Win32 API 层使用 `std::wstring`（UTF-16 LE），文件内容使用 `std::string`（GBK 字节流）。
- **转换桥**：`wstringToString()` / `stringToWstring()` 通过 `WideCharToMultiByte` / `MultiByteToWideChar` 以 936 代码页互转。
- **文件读写模式**：`std::ios::binary`，避免流层对 GBK 字节的隐式转换。

---

## 4. 界面设计

### 4.1 窗口规格

| 属性 | 值 |
|------|-----|
| 窗口大小 | 520 × 210 像素 |
| 窗口样式 | `WS_OVERLAPPED \| WS_CAPTION \| WS_SYSMENU \| WS_MINIMIZEBOX` |
| 初始位置 | 屏幕居中 |
| 窗口标题 | "剑星存档修改器" |
| 图标 | `IDI_ICON1`（icon.ico，含大图标与小图标 16×16） |
| 背景色 | RGB(240, 240, 240)（浅灰） |
| 字体 | Microsoft YaHei UI, 24pt Bold（标题）/ 16pt Normal（正文控件） |

### 4.2 控件清单

| 控件 | 类型 | ID | 位置 (x, y, w, h) | 说明 |
|------|------|----|--------------------|------|
| 标题 | STATIC | — | (0, 15, 500, 35) | 显示"剑星存档修改器"，居中 |
| 分隔线 | STATIC | — | (20, 55, 460, 2) | `SS_ETCHEDHORZ` 水平凹线 |
| 路径标签 | STATIC | — | (30, 75, 70, 25) | "存档文件:" |
| 路径编辑框 | EDIT | — | (105, 75, 300, 20) | 只读样式的路径显示，`ES_AUTOHSCROLL` |
| 浏览按钮 | BUTTON | 101 | (415, 75, 80, 20) | 打开文件选择对话框 |
| ID 标签 | STATIC | — | (30, 115, 70, 25) | "新 ID:" |
| ID 编辑框 | EDIT | — | (105, 115, 300, 20) | 输入新 ID，`ES_NUMBER` 仅允许数字 |
| 替换按钮 | BUTTON | 102 | (415, 115, 80, 20) | 执行查找与替换 |
| 日志框 | EDIT | — | (0, 0, 0, 0) | 隐藏控件，用于程序内部日志收集 |

### 4.3 样式说明

- **背景绘制**：`WM_ERASEBKGND` 中用 `hBgBrush` 填充 `RGB(240, 240, 240)`。
- **STATIC 控件**：`WM_CTLCOLORSTATIC` 设置文本色 `RGB(51, 51, 51)`，背景透明。
- **EDIT 控件**：`WM_CTLCOLOREDIT` 设置白底 `RGB(255, 255, 255)`。
- **最小化支持**：`WS_MINIMIZEBOX`，无最大化按钮、不可调整大小。

---

## 5. 模块设计

### 5.1 函数清单

| 函数 | 职责 | 入参 | 出参 |
|------|------|------|------|
| `WinMain` | 程序入口，注册窗口类，创建主窗口，启动消息循环 | `hInstance`, `hPrevInstance`, `lpCmdLine`, `nCmdShow` | `int` 退出码 |
| `WindowProc` | 窗口消息处理 | `hwnd`, `uMsg`, `wParam`, `lParam` | `LRESULT` |
| `ExecuteReplace` | 替换主流程：校验→读取→查找→替换→备份→写入 | 无（读全局控件） | 无 |
| `OpenFileDialog` | 调用系统文件选择对话框 | 无 | `std::wstring` 选中文件的路径 |
| `ReadFileGBK` | 以 GBK 编码二进制读取文件 | `const std::wstring &filePath` | `std::string` 文件内容 |
| `WriteFileGBK` | 以 GBK 编码二进制写入文件 | `const std::wstring &filePath`, `const std::string &content` | 无 |
| `FindIds` | 正则查找所有 SteamID64 并去重 | `const std::string &content` | `std::vector<std::string>` |
| `ReplaceIds` | 正则替换所有 SteamID64 | `const std::string &content`, `const std::string &newId` | `std::string` 替换后内容 |
| `CreateBackup` | 复制文件为 `.bak` | `const std::wstring &filePath` | 无 |
| `AppendLog` | 向隐藏日志框追加一行文本 | `const std::wstring &msg` | 无 |
| `wstringToString` | UTF-16 → GBK 转换 | `const std::wstring &wstr`, `UINT codePage` | `std::string` |
| `stringToWstring` | GBK → UTF-16 转换 | `const std::string &str`, `UINT codePage` | `std::wstring` |

### 5.2 调用关系

```
WinMain
  └─ RegisterClassExW
  └─ CreateWindowExW → WM_CREATE → WindowProc
  └─ ShowWindow / UpdateWindow
  └─ 消息循环
       ├─ WM_COMMAND (ID 101) → OpenFileDialog → SetWindowTextW
       ├─ WM_COMMAND (ID 102) → ExecuteReplace
       │    ├─ GetWindowTextW (路径)
       │    ├─ PathFileExistsW
       │    ├─ GetWindowTextW (新 ID)
       │    ├─ 输入校验（逐字符数字检查 + 非零检查）
       │    ├─ wstringToString
       │    ├─ ReadFileGBK
       │    ├─ FindIds
       │    │    ├─ std::regex 迭代匹配
       │    │    ├─ std::sort + std::unique 去重
       │    ├─ ReplaceIds
       │    │    └─ std::regex_replace
       │    ├─ CreateBackup
       │    │    └─ CopyFileW
       │    ├─ WriteFileGBK
       │    └─ AppendLog（多次）
       ├─ WM_CTLCOLORSTATIC → 设置文本/背景色
       ├─ WM_CTLCOLOREDIT   → 设置编辑框背景色
       ├─ WM_ERASEBKGND     → 填充窗口背景
       └─ WM_DESTROY        → 释放 GDI 资源 → PostQuitMessage
```

---

## 6. 数据流设计

```
┌──────────┐      ┌──────────────┐      ┌───────────────┐
│ 用户操作  │─────▶│  文件选择     │─────▶│  读取文件      │
│ 浏览/输入 │      │ OpenFileDialog│      │ ReadFileGBK   │
└──────────┘      └──────────────┘      └───────┬───────┘
                                                 │
                                    std::string (GBK 字节流)
                                                 │
                                                 ▼
                                        ┌───────────────┐
                                        │  查找 ID       │
                                        │  FindIds()     │
                                        └───────┬───────┘
                                                │
                                    std::vector<std::string>
                                    （去重后的 SteamID64 列表）
                                                │
                                                ▼
                                        ┌───────────────┐      ┌───────────────┐
                                        │  替换 ID       │      │  创建备份      │
                                        │  ReplaceIds()  │      │  CreateBackup()│
                                        └───────┬───────┘      └───────┬───────┘
                                                │                       │
                                    std::string              原始文件 → .bak
                                    （替换后的新内容）
                                                │
                                                ▼
                                        ┌───────────────┐
                                        │  写入文件      │
                                        │  WriteFileGBK  │
                                        └───────────────┘
                                                │
                                                ▼
                                        原始文件被更新
```

### 流程详解

1. **用户选择文件** → 调用 `GetOpenFileNameW`，筛选 `.sav` 扩展名，路径写入编辑框。
2. **用户输入新 ID** → 纯数字输入（`ES_NUMBER` 样式），点击"替换"按钮触发执行。
3. **前置校验**：
   - 路径非空 → 文件存在（`PathFileExistsW`）→ 新 ID 非空 → 全部为数字 → 非 "0"。
4. **读取** → `ReadFileGBK` 以二进制模式打开文件，完整读入 `std::string`。
5. **查找** → `FindIds` 用正则 `\b7656119\d{10}\b` 遍历匹配，去重后返回唯一 ID 列表。
6. **替换** → `ReplaceIds` 用 `std::regex_replace` 全局替换所有匹配的 17 位 ID 为新 ID。
7. **备份** → `CreateBackup` 调用 `CopyFileW` 复制原文件为 `<原路径>.bak`。
8. **写入** → `WriteFileGBK` 以二进制模式覆盖写入替换后的内容。
9. **日志输出** → 每一步通过 `AppendLog` 写入隐藏 EDIT 控件，记录大小、ID 列表、备份路径等。

---

## 7. 关键算法

### 7.1 SteamID64 正则匹配

```cpp
std::regex pattern(R"(\b7656119\d{10}\b)");
```

- `\b`：单词边界，防止匹配到更长的数字串中的子串。
- `7656119`：SteamID64 的固定前缀（7 位）。
- `\d{10}`：紧随其后的 10 位任意数字。
- 总计匹配 17 位十进制数字。

### 7.2 去重逻辑

```cpp
std::sort(ids.begin(), ids.end());
ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
```

- 先排序，再使用 `std::unique` 将重复元素移到末尾，`erase` 删除。
- 时间复杂度 O(n log n)，对于存档文件中有限的 ID 数量完全可接受。

### 7.3 替换逻辑

```cpp
return std::regex_replace(content, pattern, newId);
```

- 使用与查找相同的正则模式，一次性全局替换所有匹配项。
- 返回新字符串（原 `content` 不变），避免原地修改带来的风险。

---

## 8. 错误处理机制

| 错误场景 | 检测方式 | 处理方式 |
|----------|----------|----------|
| 未选择文件 | `g_filePath.empty()` | `MessageBoxW` 提示"请先选择文件" |
| 文件不存在 | `PathFileExistsW` 返回 FALSE | `MessageBoxW` 提示"文件不存在" |
| 未输入新 ID | `newIdW.empty()` | `MessageBoxW` 提示"请输入新的ID" |
| 新 ID 含非数字字符 | 逐字符检查 | `MessageBoxW` 提示"新ID必须是正整数" |
| 新 ID 为 "0" | 字符串比较 | `MessageBoxW` 提示"新ID必须是正整数" |
| 文件无法打开（读取） | `ifstream::is_open()` 返回 false | 抛出 `std::runtime_error("无法打开文件")`，被外层 catch 捕获 |
| 文件无法写入 | `ofstream::is_open()` 返回 false | 抛出 `std::runtime_error("无法写入文件")`，被外层 catch 捕获 |
| 备份创建失败 | `CopyFileW` 返回 FALSE | 抛出 `std::runtime_error("创建备份失败")`，被外层 catch 捕获 |
| 未找到 SteamID64 | `foundIds.empty()` | 日志提示"未找到"，`MessageBoxW` 告知用户 |

**异常处理结构**：`ExecuteReplace` 中所有可能失败的操作均包裹在 `try-catch (const std::exception &e)` 中，异常信息通过 `AppendLog` 写入日志并通过 `MessageBoxW` 弹窗告知用户。无论成功或异常，按钮状态最终恢复为可用。

**执行期间的 UI 保护**：点击"替换"后立即禁用浏览与替换按钮（`EnableWindow(FALSE)`），防止操作未完成时用户重复触发。

---

## 9. 编译与构建

### 9.1 编译环境

| 项目 | 要求 |
|------|------|
| 编译器 | MSVC（Visual Studio 2015 及以上） |
| C++ 标准 | C++11（使用 `<regex>`） |
| 目标平台 | Windows x86/x64 |
| 子系统 | Windows (`/SUBSYSTEM:WINDOWS`) |

### 9.2 链接库

```
comctl32.lib    —  Common Controls（InitCommonControls 隐式链接）
comdlg32.lib   —  文件对话框
shlwapi.lib    —  PathFileExistsW
```

### 9.3 资源文件

| 文件 | 说明 |
|------|------|
| `icon.ico` | 应用程序图标（含多尺寸），资源 ID `IDI_ICON1 = 101` |

### 9.4 编译命令（MSVC 命令行）

```cmd
rc /fo save_editor.res save_editor.rc
cl /EHsc /O2 /Fe:save_editor.exe save_editor.cpp save_editor.res ^
   /link comctl32.lib comdlg32.lib shlwapi.lib /SUBSYSTEM:WINDOWS
```

### 9.5 交付物

| 文件 | 大小 | 说明 |
|------|------|------|
| `Save Editor.exe` | ~3.97 MB | 已编译可执行文件 |
| `icon.ico` | ~293 KB | 应用程序图标 |
| `Save Editor.cpp` | ~12.9 KB | 完整源代码（单文件，481 行） |

> 注：项目为单文件 C++ 源码，无外部依赖库，分发时仅需 `save_editor.exe` 一个文件。
