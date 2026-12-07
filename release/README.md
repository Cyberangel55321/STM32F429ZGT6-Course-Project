# STM32 手势识别系统发布包

当前状态：正式单文件演示 EXE、固件、板端推理和外部电脑 GPU 推理均已通过最终验收。

## 发布文件

| 文件 | 大小 | 说明 |
|---|---:|---|
| `STM32Gesture.exe` | 63,586,677 B | 单文件正式演示程序 |
| `requirements-gpu-runtime.txt` | 93 B | 外部 GPU Python 依赖 |
| `GPU环境使用说明.txt` | 1,212 B | 外部环境安装和显卡选择说明 |

`STM32Gesture.exe` SHA-256：

```text
19067BB85EE2F6C2EFED424BC6DD298DFC489B98627A44006212AF8990F37941
```

EXE、任务栏和窗口标题栏使用 `Icon/STM32Gesture.ico` 多尺寸图标；主界面
内容区不再重复显示第二个图标。

## 板端模式

- 不需要 Python、PyTorch 或 CUDA；
- 登录凭据：采用私密交付，不在仓库文档中保存明文；
- STM32 通过 USART1 输出 `AI,...` 结果；
- 串口参数：115200 8N1、无流控；
- 每次 START、BIN_START、AI_START 都会重新初始化 MPU6050。

## 电脑 GPU 模式

EXE 不包含 Torch/CUDA。需要按照 `GPU环境使用说明.txt` 在本机准备外部
Python 环境，然后安装：

```powershell
python.exe -m pip install -r requirements-gpu-runtime.txt
```

程序会自动枚举 CUDA 显卡，默认选择空闲显存最多的设备。也可设置
`STM32_GPU_DEVICE=0`、`1` 等编号强制指定。

## 最终验收状态

- 通过：无 Python PATH 启动、登录页进入和归档资源检查；
- 通过：GPU Worker、`.pt` 模型和多尺寸图标已进入 EXE；
- 通过：Torch/CUDA/Anaconda ICU 未进入 EXE；
- 通过：重复启动时 MPU6050 会重新初始化，不再持续输出全 0；
- 通过：COM22 板端七类手势识别；
- 通过：外部电脑 GPU 七类手势识别；
- 通过：停止、关闭程序后无残留进程。