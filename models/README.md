# 模型产物说明

```text
gesture_model.pt                 state_dict、类别标签、归一化参数
training_report.json             训练/验证/测试指标、混淆矩阵
training_history.json            每轮 loss、accuracy、学习率
training_history.png             训练曲线
validation_confusion_matrix.png  验证集混淆矩阵
```

训练：

- NVIDIA GeForce RTX 4060 Laptop GPU；
- PyTorch 2.2.2+cu121；
- CUDA 12.1、`cuda:0`。

模型输入：

```text
(6, 200)
accel_x/y/z + gyro_x/y/z
```

实时推理要求：

1. 三轴加速度减去窗口自身均值；
2. 使用模型文件中的训练集均值/标准差归一化；
3. 变化为 `(1, 6, 200)`；
4. 在 GPU 推理。

当前独立测试准确率：95.71%。

