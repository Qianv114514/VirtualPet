# P04 验收记录

## 构建与测试

### Windows x64 Release

- MSVC 19.51、Qt 6.8.3、CMake 4.4.2。Release 构建成功。
- CTest 通过 `model_checks` 与 `window_checks`，共 2 套。窗口测试运行真实计时周期，并使用按钮和键盘操作 Qt 控件。
- 模型测试覆盖三项状态边界、猫狗成长差异、两种模式、连续护理、等级与余量、库存补货与耗尽、平均分和本地读写。
- 窗口缩至 680×620 后，日常护理排在宠物房间下方，所有面板可纵向查看。扩大窗口后恢复双栏，刚才的养成进度保留。
- 两只宠物的三种基础反应都由窗口测试采样。测试比对动作开始与中段的面部画面，验证远离宠物的背景画面在过程中保持一致，并比较同类物品特效和重复玩耍的路径。
- 基础护理分别通过按钮和空格触发，属性更新与鼠标操作一致。键盘焦点以圆角描边显示。 [护理按钮](screenshots/16-care-keyboard.png)
- 独立 Windows 运行目录通过首次启动并保存、关闭以及第二个进程自动读档。存档验证使用隔离目录。

### 八项功能核对

| 功能 | 实测结果 | 证据 |
|---|---|---|
| Windows 窗口 | 打开时默认选中栗栗，显示状态与护理入口 | [首次打开](screenshots/01-home.png) |
| 喂食、洗澡、玩耍 | 饥饿 30→18，清洁 80→100，心情 70→86；两种宠物分别经过观察、主要动作和收尾 | [喂食](screenshots/02-feed.png) · [洗澡](screenshots/09-bath.png) · [玩耍](screenshots/10-play.png) |
| 可视化 | 同屏查看属性、等级、经验、状态和三类统计 | [首次打开](screenshots/01-home.png) |
| 双宠物与时间刷新 | 猫清洁得 24 XP，狗玩耍得 26 XP 与 14 活力。精细模式真实一轮使狗饥饿 30→34 | [小麦与日志](screenshots/03-dog-journal.png) |
| 三类统计 | 天数含当天。猫有 3 次有效互动，小狗有 1 次。模型测试中的四次取样历史平均为 76.0 | [小麦与日志](screenshots/03-dog-journal.png) |
| 差异物品与异常恢复 | 拼盘饥饿 −28、日常粮 −12。一次护理仍在恢复中，二次有效护理后平稳。无库存操作被拒绝 | [物品柜](screenshots/05-inventory.png) · [恢复中](screenshots/06-recovery.png) |
| 难度与专属解锁 | 同样初值下衰减为 +2/−1/−1 或 +4/−2/−2。栗栗到 3 级获两份专属软垫，使用一份增加 42 XP | [使用专属道具](screenshots/07-exclusive.png) |
| 存档 | 重启恢复双宠状态、模式、选择、库存和历史累计。非法 JSON、版本、字段及写入失败在模型测试中得到预期错误，写入新进度后损坏档备份仍完整保留 | [重新打开后](screenshots/04-reopened.png) |

### 证据来源

截图由 `window_checks` 采集。第五至七张来自临时演示，第八张记录了 [小窗口布局](screenshots/08-compact.png)。第十一至十五张由成品场景控件渲染，分别记录 [鲜食拼盘](screenshots/11-feast.png)、[软毛刷](screenshots/12-groom.png)、[摇铃球](screenshots/13-bell.png)、[猫薄荷软垫](screenshots/14-mint.png) 及 [训练飞盘](screenshots/15-frisbee.png)。其他截图来自临时目录下的普通存档。
