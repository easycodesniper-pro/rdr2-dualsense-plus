# RDR2 DualSense Plus

**《荒野大镖客 2》PC 故事模式的 DualSense 手柄增强模组。**

模组让 PS5 手柄的自适应扳机、握把震动、扬声器和灯光随游戏里的动作与环境变化。拉弓时，扳机会逐渐变重。骑马从雪地跑上木桥时，握把传来的触感也会随路面改变。开启口哨识别后，你还可以对着手柄吹口哨召马。

[下载 Plus][download]　·　[安装指南](docs/setup.md)　·　[键位表](#键位表)　·　[常见问题](docs/setup.md#常见问题)　·　[English](README.en.md)

## 主要功能

| 游戏场景 | 手柄反馈 |
| --- | --- |
| 步行与骑马 | 每一步、每次马蹄落地都会触发对应的震动。踏雪、踩过碎石和走上木板的触感各有不同，涉水时还能感到水花。 |
| 枪械与弓箭 | 不同枪型有各自的扳机阻力、击发点和后坐感。拉弓时，R2 随角色双手拉开而加重，接近满弓时右握把轻震一次。 |
| 武器操作 | 手柄扬声器播放取枪、收枪、扳动击锤、拉栓和装填的声音。握把同时保留对应的机械震动。[试听机械拟音 · 7 秒][audio] |
| 钓鱼与套索 | 抛竿和鱼咬钩时，R2 会给出反馈。鱼线越紧，L2 的阻力越大。使用套索时，两侧扳机会随目标的挣扎而拉扯。 |
| 天气与身体状态 | 雨滴、雷声、寒冷时的颤抖和低生命值时的心跳都有对应的触觉。脚步、马蹄和天气的强度可以分别调整。 |
| 灯光与弹药 | 开启死亡之眼时灯带变为琥珀色，开启鹰眼时变为冰蓝色，遭到通缉时红蓝交替。五颗指示灯可显示弹匣余量。 |
| 瞄准与交互 | 可选用陀螺仪微调自由瞄准，用触控板手势调用常用功能，或用 PS 键打开 NVIDIA 浮窗和截图。 |

## Plus 与社区版的关系

[OldKrab 的原始模组][original]和 [TochaRude 维护的社区版][upstream]提供了手柄输入、环境触觉、灯光和游戏内设置。Plus 进一步调整了不同枪型的扳机曲线，让弓弦阻力和拔收音效跟随角色动作，并改进了口哨识别。触控板手势、PS 快捷键、简体中文菜单和[按键图标工具](docs/setup.md#可选的-create-图标)可以按需启用。

## 开始使用

**适用范围**　Windows PC 故事模式，支持 DualSense 和 DualSense Edge。蓝牙可用自适应扳机、触觉和灯光。使用手柄内置扬声器或麦克风需要 **USB 数据线**。

1. 按[安装指南](docs/setup.md#第一次安装)装好加载器和标准版 [DualSense for RDR2 社区版][upstream]。Plus 下载包只包含增强核心、翻译和相关工具。
2. 退出游戏，备份原文件，用 [Plus 发布包][download] 中的核心替换原核心，再按需[配置手柄](docs/setup.md#配置手柄)。
3. 进入故事模式，在「暂停 → 设置 → 控制 → 控制器 → DualSense」中调整反馈。游戏内菜单和 PlayStation 按键图标需要 Lenny’s Mod Loader。

> 仅用于故事模式。进入 Red Dead Online 前请移除模组。

## 键位表

![DualSense 键位示意。触控板左侧为 Create，右侧为 Options，PS 键位于两根摇杆之间。](docs/controller.svg)

下表对应 Plus 的推荐映射。打开地图或鹰眼要**按下**触控板，滑动和双指轻触只需接触表面。

| 操作 | 功能 |
| --- | --- |
| 触控板短按后松开 | 打开地图 |
| 触控板按住 0.5 秒 | 开启鹰眼，轻震确认 |
| 单指左滑 / 右滑 | 日记 / 背包 |
| 单指上滑 / 下滑 | 呼马 / 临时展开雷达和状态信息 |
| 双指轻触，0.35 秒内抬起 | 摄影模式（F6） |
| 左侧 Create 短按 / 长按 | 切换镜头 / 电影视角 |
| 右侧 Options 短按 / 长按 | 暂停 / 地图 |
| PS 短按 / 按住 0.7 秒 | NVIDIA 浮窗（Alt+Z）/ 截图（Alt+F1） |
| 麦克风静音键 | 暂停或恢复模组的麦克风监听 |

手势在角色可自由操作时生效。瞄准时会停用鹰眼手势和上下滑动。PS 快捷键需要游戏在前台，且 NVIDIA 覆盖层已启用并使用相同快捷键。

## 源码与反馈

[从源码构建](docs/setup.md#从源码构建)　·　[武器阻力曲线](mod/src/trigger_profiles.h)　·　[机械拟音映射](mod/src/mechanism.h)　·　[报告问题][issues]　·　[版本记录][history]

## 许可与致谢

Plus 的原创部分采用 [MIT + No Claude（MITNC-1.0）](LICENSE)。源码公开，许可第 2 条排除了 Anthropic 及条款所定义的关联方。独立用户仍可按该条款为自己的项目选择开发工具。

上游模组保留[原 MIT 许可](LICENSES/MIT.txt)，第三方组件沿用各自的许可。此前按 MIT 发布的副本继续适用原条款。详见[许可范围与第三方声明](NOTICE.md)。

感谢 OldKrab、TochaRude 和可选 PS5 图标包作者 vStar925。

[download]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/latest
[history]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases
[issues]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/issues
[audio]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/download/v1.8.0/Action-1.8.mp3
[original]: https://github.com/OldKrab/rdr2-dualsense
[upstream]: https://github.com/TochaRude/rdr2-dualsense/releases/tag/v2.2.4
