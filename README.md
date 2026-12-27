# RDR2 DualSense Plus

**《荒野大镖客 2》PC 故事模式手柄增强 · v1.7.0**　[English](README.en.md) · [下载核心更新包](https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/tag/v1.7.0) · [键位表](#键位表)

用 USB 连接 DualSense。张弓时，R2 的阻力跟着角色双手逐渐拉开。切换到手枪、步枪或霰弹枪时，扣动扳机的阻力与击发回弹也会变化。可以在手柄上听到取放武器的声音，用触控板打开地图、鹰眼或摄影模式。

本项目基于 [TochaRude 维护的社区版 v2.2.4](https://github.com/TochaRude/rdr2-dualsense/releases/tag/v2.2.4)，原作者为 [OldKrab](https://github.com/OldKrab/rdr2-dualsense)。它沿用社区版的手柄输入、脚步与环境触觉、灯光和游戏内设置。只支持 Windows 版故事模式。进入线上模式前请恢复未装模组的游戏环境。

## 安装

发布包用于更新**标准 DualSense 社区版 v2.2.4**。请先装好基础模组及其依赖。不要选 DS4 实验版。发布包不含游戏资源、第三方加载器或按键贴图。

1. 退出游戏。在[上游发布页](https://github.com/TochaRude/rdr2-dualsense/releases/tag/v2.2.4)下载 `DualSenseRDR2-v2.2.4.zip`，按上游说明安装。已有该版可跳过此步。游戏根目录应有 `RDR2.exe`、`DualSenseRDR2.asi` 和 `DualSenseRDR2.ini`。
2. 在游戏目录外备份 `DualSenseRDR2/DualSenseCore.dll` 和 `DualSenseRDR2/translations.json`。将 [Plus 更新包](https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/tag/v1.7.0) 解压到单独的文件夹。
3. 用更新包里的 `DualSenseRDR2/DualSenseCore.dll` 替换原核心。需要简中菜单时，再替换同目录的 `translations.json`。可在 INI 的 `[General]` 下设置 `Language=zh-cn`。
4. 在解压目录打开 PowerShell，把下面的路径改成包含 `RDR2.exe` 的实际目录。先预览，再应用。

```powershell
$game = 'D:\Games\RDR2'
.\tools\Configure.ps1 -GameDir $game -WhatIf
.\tools\Configure.ps1 -GameDir $game
```

默认只设置触控板和 PS 键。**可选完整反馈预设**会开启手柄麦克风的口哨识别、全行程瞄准阻力和动作触觉，并把手柄扬声器设为 100%。建议先在游戏设置中确认合适的音量。

```powershell
.\tools\Configure.ps1 -GameDir $game -TuneFeedback
```

5. 接好 USB 数据线，保持手柄扬声器设备启用，关闭额外的手柄映射软件。正常启动游戏。根目录 `DualSenseRDR2.log` 出现 `Speaker+ 1.7 loaded` 即表示核心已加载。更换 DLL 需要重启游戏，修改 INI 可用 F9 重新读取。

需要 PS5 风格图标时，可另行安装 [vStar925 的 PlayStation Icons Replacement](https://www.rdr2mods.com/downloads/rdr2/other/155-playstation-icons-replacement/)。保留社区版控制器菜单映射，避免叠加多套图标。依赖请从作者页面获取，包括 [Lenny’s Mod Loader](https://www.rdr2mods.com/downloads/rdr2/tools/76-lennys-mod-loader-rdr/) 和上游指定的 Script Hook。

## 键位表

| 操作 | 功能 |
|---|---|
| 触控板短按后松开 | 自动按住 Options 0.7 秒打开地图 |
| 触控板按住 0.5 秒 | 同时按一次 L3 和 R3 触发鹰眼，轻震确认，松开不再开地图 |
| 单指左滑 / 右滑 | 日记 / 背包 |
| 单指上滑 / 下滑 | 呼马 / 临时展开雷达和状态信息 |
| 双指轻触，0.35 秒内抬起 | [摄影模式](https://www.shacknews.com/article/114795/how-to-use-photo-mode-in-red-dead-redemption-2-on-pc)（F6） |
| 短按 PS / 按住 PS 0.7 秒 | NVIDIA 浮窗（Alt+Z）/ 截图（Alt+F1） |
| Create 短按 / 长按 | 切换镜头 / 电影视角 |
| Options 短按 / 长按 | 暂停 / 地图 |
| 麦克风静音键 | 切换模组的麦克风监听 |

滑动和双指轻触时不用按下触控板。角色可操作时才识别探索手势，瞄准时会拦截鹰眼和上下滑动。PS 键只在游戏前台发送上述组合键。需要 NVIDIA 覆盖层已启用并使用相同快捷键。模组日志只能说明快捷键已发送。

## 扳机和手柄音效

- **弓**根据双手骨骼间距的变化估计张力。游戏没有提供给本模组直接的弓弦拉力读数。即使手指已把 R2 按到底，普通弓的末段阻力仍可由 2 档升到 8 档。骨骼数据持续缺失时改用计时估算。先松 L2 可取消，先松 R2 则卸力。
- **枪械**在 [trigger_profiles.h](mod/src/trigger_profiles.h) 中按枪型区分预行程、击发阻力和击发后的顶推时间。沿用原有的击发点、复位点和后坐总时长。`[Triggers] AimResistance` 设为 `2` 启用全程阻力，`1` 只保留起始轻阻力，`0` 关闭瞄准阻力。
- **扬声器**优先在运行时从玩家本地游戏读取合适的声音。长枪可复用游戏的拔收录音，弓使用独立的木材与皮革拟音。播放时机参考角色手部、武器状态和动画事件，部分动作依赖估算和回退。
- 实际手感因固件、握法与游戏状态而异。反馈问题时请写明武器型号、步行或骑马、是否瞄准、触发步骤和模组版本。请不要上传包含个人路径的完整日志。

## 还原

关闭游戏，**先保留 Plus 核心**，在解压目录运行下列命令还原首次备份的完整 INI。脚本也会保存还原前的配置。若未运行过配置脚本，可跳过该命令。

```powershell
.\tools\Configure.ps1 -GameDir $game -Restore
```

然后恢复备份的原 DLL 和替换过的翻译文件。首次备份位于游戏目录 `DualSenseRDR2.ini.before-plus.bak`。

## 编译与测试

在不含空格的路径检出项目。已验证的工具链为 Windows x64、[WinLibs GCC 16.2 UCRT](https://github.com/brechtsanders/winlibs_mingw/releases/tag/16.2.0posix-23.1.3-14.0.0-ucrt-r3)、CMake、Ninja 和 dlltool。将工具加入当前终端的 PATH 后执行下面的命令。

```powershell
.\tools\Build.ps1 -Jobs 4
```

脚本执行 Release 构建、手柄离线测试和 ASI 重载测试。更新核心只需 `build/DualSenseCore.dll`。**不要安装 `build/test_reload`，其中的 ScriptHookRDR2.dll 只是测试替身。** 源码里的简中菜单文件在 [translations.json](tools/trigger_lab/data/translations.json)。

离线测试覆盖 22 个枪型的连续输入、模拟拉弓、取消、松弦、手势和 PS 键。测试无法代替实际游玩和手感验证。

## 许可与致谢

[MIT](LICENSE) · [上游版本和第三方声明](NOTICE.md)。这是社区维护的非官方项目，与 Rockstar、Sony 和 NVIDIA 无隶属关系。
