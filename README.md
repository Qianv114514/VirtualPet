# 爪印小屋 · P04 宠物养成模拟系统

使用 C++17 和 Qt 6 Widgets 开发的 Windows 桌面程序。橘猫栗栗擅长通过清洁护理成长，小狗小麦则在玩耍中获得更多经验。两只宠物各自拥有库存、统计和养成日志。

## 运行

- **演示包**：解压后双击 `PetGarden.exe`。与它同目录的 DLL 和 `platforms` 子目录需要保留。
- **临时演示**：双击演示包里的 `RunDemo.cmd`。栗栗会从 2 级、80 经验、78 饥饿开始，便于现场验证恢复规则和专属解锁。退出会清空本次演示进度。
- **从源码构建**：使用 x64 MSVC、CMake 3.21+、与编译器匹配的 Qt 6.5+（Core、Widgets、Test）。本工程使用 Qt 6.8.3 和 Visual Studio Community 2026 的 MSVC x64 工具链验收。

在工程根目录执行以下 PowerShell 命令。把 Qt 路径改为本机 MSVC Kit 路径。已通过其他方式设置 Qt 路径时可以省略 `-DCMAKE_PREFIX_PATH`。

```powershell
$Qt = "$env:LOCALAPPDATA/P04QtToolchain/6.8.3/msvc2022_64"
cmake -S . -B build -A x64 "-DCMAKE_PREFIX_PATH=$Qt"
cmake --build build --config Release --parallel
$env:PATH = "$Qt/bin;$env:PATH"
ctest --test-dir build -C Release --output-on-failure
& ./build/Release/PetGarden.exe
```

Visual Studio 也可以直接打开此工程目录，选择 x64 配置并指定 Qt Kit。仅构建程序时可给 CMake 加 `-DBUILD_TESTING=OFF`。

## 现场演示

1. 普通模式打开小屋。选栗栗，喂食、洗澡和玩耍，留意属性、经验、状态和动画。切小麦执行玩耍，观察它的活力和额外经验。
2. 切到精细养成，等倒计时归零。切回另一只宠物，观察它在后台也推进了一步。
3. 用临时演示打开物品柜，使用鲜食拼盘。栗栗升至 3 级，饥饿降至 50，但仍显示恢复中。再喂一次日常粮，状态恢复平稳。使用已解锁的猫薄荷软垫，对照道具实际收益。
4. 打开养成日志，查看近期交互与右侧累计统计。普通模式中退出再启动，核对两只宠物的数据、当前选择和难度。

课堂展示时，先指出课设用了两只宠物和同一套护理入口。若老师问教材中的多态体现在哪，可以打开 `src/CareModel.cpp` 中的 `Pet::interact`，顺着 `addGrowthBonus` 找到猫和狗的派生实现。若问持久化，可以打开 `src/SaveStore.cpp` 中的 `save` 和 `load`，说明保存的是总经验，等级与当前经验由总经验计算。

## 存档与目录

Windows 普通存档位于 `%LOCALAPPDATA%\PetGarden\garden.json`，可将鼠标悬停在窗口底部保存提示上查看实际路径。启动参数 `--data-dir <目录>` 可另开一套持久化进度。普通模式关闭后停止衰减。旧档损坏时会先保留带时间戳的备份。

- `src/` 包含养成模型、存档、窗口和程序入口。
- `assets/` 包含固定房间背景、每只宠物的四幅透明角色帧及 Qt 资源配置。
- `tests/` 包含模型及存档测试和 Qt Widgets 实际控件测试。
- `docs/` 包含评分映射、实际提示词、类说明及验收证据。

## 动画实现

房间、透明角色和道具分图层绘制。角色用脚底作为共同锚点，在等待、进食、放松和伸爪四个姿态之间切换。参考了 VPet 的 PNG 帧播放方式和 Godot 的精灵帧示例。本项目的图像和 Qt 绘制代码为项目自制。 [VPet PNGAnimation](https://github.com/LorisYounger/VPet/blob/main/VPet-Simulator.Core/Graph/PNGAnimation.cs) · [Godot 2D sprite animation](https://github.com/godotengine/godot-docs/blob/master/tutorials/2d/2d_sprite_animation.rst)
