# 主板功能对齐记录

本记录用于说明上位机与 `SJTC-SM-Main_V3.3-P` 主板程序的当前对齐状态。

## 已按主板修正

- PIO 手动高低电平已按主板 `HandleTeachCommand()` 修正：`0x02/0x04/0x06/0x08/0x0A/0x0C` 为 TRUE，`0x01/0x03/0x05/0x07/0x09/0x0B` 为 FALSE。
- 基础参数写入统一改为 `0x98 + 参数ID`，不再用旧的 `0x83` 写 BaseHeight 和 DoorAngle。
- 电机运动调参已按主板 `ParameterSetHandle()` 支持项补齐，包括平台、水平、垂直三组速度/加减速/堵转等参数。
- Mapping 页只保留主板当前支持的 `0x32 Do Mapping` 和 `0x83 Get Mapping Result`。
- Purge 相关保留参数设置、FC=0/1/2/3 读取、Purge 开关、称重去皮/置零/校准控制。
- 称重点位示教保留 `0x22`，并保留后续 T1 页面读取逻辑用于回填称重 H/V 点位。

## 已隐藏或断开连接

以下入口在当前主板 `HandleTeachCommand()` 中没有对应分支，界面已隐藏并断开连接，避免误触发无效命令：

- 手动页：旋转+、旋转-、末端平移、单独 Load Cycle、单独 Unload Cycle、仅上料、仅下料、Mapping Enable。
- Mapping 页：Mapping Enable。
- SP 示教页：SP-B2、SP-C1、SP-C2、SP-K1、SP-K2、SP-N1~SP-N5、手臂上旋转示教、手臂下旋转示教。

## 保留但不暴露的旧协议函数

协议层和服务层仍保留部分旧函数声明和实现，主要为了降低编译影响和后续恢复成本。只要 UI 不再连接这些信号，就不会主动发送这些旧命令。

如主板后续恢复对应 `cmdCode` 分支，可以再把 UI 按钮显示出来，并恢复 `main_window.cpp` 的连接。
