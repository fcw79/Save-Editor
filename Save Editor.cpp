#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <string>
#include <regex>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <shlwapi.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shlwapi.lib")

#define IDI_ICON1 101

// 全局变量
HWND hMainWnd = NULL;
HWND hEditPath = NULL;
HWND hEditNewId = NULL;
HWND hEditLog = NULL;
HWND hBtnBrowse = NULL;
HWND hBtnExecute = NULL;
HWND hTitleText = NULL;
std::wstring g_filePath;
HFONT hTitleFont = NULL;
HFONT hNormalFont = NULL;
HBRUSH hBgBrush = NULL;

// GBK编码相关函数
std::string wstringToString(const std::wstring &wstr, UINT codePage = 936)
{
  if (wstr.empty())
    return "";
  int size = WideCharToMultiByte(codePage, 0, wstr.c_str(), -1, NULL, 0, NULL, NULL);
  std::string result(size - 1, 0);
  WideCharToMultiByte(codePage, 0, wstr.c_str(), -1, &result[0], size, NULL, NULL);
  return result;
}

std::wstring stringToWstring(const std::string &str, UINT codePage = 936)
{
  if (str.empty())
    return L"";
  int size = MultiByteToWideChar(codePage, 0, str.c_str(), -1, NULL, 0);
  std::wstring result(size - 1, 0);
  MultiByteToWideChar(codePage, 0, str.c_str(), -1, &result[0], size);
  return result;
}

// 日志功能
void AppendLog(const std::wstring &msg)
{
  int len = GetWindowTextLength(hEditLog);
  SendMessage(hEditLog, EM_SETSEL, len, len);
  SendMessage(hEditLog, EM_REPLACESEL, FALSE, (LPARAM)msg.c_str());
  SendMessage(hEditLog, EM_REPLACESEL, FALSE, (LPARAM)L"\r\n");
}

// 读取文件（使用GBK编码）
std::string ReadFileGBK(const std::wstring &filePath)
{
  std::string filePathStr = wstringToString(filePath);
  std::ifstream file(filePathStr, std::ios::binary);
  if (!file.is_open())
  {
    throw std::runtime_error("无法打开文件");
  }
  std::string content((std::istreambuf_iterator<char>(file)),
                      std::istreambuf_iterator<char>());
  file.close();
  return content;
}

// 写入文件（使用GBK编码）
void WriteFileGBK(const std::wstring &filePath, const std::string &content)
{
  std::string filePathStr = wstringToString(filePath);
  std::ofstream file(filePathStr, std::ios::binary);
  if (!file.is_open())
  {
    throw std::runtime_error("无法写入文件");
  }
  file << content;
  file.close();
}

// 查找所有SteamID64格式的ID
std::vector<std::string> FindIds(const std::string &content)
{
  std::vector<std::string> ids;
  std::regex pattern(R"(\b7656119\d{10}\b)");
  std::sregex_iterator it(content.begin(), content.end(), pattern);
  std::sregex_iterator end;

  while (it != end)
  {
    ids.push_back(it->str());
    ++it;
  }

  // 去重
  std::sort(ids.begin(), ids.end());
  ids.erase(std::unique(ids.begin(), ids.end()), ids.end());

  return ids;
}

// 替换所有匹配的SteamID64
std::string ReplaceIds(const std::string &content, const std::string &newId)
{
  std::regex pattern(R"(\b7656119\d{10}\b)");
  return std::regex_replace(content, pattern, newId);
}

// 创建备份文件
void CreateBackup(const std::wstring &filePath)
{
  std::wstring backupPath = filePath + L".bak";
  if (!CopyFileW(filePath.c_str(), backupPath.c_str(), FALSE))
  {
    throw std::runtime_error("创建备份失败");
  }
}

// 选择文件对话框
std::wstring OpenFileDialog()
{
  OPENFILENAMEW ofn;
  wchar_t szFile[MAX_PATH] = {0};

  ZeroMemory(&ofn, sizeof(ofn));
  ofn.lStructSize = sizeof(ofn);
  ofn.hwndOwner = hMainWnd;
  ofn.lpstrFile = szFile;
  ofn.nMaxFile = MAX_PATH;
  ofn.lpstrFilter = L"存档文件 (*.sav)\0*.sav\0所有文件 (*.*)\0*.*\0";
  ofn.nFilterIndex = 1;
  ofn.lpstrFileTitle = NULL;
  ofn.nMaxFileTitle = 0;
  ofn.lpstrInitialDir = NULL;
  ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

  if (GetOpenFileNameW(&ofn))
  {
    return std::wstring(szFile);
  }
  return L"";
}

