# STM32F429 手势识别系统

## 项目简介

基于 STM32F429ZGT6、MPU6050 和 PySide6 的七类手势识别课程设计。

识别类别：

```text
up / down / left / right / forward / backward / idle
```

当前流程：

```text
MPU6050 六轴 100 Hz
-> 串口二进制帧
-> PySide6 采集与连续录制
-> 数据集验证与划分
-> RTX 4060 PyTorch GPU 训练
-> 电脑端实时推理
-> STM32 板端量化推理
-> 单文件 EXE 与报告
```

## 当前进度

已完成：

- STM32 时钟、I2C1、USART1 和二进制协议；
- PySide6 串口控制；
- 上/下/左/右/前/后/idle 连续录制；
- `session02` 七类各 50 次；
- `session03` 七类各 10 次；
- 数据集划分和质量报告；
- PyTorch CUDA GPU 训练；
- 独立测试准确率 95.71%，宏平均 F1 95.62%。

尚未完成：

- 电脑端实时滑窗推理；
- 板端模型转换、量化和部署；
- 正式 PySide6 识别界面；
- PyInstaller EXE；
- 课程报告与最终演示。

## 目录

```text
Core/ App/ Protocol/ Driver/ Algorithm/ Bsp/   固件
host/                                           上位机源码
data/gestures/                                 原始手势数据
data/processed/                                数据集报告
models/                                        模型和训练结果
doc/datasheet/                                 数据手册
doc/reference/                                 项目文档
```

详细规范见 `doc/reference/项目目录与数据规范.md`。

## 环境

- `.venv`：PySide6 Essentials + pyserial；
- `.python-runtime`：上位机 Python 运行时；
- `.venv-torch`：PyTorch CUDA 2.2.2+cu121 训练与推理环境。

训练必须使用 RTX 4060 的 `cuda:0`，禁止 CPU 回退。

## 常用命令

启动上位机：

```powershell
.\run.bat
```

构建数据集报告：

```powershell
.\.venv\Scripts\python.exe -m host.training.dataset
```

GPU 训练：

```powershell
.\.venv-torch\Scripts\python.exe -m host.training.model
```

上位机测试：

```powershell
.\.venv\Scripts\python.exe -m unittest discover -s host/tests -v
```

GPU 训练测试：

```powershell
.\.venv-torch\Scripts\python.exe -m unittest host.tests.test_training -v
```

## 协作规则

详细规则见 `AGENTS.md`，当前状态见 `doc/reference/项目交接.md`。
