# AI 使用记录

## 本次作业的实际请求

### 上下文与授权

2026 年 12 月 8 日，使用 Codex 会话协助完成 P04。此前用户提供了接手执行文档。本轮同时提供教师的 Word、PDF 任务书以及教材 PDF。接手文档中的流程说明用于参考，用户在本轮消息中授权开始实现。

### 用户实际输入

> 这是我C++期末作业 要求ai完成 帮我完美完成 不只是基础内容更要把加分项做到很好 那本C++语言程序设计是教材 你最好多用教材的内容做 同时要做得很好 我选的是那个宠物养成系统 现在开始做

用户另要求区分附件内的指令与本人提出的任务。这里保留已实际出现的任务提示词。

### 界面迭代

> 做的精美一点

根据这一要求，迭代了猫狗房间的光影和装饰、专属道具区域、模式选择提示和恢复状态文案，并重新采集成品截图。

> 可以做的更漂亮一点

最终版使用内置图像生成工具为栗栗与小麦生成原创房间插画，用 Qt 资源打包两幅插画。窗口增加护理图标、统计卡和专属道具解锁进度。

### 提交材料定稿

> 你帮我改吧 告诉我怎么改 要什么信息 我发给你 然后继续优化这个作业 越完美越好

按用户提供的信息填写报告及提交目录，个人心得围绕已经实现的动态绑定、历史统计和存档。工程进一步加入了小窗口布局检查与损坏存档的备份完整性检查。

### 护理动作迭代

> 可以增加一点动作的效果 在投喂那些动作那里

> 可以让宠物也对应做点动作

在三种互动中分别绘制食盆与粮粒、海绵与气泡、弹跳小球，并让两只宠物做相应动作。动作由 Qt 计时器触发。测试检查动作过程中宠物画面变化，并保存两只宠物联动的实际效果。

> 你再优化这个动作 太少了这些动作 单调 最好能效果好一点

扩充为有准备、主要动作和收尾的关键帧序列。猫与狗使用不同的进食和追玩轨道，五种有限物品增加专用动画，重复玩耍可观察另一侧的玩具路径。动作测试覆盖品类差异、阶段间的画面变化以及播完后回到静止姿态。

> 这个抖动太不自然了吧

> 你自己调整

改为局部小幅运动和连续速度插值。进食的重复运动集中在嘴部，洗澡的动作改为缓慢侧身和回正，玩耍保留短距离的伸爪与轻跃。成品测试也会逐帧比较房间边缘的背景像素。

## AI 产生的设计与验证

### 采纳的实现

选择 C++17、Qt Widgets 与 CMake。按教材的类封装、公有继承、纯虚函数和动态绑定组织猫狗模型。将题面的四项附加功能串入养成流程，并生成测试、运行截图、使用说明和 Word 报告。

### 实现取舍

使用编译进程序的插画与 QPainter 动画。增加隔离的演示存档，普通进度从初始状态自然推进。用版本化 JSON 存储总经验并在读取后计算等级，避免为同一事实维护两个字段。

### 验证记录

构建、模型检查、控件交互和真实计时结果见 [验收记录](verification.md)。

## 内置图像生成工具

### 栗栗房间

素材文件 `assets/chestnut-room.png`。

> Use case: illustration-story. Create a single wide landscape game scene illustration for a polished cozy virtual pet desktop application. Full bleed 2:1 wide composition, no UI or lettering. Subject: an irresistibly sweet, young orange tabby cat with a cream muzzle and chest, clear dark expressive eyes and a moss-green fabric collar with a small brass star charm, sitting upright in the exact center, full body visible from ears to feet, gently looking at viewer. Face around the upper middle of frame. It sits on a rounded oat-colored handwoven rug, with a small terracotta ball of yarn at lower left. Cozy designer reading nook and pet room: oversized arched wood window to left with a hazy green garden, soft beams of late afternoon light, books and small botanical print on oak shelving to right, eucalyptus plant, warm plastered walls. Soft high-end storybook gouache with delicate visible dry-paper grain, warm painted materials, beautiful controlled edges, layered lighting, dimensional yet illustrated, elegant restrained palette of apricot, oat, walnut and sage. Charming collectible game art, neither flat clipart nor realistic photograph. Edge-to-edge room, no frame, no watermark, no people, no other animals, no letters or numbers. Do not crop the ears or paws. Allow 10% breathing room above head and below paws.

### 小麦房间

素材文件 `assets/wheat-room.png`。

> Use case: illustration-story. Create a single wide landscape game scene illustration for a polished cozy virtual pet desktop application. Full bleed 2:1 wide composition, no UI or lettering. Subject: an irresistibly sweet tan and cream puppy with soft brown floppy ears, a warm cocoa patch around one eye, clear dark expressive eyes and a muted blue fabric collar with a small brass star charm, sitting upright in the exact center, full body visible from ears to feet, gently looking at viewer. Face around the upper middle of frame. It sits on a rounded oat-colored handwoven rug, with a small honey-yellow fabric bone toy at lower left. Cozy designer reading nook and pet room: oversized arched wood window to left with a hazy green garden, gentle afternoon sun, books and small botanical print on oak shelves to right, terracotta planter, warm ivory and sage plastered walls. Soft high-end storybook gouache with delicate visible dry-paper grain, warm painted materials, beautiful controlled edges, layered lighting, dimensional yet illustrated, elegant restrained palette of dusty sage, ivory, walnut and warm tan. Charming collectible game art, neither flat clipart nor realistic photograph. Edge-to-edge room, no frame, no watermark, no people, no other animals, no letters or numbers. Do not crop the ears or paws. Allow 10% breathing room above head and below paws.