// 执行替换操作
void ExecuteReplace()
{
  // 获取文件路径
  wchar_t path[MAX_PATH];
  GetWindowTextW(hEditPath, path, MAX_PATH);
  g_filePath = std::wstring(path);

  if (g_filePath.empty())
  {
    MessageBoxW(hMainWnd, L"请先选择文件！", L"提示", MB_OK);
    return;
  }

  if (!PathFileExistsW(g_filePath.c_str()))
  {
    MessageBoxW(hMainWnd, L"文件不存在！", L"错误", MB_OK);
    return;
  }

  // 获取新ID
  wchar_t newIdBuf[64];
  GetWindowTextW(hEditNewId, newIdBuf, 64);
  std::wstring newIdW(newIdBuf);

  if (newIdW.empty())
  {
    MessageBoxW(hMainWnd, L"请输入新的ID！", L"提示", MB_OK);
    return;
  }

  // 验证输入
  for (wchar_t c : newIdW)
  {
    if (c < '0' || c > '9')
    {
      MessageBoxW(hMainWnd, L"新ID必须是正整数！", L"错误", MB_OK);
      return;
    }
  }

  if (newIdW == L"0")
  {
    MessageBoxW(hMainWnd, L"新ID必须是正整数！", L"错误", MB_OK);
    return;
  }

  std::string newId = wstringToString(newIdW);

  // 禁用按钮
  EnableWindow(hBtnExecute, FALSE);
  EnableWindow(hBtnBrowse, FALSE);

  // 清空日志
  SetWindowTextW(hEditLog, L"");

  try
  {
    AppendLog(L"=== 剑星存档修改器 ===");
    AppendLog(L"");

    // 读取文件
    AppendLog(L"正在读取文件...");
    std::string content = ReadFileGBK(g_filePath);
    AppendLog(L"文件读取成功，大小: " + std::to_wstring(content.size()) + L" 字节");

    // 查找ID
    AppendLog(L"");
    AppendLog(L"正在查找SteamID64格式的ID...");
    std::vector<std::string> foundIds = FindIds(content);

    if (foundIds.empty())
    {
      AppendLog(L"未找到SteamID64格式的ID。");
      AppendLog(L"");
      AppendLog(L"=== 操作完成 ===");
      MessageBoxW(hMainWnd, L"未找到SteamID64格式的ID！", L"提示", MB_OK);
    }
    else
    {
      AppendLog(L"找到 " + std::to_wstring(foundIds.size()) + L" 个不同的ID:");
      for (const auto &id : foundIds)
      {
        AppendLog(L"  - " + stringToWstring(id));
      }
      AppendLog(L"这些ID都将被替换为: " + newIdW);

      // 替换ID
      AppendLog(L"");
      AppendLog(L"正在替换ID...");
      std::string newContent = ReplaceIds(content, newId);

      // 创建备份
      AppendLog(L"正在创建备份...");
      CreateBackup(g_filePath);
      AppendLog(L"已创建备份文件: " + g_filePath + L".bak");

      // 保存文件
      AppendLog(L"正在保存文件...");
      WriteFileGBK(g_filePath, newContent);

      AppendLog(L"");
      AppendLog(L"=== 操作完成 ===");
      AppendLog(L"所有SteamID64格式的ID已替换为: " + newIdW);
      AppendLog(L"原文件已更新，备份文件: " + g_filePath + L".bak");

      MessageBoxW(hMainWnd, L"替换成功！", L"完成", MB_OK);
    }
  }
  catch (const std::exception &e)
  {
    AppendLog(L"");
    AppendLog(L"错误: " + stringToWstring(e.what()));
    MessageBoxW(hMainWnd, stringToWstring(e.what()).c_str(), L"错误", MB_OK);
  }

  // 恢复按钮
  EnableWindow(hBtnExecute, TRUE);
  EnableWindow(hBtnBrowse, TRUE);
}

