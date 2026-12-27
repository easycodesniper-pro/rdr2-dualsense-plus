# 安装与配置

[项目首页](../README.md) · [手柄键位](../README.md#键位表) · [常见问题](#常见问题) · [还原](#还原) · [English](setup.en.md)

适用于 Windows 版《荒野大镖客 2》故事模式。Plus 更新包需要先安装 [DualSense for RDR2 社区版 v2.2.4][upstream]。以下命令在游戏完全退出后执行。进入线上模式前请移除所有模组。

## 第一次安装

1. **准备加载器。** 按[上游安装指南][guide]安装 [ScriptHookRDR2 V2 和同页的 Mod Loader][hook]。游戏根目录只使用一种 ASI 加载器，`dinput8.dll` 和 `version.dll` 二选一。游戏内设置页和 PlayStation 图标还需要 [Lenny’s Mod Loader][lml]。
2. **安装基础模组。** 在[社区版 v2.2.4][upstream] 下载 `DualSenseRDR2-v2.2.4.zip` 标准版，跳过 DS4 实验版。解压到包含 `RDR2.exe` 的目录。先启动一次，确认手柄能操作，再完全退出游戏。
3. **替换核心。** 把 [Plus 更新包][zip] 解压到游戏目录之外。备份原核心、INI 和翻译文件，再按下图替换对应文件。简体中文菜单需要更新 `translations.json`，并在 INI 的 `[General]` 下设 `Language=zh-cn`。
4. **选择配置。** 新安装的社区版默认键位与[键位表](../README.md#键位表)不同。要启用触控板手势和 PS 快捷键，请执行[键位配置](#配置手柄)，或直接选择完整反馈预设。

```text
RDR2.exe 所在目录
├── RDR2.exe
├── DualSenseRDR2.asi          保留社区版加载文件
├── DualSenseRDR2.ini          保留个人配置
├── DualSenseRDR2/
│   ├── DualSenseCore.dll      用 Plus 更新包里的文件替换
│   └── translations.json      可选，启用简体中文菜单
└── lml/                       保留原有菜单和资源映射
```

## 更新已有的 Plus

1. 完全退出游戏，备份 `DualSenseRDR2/DualSenseCore.dll` 和根目录下的 `DualSenseRDR2.ini`。
2. 将 [1.8.0 更新包][zip] 解压到单独的文件夹。只替换同名的 `DualSenseRDR2/DualSenseCore.dll`，即可保留现有键位、语言、麦克风和音量设置。
3. 如果骑马时能听到扳机电机连续作响，可在 INI 的 `[Triggers]` 下设置 `RidingPulse=0`，也可用下面的 `-QuietRiding` 命令。升级 DLL 本身不会覆盖旧配置。

## 配置手柄

退出游戏，在解压后的 Plus 文件夹中打开 PowerShell。运行第一行后，粘贴包含 `RDR2.exe` 的文件夹路径。`-WhatIf` 只预览操作。

```powershell
$game = Read-Host 'RDR2.exe 所在文件夹'
.\tools\Configure.ps1 -GameDir $game -WhatIf
```

按需要选一条命令。脚本首次改写配置时会在游戏目录保留 `DualSenseRDR2.ini.before-plus.bak`。

| 目的 | PowerShell 命令 |
| --- | --- |
| 只启用[键位表](../README.md#键位表)中的触控板和 PS 快捷键 | `.\tools\Configure.ps1 -GameDir $game` |
| 只关闭骑马时的扳机脉冲，保留当前马蹄强度 | `.\tools\Configure.ps1 -GameDir $game -QuietRiding` |
| 启用键位、动作与环境触觉、全程瞄准阻力和安静骑行 | `.\tools\Configure.ps1 -GameDir $game -TuneFeedback` |

> **完整反馈预设会启用麦克风口哨识别，并将手柄扬声器音量设为 100%。** 只想更改键位时用第一条即可。加载故事存档后，可在「暂停 → 设置 → 控制 → 控制器 → DualSense」中调低音量。麦克风静音键可切换模组监听。

## 验证是否生效

连接 USB 手柄，关闭 DS4Windows、DSX 等额外映射程序。Steam 版请为本游戏禁用 Steam 输入。正常启动游戏，进入故事模式。

- **看版本。** 游戏根目录 `DualSenseRDR2.log` 应出现 `Speaker+ 1.8 loaded`。更换 DLL 或图标要重启游戏，修改 INI 后可按 F9 重新读取。
- **试手势。** 自由行动时短按触控板打开地图。返回游戏后按住半秒试试鹰眼，松开时不会再打开地图。
- **试武器。** 按住 L2 瞄准，拉开弓后先松 L2 可以取消。再拉一次，保持 L2 并松 R2 放箭。试用连发步枪时留意拉杆打开和闭合的两声。

## 可选的 Create 图标

使用社区版默认图标的玩家可以跳过这节。工具适用于 [vStar925 的 PlayStation Icons Replacement 2.0][icons] 中的 **PS5 版**，仅处理匹配的图标字典。

1. 退出游戏，在游戏目录外备份社区版的 `lml/DualSenseRDR2/data/gamepad_icons_pc.ytd`。
2. 从作者的 PS5 包中取出同名文件，替换上面的文件。保留社区版 `install.xml` 和控制器菜单映射，避免同时启用两套图标包。
3. 在 Plus 文件夹中运行以下命令。若新开了终端，先重新设置 `$game`。

```powershell
.\tools\Set-CreateIcon.ps1 -GameDir $game -WhatIf
.\tools\Set-CreateIcon.ps1 -GameDir $game
```

工具在本机重绘 `button_39_img` 的五种尺寸，其他 141 项保持原样。所有共用 Back 图标的提示都会变化，手柄映射不变。原始 PS5 包和修改后的图标字典均不随 Plus 分发。

## 常见问题

<details>
<summary><strong>手柄可以操作，为什么仍然显示 Xbox 图标？</strong></summary>

先用手柄操作一次。若仍然显示 Xbox 图标，检查 LML 是否启用了 `DualSenseRDR2`，以及是否有其他模组覆盖 `gamepad_icons_pc.ytd` 或 `startup_data.rpf`。Create 小工具只调整现有 PS5 图标包中的一个按键，不能单独安装整套图标。

</details>

<details>
<summary><strong>为什么握把有震动，扬声器却没有声音？</strong></summary>

使用能传输数据的 USB 线，保持 Windows 中的手柄播放设备启用。游戏主音频可以继续使用音箱或耳机。确认 `[Haptics] Enabled=1`、`[Speaker] Mechanics=2` 且 `Volume` 大于零。蓝牙连接无法提供手柄内置扬声器与麦克风。

武器拔收优先使用本地游戏中的合适录音。弓有独立的木材与皮革拟音。播放时机参考手部位置、武器状态和动画事件，部分动作依赖估算，无法保证每个动作逐帧同步。

</details>

<details>
<summary><strong>为什么张弓时阻力变化不明显？</strong></summary>

先按住 L2，再花约半秒扣下 R2，留意前半段的阻力。如果一开始就把 R2 压到底，后续变化可能较难分辨。模组按角色双手间距估算拉距，持续缺少姿态数据时会使用计时估算。日志中 `source=hands` 表示使用手部数据，`bow HID` 记录指令写入和手柄回传，无法直接测量手指受力。

长时间瞄准容易疲劳时，可将 `[Triggers] AimResistance` 从 `2` 改成 `1`，只保留起始阻力。设为 `0` 可关闭瞄准阻力。

</details>

<details>
<summary><strong>骑马时听到齿轮声，如何保留马蹄震动？</strong></summary>

先用 `-QuietRiding` 关闭自动扳机脉冲。它按骑行速度估算节奏，与握把按真实落蹄产生的震动分开控制。若声音仍在，请记录停马后是否继续、当时的天气、地面和手持物品，便于区分扳机、握把和扬声器。

</details>

需要反馈问题时，请在 [Issues][issues] 附上模组版本、连接方式、触发步骤和相关的几行日志。请先删去个人路径等信息。

## 还原

退出游戏，先保留 Plus 核心。只执行用过的工具对应的还原命令。

```powershell
.\tools\Set-CreateIcon.ps1 -GameDir $game -Restore
.\tools\Configure.ps1 -GameDir $game -Restore
```

- 图标命令恢复工具运行前的 vStar925 PS5 文件。要回到社区版图标，再放回手动备份的原文件。
- 配置命令恢复首次备份的**整份 INI**，同时另存还原前的设置。只想重新开启骑马扳机时，改回 `RidingPulse=1` 即可。
- 最后放回原核心和替换过的翻译文件。回退 Plus 后，基础模组和加载器仍然存在。

## 从源码构建

在不含空格的目录检出源码。Windows x64 下将 [WinLibs GCC 16.2 UCRT][gcc]、`dlltool`、CMake 和 Ninja 加入 PATH，运行 `.\tools\Build.ps1 -Jobs 4`。脚本会构建 Release 版并执行离线自检及 ASI 重载测试，覆盖 22 种枪械的连续输入、拉弓和取消、机械拟音、触控板与 PS 快捷键。

只安装 `build/DualSenseCore.dll`。**不要将 `build/test_reload` 放进游戏目录**，其中的 Script Hook 是测试替身。

[zip]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/releases/download/v1.8.0/RDR2-DualSense-Plus-v1.8.0-win64.zip
[upstream]: https://github.com/TochaRude/rdr2-dualsense/releases/tag/v2.2.4
[guide]: https://github.com/TochaRude/rdr2-dualsense/blob/v2.2.4/release/README.txt
[hook]: https://www.nexusmods.com/reddeadredemption2/mods/1472
[lml]: https://www.rdr2mods.com/downloads/rdr2/tools/76-lennys-mod-loader-rdr/
[icons]: https://www.rdr2mods.com/downloads/rdr2/other/155-playstation-icons-replacement/
[issues]: https://github.com/easycodesniper-pro/rdr2-dualsense-plus/issues
[gcc]: https://github.com/brechtsanders/winlibs_mingw/releases/tag/16.2.0posix-23.1.3-14.0.0-ucrt-r3
