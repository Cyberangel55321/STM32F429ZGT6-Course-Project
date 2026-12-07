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
-> STM32 板端 C 推理
-> 单文件 EXE 与报告
```

## 当前项目状态

项目已完成并通过用户实物验收。

已确认：

- STM32 板端七类手势识别正常；
- 电脑端外部 GPU 七类手势识别正常；
- 重复启动数据流后 MPU6050 不再输出全 0；
- 登录、串口连接、启动、停止、退出均正常；
- 正式演示 EXE、登录页、任务栏和窗口图标正常；
- 固件源码、模型、训练报告、课程文档和最终 EXE 均已保留。

最终清理已删除 `.venv-torch`、打包工作区、Keil 生成目标文件、Python
缓存、重复说明文件和废弃批处理脚本。保留 `.venv`、`.python-runtime`、
`run.bat` 和 `run_inference_gui.bat`，便于后续源码运行或新增需求。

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

- `.venv`：统一开发环境，包含 PySide6、qfluentwidgets、PyQtGraph、pyserial、PyInstaller、PyTorch CUDA 和训练依赖；
- `.python-runtime`：上位机 Python 运行时；
- `.venv-torch`：已废弃，不再使用；所有开发依赖统一安装到 `.venv`。

如需重建整个开发环境，只需在 `.venv` 中安装 `requirements.txt`。正式发布
EXE 的外部 GPU 模式不依赖项目开发环境，而是按发布说明查找本机外部 GPU Python。

## 常用命令

启动上位机：

```powershell
.\run.bat
```

启动正式板端推理演示：

```powershell
.\run_inference_gui.bat
```

当前 `run_inference_gui.bat` 默认进入板端模式；选择电脑 GPU 时由外部 Python 启动 Torch，不在主进程加载 Torch。

构建正式演示 EXE：

```powershell
$env:PATH="$env:SystemRoot\System32;$env:SystemRoot"
$env:PYTHONNOUSERSITE="1"
.\.venv\Scripts\pyinstaller.exe --noconfirm --clean packaging\STM32GestureDemo.spec --distpath build\packaging-final\dist --workpath build\packaging-final\work
```

构建数据集报告：

```powershell
.\.venv\Scripts\python.exe -m host.training.dataset
```

GPU 训练：

```powershell
.\.venv\Scripts\python.exe -m host.training.model
```

上位机测试：

```powershell
.\.venv\Scripts\python.exe -m unittest discover -s host/tests -v
```

GPU 训练测试：

```powershell
.\.venv\Scripts\python.exe -m unittest host.tests.test_training -v
```

板端部署说明：

```text
doc/reference/板端推理部署与验证.md
```

## 协作规则

详细规则见 `AGENTS.md`，当前状态见 `doc/reference/项目交接.md`。
