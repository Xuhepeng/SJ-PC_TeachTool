# PcTeachToolQt

这是一个基于 Qt Widgets 和 `QSerialPort` 的 TeachMachine 上位机调试软件原型，用来逐步替代现有示教器的调试、状态查看和手动控制功能。

当前工程已经整理成可直接在 Qt Creator 中打开的 CMake 项目。

## 适用环境

- Qt Creator
- Qt 6.2+，推荐 Qt 6.5/6.8
- 也兼容 Qt 5 的基础打开方式，但主要按 Qt 6 结构整理
- CMake 3.21+
- Windows 下可用的 C++ 编译器
  - MinGW
  - MSVC

## 在 Qt Creator 中打开

1. 打开 Qt Creator。
2. 选择 `File -> Open File or Project...`。
3. 选择本目录下的 [CMakeLists.txt](d:\SJWORK\common\TeachMachine 0702\pc_teach_tool_qt\CMakeLists.txt)。
4. 在 Kit 选择页面勾选一个可用的 Desktop Kit。
   - 例如 `Desktop Qt 6.x MinGW 64-bit`
   - 或 `Desktop Qt 6.x MSVC 64-bit`
5. 确认构建目录，建议使用 Qt Creator 默认生成的独立 build 目录。
6. 点击 `Configure Project`。
7. 配置完成后直接 `Build` / `Run` 即可。

## 命令行构建

如果本机装好了 Qt 和 CMake，也可以直接命令行构建：

```powershell
cmake -S . -B build
cmake --build build
```

## 当前功能

- RS232 串口连接与断开
- TeachMachine 协议帧封装与解析
- 设备状态轮询
- 协议日志显示
- 调试字符串显示
- 全局错误码显示
- 手动控制页面
  - Robot motion
  - Plate control
  - Laser output
  - Arm / end / gripper
  - Interlock / process
- 参数写入页面

## 当前项目结构

```text
pc_teach_tool_qt/
├─ CMakeLists.txt
├─ README.md
└─ src/
   ├─ main.cpp
   ├─ models/
   ├─ protocol/
   ├─ serial/
   ├─ services/
   └─ ui/
      └─ pages/
```

目录职责如下：

- `models/`：设备状态模型
- `protocol/`：协议帧编解码、命令封装
- `serial/`：串口通信管理
- `services/`：面向设备的业务服务层
- `ui/`：主窗口与页面

## 已对照的设备协议点

已根据原示教器工程中的嵌入式代码整理了以下内容：

- 帧头 `0x7E`
- 长度字段
- 序列号 / 命令号
- 负载区
- 校验和
- 帧尾 `0x25`

已接入的典型命令包括：

- 状态请求 `0x2E`
- 调试字符串请求 `0x84`
- 全局错误请求 `0x94`
- 急停 `0xFF`
- Robot 基础运动命令
- Plate / Laser / Gripper / Interlock / Mapping 相关命令

## 当前限制

- 本工程在当前整理环境中未实际编译通过，因为本机没有可用的 `cmake` / `qmake` / Qt Kit。
- 代码结构和命令值已经按现有源码做了静态整理，但接入真实设备前仍建议先在 Qt Creator 中完成一次编译和串口联调。
- 个别动作名称目前按功能语义命名，实际物理方向建议用设备再做一次确认。

## 下一步建议

- 继续补全 `0x82` 状态帧后半段的数值字段解析
- 增加 PIO / Interlock 专页
- 增加参数读取与配置文件保存
- 增加串口收发抓包导出
- 增加联机保护和危险动作二次确认
