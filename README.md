# STM32F429 手势识别系统

## 项目简介

基于 STM32F429ZGT6、MPU6050 和 PySide6 的七类手势识别课程设计。

识别类别：

```text
up / down / left / right / forward / backward / idle
```

## 登录账号

```text
admin
123456
```

## 目录

```text
Core/ App/ Protocol/ Driver/ Algorithm/ Bsp/   固件
host/                                          上位机源码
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

如需重建整个开发环境，只需在 `.venv` 中安装 `requirements.txt`。正式发布
EXE 的外部 GPU 模式不依赖项目开发环境，而是按发布说明查找本机外部 GPU Python。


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

详细规则见 `AGENTS.md`
