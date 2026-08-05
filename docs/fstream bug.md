Agent Prompt：为 MSVC STL 的 fstream 模块 bug 撰写 issue 报告

# 任务
把以下调试证据整理成一份高质量的 MSVC STL bug report（提交到 https://github.com/microsoft/STL/issues），
并提供一个最小复现工程（单一 .cpp + 编译命令）用于附在 issue 里。

# Bug 概要
C++20 模块（export module + import std）+ /ZW:nostdlib 环境下，std::ifstream 打开文件
"成功"（is_open()==true, good()==true），但任何读取操作（istreambuf_iterator 构造、
operator<<(streambuf*)、rdbuf() 流式读）立即崩溃：0xC0000409 (FAST_FAIL_INVALID_ARG)，
ucrt 报 EBADF。同一文件用 C API（fopen/fread）完全正常。
证据表明 _Fiopen 返回的 FILE 未占用有效 fd（打开后 _open 同文件仍拿到 fd 3）。

# 环境
- Windows 11 Home (10.0.26200)，x64
- Visual Studio Build Tools 2026（预览，VS 18），MSVC 14.52.36520（/std:c
- C++20 模块：export module + import std（标准库模块）
- /ZW:nostdlib（C++/WinRT 无标准库模式）—— 注意此标志是否可复现需在最小案例中验证
- 构建：Debug，动态 CRT（/MDd，链接 ucrtbased.dll 10.0.26100.8249）
- CMake + MSBuild（Ninja 也试过，行为一致）

# 症状（按时间线）
1. std::ifstream file("../../assets.manifest") 打开成功：
   is_open=1, good=1, fail=0（文件存在，路径正确）
2. std::string content((std::istreambuf_iterator<char>(file)), {}); —— 崩
   等价地 std::stringstream buffer; buffer << file.rdbuf(); —— 崩溃
   等价地 std::ifstream + operator<<(streambuf*) —— 崩溃
   （已排除 stringstream 构造参数、if(file) 检查差异，均为噪音）
3. 崩溃码：0xC0000409，Subcode 0x5 FAST_FAIL_INVALID_ARG
4. 崩溃栈（cdb，全部符号已验证）：
   ucrtbase!invoke_watson
   ucrtbase!invalid_parameter → invalid_parameter_noinfo
   ucrtbase!_read（EBADF 校验失败路径）
   ucrtbase!common_refill_and_read_nolock<char>
   ucrtbase!fgetc
只加载一份 ucrtbased.dll（版本匹配 SDK）
- 已排除：msvcp140d.dll 版本不匹配（System32 14.51 与 app-local 14.52 都试过，同样崩溃）、
  stringstream 初始化方式、if(file) 检查、内存/堆破坏（无其他迹象）、双 CRT 实例

# 已报相关 issue 的线索（可选，供引用）
本机此前还遇到过 STL 的 C2079 编译错误（"C2079 bug 减法测试"），同编译器版本。
若 microsoft/STL 已有 fstream + import std 的 open/read 崩溃 issue，请引用。

# 输出要求
1. Issue 草稿（英文，按 microsoft/STL 模板：标题 / 环境 / 复现步骤 / 最小复现 / 期望 vs 实际 / 备注）
2. 最小复现工程：单一 main.cpp（模块 + 非模块两种形态都给出）+ 编译命令
   （cl.exe 命令行 + CMake 可选），含 fopen 对照代码
3. 一份中文摘要（一页内）供你（用户）自己存档/转发