// 窗口过程
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
  switch (uMsg)
  {
  case WM_CREATE:
  {
    // 创建字体
    hTitleFont = CreateFontW(24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
    hNormalFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");

    // 背景画刷
    hBgBrush = CreateSolidBrush(RGB(240, 240, 240));

    // 标题
    hTitleText = CreateWindowW(L"STATIC", L"剑星存档修改器",
                               WS_VISIBLE | WS_CHILD | SS_CENTER,
                               0, 15, 500, 35,
                               hwnd, NULL, NULL, NULL);
    SendMessage(hTitleText, WM_SETFONT, (WPARAM)hTitleFont, TRUE);

    // 分隔线
    HWND hLine = CreateWindowW(L"STATIC", L"",
                               WS_VISIBLE | WS_CHILD | SS_ETCHEDHORZ,
                               20, 55, 460, 2,
                               hwnd, NULL, NULL, NULL);

    // 文件路径标签
    HWND hLabelPath = CreateWindowW(L"STATIC", L"存档文件:",
                                    WS_VISIBLE | WS_CHILD,
                                    30, 75, 70, 25,
                                    hwnd, NULL, NULL, NULL);
    SendMessage(hLabelPath, WM_SETFONT, (WPARAM)hNormalFont, TRUE);

    // 文件路径编辑框
    hEditPath = CreateWindowW(L"EDIT", L"",
                              WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL,
                              105, 75, 300, 20,
                              hwnd, NULL, NULL, NULL);
    SendMessage(hEditPath, WM_SETFONT, (WPARAM)hNormalFont, TRUE);

    // 浏览按钮
    hBtnBrowse = CreateWindowW(L"BUTTON", L"浏览",
                               WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                               415, 75, 80, 20,
                               hwnd, (HMENU)101, NULL, NULL);
    SendMessage(hBtnBrowse, WM_SETFONT, (WPARAM)hNormalFont, TRUE);

    // 新ID标签
    HWND hLabelId = CreateWindowW(L"STATIC", L"新 ID:",
                                  WS_VISIBLE | WS_CHILD,
                                  30, 115, 70, 25,
                                  hwnd, NULL, NULL, NULL);
    SendMessage(hLabelId, WM_SETFONT, (WPARAM)hNormalFont, TRUE);

    // 新ID编辑框
    hEditNewId = CreateWindowW(L"EDIT", L"",
                               WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL | ES_NUMBER,
                               105, 115, 300, 20,
                               hwnd, NULL, NULL, NULL);
    SendMessage(hEditNewId, WM_SETFONT, (WPARAM)hNormalFont, TRUE);

    // 执行按钮
    hBtnExecute = CreateWindowW(L"BUTTON", L"替换",
                                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                                415, 115, 80, 20,
                                hwnd, (HMENU)102, NULL, NULL);
    SendMessage(hBtnExecute, WM_SETFONT, (WPARAM)hNormalFont, TRUE);

    // 创建隐藏的日志框用于后台日志
    hEditLog = CreateWindowW(L"EDIT", L"",
                             WS_CHILD | ES_MULTILINE | ES_READONLY,
                             0, 0, 0, 0,
                             hwnd, NULL, NULL, NULL);

    return 0;
  }

  case WM_COMMAND:
  {
    if (LOWORD(wParam) == 101)
    { // 浏览按钮
      std::wstring path = OpenFileDialog();
      if (!path.empty())
      {
        SetWindowTextW(hEditPath, path.c_str());
      }
      return 0;
    }
    if (LOWORD(wParam) == 102)
    { // 执行按钮
      ExecuteReplace();
      return 0;
    }
    break;
  }

  case WM_CTLCOLORSTATIC:
  {
    HDC hdcStatic = (HDC)wParam;
    SetTextColor(hdcStatic, RGB(51, 51, 51));
    SetBkMode(hdcStatic, TRANSPARENT);
    return (LRESULT)hBgBrush;
  }

  case WM_CTLCOLOREDIT:
  {
    HDC hdcEdit = (HDC)wParam;
    SetBkColor(hdcEdit, RGB(255, 255, 255));
    return (LRESULT)GetStockObject(WHITE_BRUSH);
  }

  case WM_ERASEBKGND:
  {
    HDC hdc = (HDC)wParam;
    RECT rect;
    GetClientRect(hwnd, &rect);
    FillRect(hdc, &rect, hBgBrush);
    return 1;
  }

  case WM_CLOSE:
  {
    DestroyWindow(hwnd);
    return 0;
  }

  case WM_DESTROY:
  {
    if (hTitleFont)
      DeleteObject(hTitleFont);
    if (hNormalFont)
      DeleteObject(hNormalFont);
    if (hBgBrush)
      DeleteObject(hBgBrush);
    PostQuitMessage(0);
    return 0;
  }

  default:
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
  }
  return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

// WinMain入口
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
  // 注册窗口类
  const wchar_t CLASS_NAME[] = L"SaveEditorWindowClass";

  WNDCLASSEXW wc = {};
  wc.cbSize = sizeof(WNDCLASSEXW);
  wc.lpfnWndProc = WindowProc;
  wc.hInstance = hInstance;
  wc.lpszClassName = CLASS_NAME;
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_ICON1));
  wc.hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_ICON1), IMAGE_ICON, 16, 16, 0);

  RegisterClassExW(&wc);

  // 创建窗口
  int windowWidth = 520;
  int windowHeight = 210;

  // 获取屏幕尺寸
  int screenWidth = GetSystemMetrics(SM_CXSCREEN);
  int screenHeight = GetSystemMetrics(SM_CYSCREEN);

  // 计算居中位置
  int x = (screenWidth - windowWidth) / 2;
  int y = (screenHeight - windowHeight) / 2;

  hMainWnd = CreateWindowExW(
      0,
      CLASS_NAME,
      L"剑星存档修改器",
      WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
      x, y, windowWidth, windowHeight,
      NULL,
      NULL,
      hInstance,
      NULL);

  if (hMainWnd == NULL)
  {
    return 0;
  }

  ShowWindow(hMainWnd, nCmdShow);
  UpdateWindow(hMainWnd);

  // 消息循环
  MSG msg = {};
  while (GetMessage(&msg, NULL, 0, 0))
  {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }

  return 0;
}
