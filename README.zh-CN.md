<div align="center">

<img src="docs/banner-zh.png" alt="TamaPoke 的圆形屏幕：熄屏时钟、伙伴卡片、夜晚的主屏幕、图鉴地区封面和商店" width="100%">

# TamaPoke

按天慢慢长大、会自己三对三对战的温和宝可梦电子宠物。<br>
照顾它、派它跑路线、挑战道馆和联盟杯，用积分买糖果、蛋和各种玩法。

[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://mu-muu.github.io/TamaPoke/web/)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#和原项目的区别)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%202.16-E7352C?logo=espressif&logoColor=white)](#硬件)
[![UI](https://img.shields.io/badge/UI-English%20%7C%20%E7%AE%80%E4%BD%93%E4%B8%AD%E6%96%87-4C9BE8)](README.md)

**[初衷](#初衷)** · **[和原项目的区别](#和原项目的区别)** · **[硬件](#硬件)** · **[外壳](#3d-打印外壳)** · **[编译和刷机](#编译和刷机)** · **[怎么玩](#怎么玩)**

[English](README.md) · **简体中文**

<a href="https://mu-muu.github.io/TamaPoke/?lang=zh#build"><img src="docs/demo.gif" alt="真机实拍：装在外壳里的板子拿在手里转一圈，点一下唤醒，宠物四处走动" width="360"></a>

</div>

**[项目网站](https://mu-muu.github.io/TamaPoke/?lang=zh)**：在浏览器里孵蛋，还有一段[真机实拍视频](https://mu-muu.github.io/TamaPoke/?lang=zh#build)。第一次玩可以先看**[玩法教程](https://mu-muu.github.io/TamaPoke/guide/?lang=zh)**。

**[在浏览器里一键安装](https://mu-muu.github.io/TamaPoke/web/)**（电脑上用 Chrome 或 Edge，不用装 Arduino）。

一个宝可梦电子宠物，运行在 **Waveshare ESP32-S3-Touch-AMOLED-2.16**（480×480 方形
AMOLED 触摸屏）上。这个版本占满整个方形屏幕，只支持 2.16；下面的截图和网页安装器
还是它所来自的圆形 **AMOLED-1.75** 版本。本项目分叉自
[socquique/TamaPoke](https://github.com/socquique/TamaPoke) v1.18，改成了节奏更慢、
更温和的养成玩法：收录全部 **1025** 种宝可梦，界面支持**九种语言**，有三对三自动对战、
挂机路线和初始队伍（没有联机对战，输了只消耗精力），宠物按天慢慢长大。

> **个人非商业同人项目。** 代码采用 CC BY-NC-SA 4.0 许可（不可出售代码或运行它的设备）；精灵图来自 PMD SpriteCollab
> （CC BY-NC 4.0）。宝可梦的版权属于任天堂 / Creatures / GAME FREAK / The Pokémon
> Company，本项目与这些公司无关，也未获得其认可。详见[致谢](#致谢)和[许可](#许可)。

## 初衷

这个分叉是为我女儿做的。她很喜欢宝可梦，但和所有孩子一样，有时也会懈怠。
所以这只宠物是一个节奏很慢、很温和的养成游戏：它只需要一点点照顾，
让它成长的一切都来自"做事"，而不是守在屏幕前干等。

**走路、照顾、玩耍 → 积分 → 糖果、蛋和药剂 → 在路线、道馆和联盟杯里更强的队伍。**

- 积分来自走路步数（也可以从 iPhone 同步）、路线、道馆和联盟杯的胜利、图鉴、农场的小收获、
  冰球练习，以及家长用 iPhone 给的奖励。基本照顾（喂食、玩耍、洗澡、睡觉）永远免费。
- 没有什么会永久丢失：输了一场只消耗一点精力，哪天没玩也不会让宠物受苦。
- 一切都在本地。Wi-Fi 只用来校时、查天气和可选的 Stack-chan 连接，没有账号，不用登录。
- *这个分叉的早期版本靠孩子在 chess.com 上下的棋来给积分，还有好友页和运动项目。这些都已经
  删掉了；带着这些数据的旧存档照样能读，只是忽略它们。*

## 和原项目的区别

| | 原项目 v1.18 | 本分叉 |
|---|---|---|
| 宝可梦 | 第 1 代（151 种） | 第 1-9 代（1025 种），图鉴每个地区一页 |
| 语言 | 8 种 | 9 种：英文、简体中文、西班牙语、法语、德语、意大利语、葡萄牙语、日语、韩语，宝可梦、道馆馆主和徽章都用各语言的官方译名 |
| 成长 | 每小时升 1 级，按等级进化，有对战数值和小游戏 | 按天数进化、等级跟着进化走，可超级进化一天，有性格、生病、能力，三对三自动对战 |
| 对战 | — | 三对三自动对战，带回放：对馆主（和他们动画里的宝可梦）、四天王和冠军；12 种辅助招式和被动效果；没有联机，输了只消耗精力 |
| 路线 | — | 每个地区一条挂机路线：队伍每 2 小时自动打一场（每天最多 12 场），得积分和训练值，关机期间也会按 RTC 补上，亮屏时弹出报告；赢到的可以加入农场 |
| 初始队伍 | — | 新存档的农场里有两只随机宝可梦，只有宠物一只也能从第一天开打；路线胜利后可以招募被打败的那只（每 7 天最多 3 只） |
| 状态和技能 | — | 伙伴和农场里任何一只都有状态页：能力、基因、训练、亲密度，以及可以更换的辅助招式和被动（技能圆盘可解锁任意一个） |
| 道馆和联盟杯 | — | 每个地区 8 个道馆（共 72 个）和徽章；联盟杯（四天王加冠军，连打 5 场，血量带到下一场，每天一次）送随机大奖 |
| 趣玩 | — | 八种玩法（葡萄牙语叫 **Lazer**）：按属性的果园、钓鱼、挖矿、寻宝，加上任何宝可梦都能玩的道场、问答、厨房和野生动物园；运气好坏的一天会改变收获 |
| 自主行为 | — | 自己安排行动、冒对话气泡，插电没人管时会自己照顾自己 |
| 收集 | 图鉴、连续照顾天数、亲密度、奖章 | 另加农场、相册、统计页、装饰品 |
| 积分 | — | 走路步数（也可以从 iPhone 同步）、路线、道馆和联盟杯胜利、冰球练习、家长加分、集齐地区奖励，在商店和趣玩里用 |
| 环境 | 地形和昼夜背景 | 真实天气、日出日落、季节、节日、地区风景 |
| 其他 | 电池管理、屏幕变暗、网页刷机 | 另加待机时钟、联网校时、SD 卡备份（每天自动，也能随时手动），可选 Stack-chan 控制，电脑模拟器（`sim/`） |

## 硬件

- [ESP32-S3-Touch-AMOLED-2.16](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.16)
  （480×480 方形屏，CO5300 驱动，CST9220 触摸，AXP2101 电源；引脚和圆形 1.75 相同，
  本版本不再支持 1.75）。
- 一张 microSD 卡（FAT32），存放精灵图、农场、相册和备份。
- 可选：3.7 V 锂电池，MX1.25 插头（先确认正负极）；一个小喇叭，接在 MX1.25 喇叭接口上。
- 原项目的 3D 打印精灵球外壳是为圆形 1.75 做的，装不下 2.16；下面的说明留作参考。

### 3D 打印外壳

> 为圆形 AMOLED-1.75 设计：装不下方形 2.16。

外壳是原项目放在
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)
上的精灵球，改自 [yoyothechicken 的“Pokeball”](https://makerworld.com/es/models/839922-pokeball)。
板子装在红色的上半球里，屏幕斜着朝向你；可选的电池和喇叭放在白色的下半球。打印文件和打印参数见
MakerWorld 页面。那个页面里的刷机步骤是原项目的，本分叉请用下面的[网页安装](#网页安装)。

除了打印件（两个半球、合页环、电源键盖、按钮和 4 根定位销），还要准备：

- 3 颗 M2×4 mm 螺丝和一把小号十字螺丝刀
- 4 颗 6×2 mm 圆片磁铁
- 一点胶水，用来粘按钮
- 可选：大约 42 × 25.5 × 11 mm 的锂电池和大约 30.5 × 20.5 × 6.7 mm 的喇叭（MakerWorld 页面上给的尺寸）；
  用直头 USB-C 线从侧面的槽口插进去就能充电，不用打开球

组装步骤：

1. **先刷机、准备好 SD 卡**，趁板子还好拿（见[编译和刷机](#编译和刷机)）。
2. **装板子：** 把板子放进上半球，屏幕从窗口朝外，用 3 颗 M2×4 mm 螺丝固定。拧到板子不晃就停，
   不要拧太紧。放的时候要轻：屏幕的排线很脆弱，千万别折或拉，不然屏幕可能会坏。
3. **电源键**（只有打印“external power button”版本时才需要）：把打印的电源键盖套在板子的 PWR 键上。
4. **电池和喇叭**（可选）：放进下半球里各自的位置，插到板子的 BAT 和 SPK 接口上。
5. **定位销：** 把 4 根定位销插进球边缘的孔里，两根 8 mm 的在后面，两根 6 mm 的在前面。
6. **磁铁：** 把 4 颗磁铁压进对应的凹槽。粘任何东西之前，先确认两个半球是互相吸住的。
7. **合页：** 把两个半球分别卡到合页环上。一体打印的合页环最省事；如果打出来转不动，就换另一种环，
   穿一小段 1.75 mm 耗材当合页轴。装好后球像贝壳一样开合，合上时靠磁铁吸住。
8. **按钮：** 把内按钮推进外按钮，再粘到其中一个半球上。

## 编译和刷机

方形 2.16 需要自己编译固件，见[用 Arduino 编译](#用-arduino-编译)。SD 卡的步骤一样。

### 网页安装

> 这里装的是圆形 AMOLED-1.75 的版本，不是这个版本。

1. 在电脑上用 **Chrome** 或 **Edge** 打开[网页安装器](https://mu-muu.github.io/TamaPoke/web/)
   （其他浏览器不能连接 USB 设备）。
2. 用 USB-C 数据线把板子接到电脑，点 **安装 TamaPoke**，选择板子的端口。大约需要一分钟。
3. **“Erase device”（擦除设备）：** 只有新板子或之前刷过别的固件时才勾选。**升级时不要勾选：**
   这样只写入程序，宠物、积分和 Wi-Fi 设置都会保留；勾选会清空整块板子，宠物也会没了。
4. 找不到端口？换一根数据线试试（有的线只能充电），或者按住 **BOOT** 键再插上 USB。
5. **SD 卡：** 在同一页点 **下载 SD 卡文件**（也可以在[最新发布版本](https://github.com/Mu-Muu/TamaPoke/releases/latest)里下载
   `tamapoke-sd.zip`），解压后把 `mons` 文件夹复制到 FAT32 格式 microSD 卡的根目录，把卡插进板子，重启。
   见 [SD 卡](#sd-卡)。
6. **Wi-Fi：** 下滑打开设置页，点 **Wi-Fi**（见 [Wi-Fi](#wi-fi)）。

网页安装的版本用的是通用设置：界面英文（可在设置里换语言）；时间和天气按板子联网后自动定位到的地点，
也可以在 Wi-Fi 设置页填城市。

### 用 Arduino 编译

Arduino 开发板包 **esp32 3.3.x**（在 3.3.10 上测试过），以及下面这些库（括号里是测试过的版本）：

| 库 | 版本 | 用途 |
|---|---|---|
| GFX Library for Arduino | 1.6.9 | QSPI 驱动 CO5300 屏幕，帧缓冲放在 PSRAM |
| SensorLib | 0.5.1 | CST9220 触摸（CST92xx 驱动）、PCF85063 时钟、QMI8658 运动传感器 |
| XPowersLib | 0.3.3 | AXP2101 电源管理和 PWR 键 |
| U8g2 | 2.36.19 | 字体支持 |
| ArduinoJson | 7.4.3 | Open-Meteo、MCP |
| WebSockets（Markus Sattler） | 2.7.2 | Stack-chan / 小智 MCP |

开发板设置：**ESP32S3 Dev Module**，Flash **16MB**，PSRAM **OPI**，分区
**16M Flash (3MB APP/9.9MB FATFS)**，USB CDC On Boot **Enabled**。

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

### 个人设置

主人名字、天气坐标和时区写在 `config_private.h` 里，这个文件不会被
git 上传（Wi-Fi 设置页里填的城市优先）。把 [`config_private.example.h`](config_private.example.h) 复制成
`config_private.h` 再填写。没有这个文件时，固件使用 [`config.h`](config.h) 里的中性
示例值（地点按网络自动定位）。

| 设置 | 作用 |
|---|---|
| `OWNER_NAME` | 几句台词里用到的名字（"最喜欢……了！"、生日祝福），最多 16 字节 |
| `WX_LAT`、`WX_LON`、`WX_TZ` | 天气的地点和 IANA 时区（`/` 写成 `%2F`）；不填（设置页也没填城市）时，板子按网络自动定位 |
| `LOCAL_TZ` | 联网校时用的 POSIX 时区字符串 |
| `TZ_STD_OFFSET_H`、`TZ_DST_NA` | 标准时间相对 UTC 的小时数，以及是否按美国/加拿大规则实行夏令时（地点来自设置页或自动定位时不用这两项：时钟改用 Open-Meteo 给的该地当前时差，已含夏令时） |

### SD 卡

把 [`tools/sdcard/mons`](tools/sdcard/mons) 文件夹（[最新发布版本](https://github.com/Mu-Muu/TamaPoke/releases/latest)里的
`tamapoke-sd.zip` 也是它）复制到卡的根目录，让文件位于
`/mons/` 下（约 290 MB：普通和异色精灵图、图鉴缩略图、9 张地区风景）。
`python3 tools/send_sd.py` 也能通过 USB 传过去，但整套传完很慢。

**卡要是 FAT32 格式。** 板子读不了这张卡时，会不用卡继续运行，也不会动卡里的东西。请在电脑上把它格式化成 FAT32，重新放入文件后再重启。

### Wi-Fi

在设置页点 **Wi-Fi**，板子会开一个叫 `TamaPoke` 的热点。用手机连上后打开
`192.168.4.1`（页面语言跟板子的界面语言一致），填入 Wi-Fi 名称和密码，最多三个（比如家里、
学校和手机热点，板子会连能看到的、信号最强的那个；只支持 2.4 GHz，iPhone 热点要打开
"最大兼容性"；要在网页上点"同意"才能上网的公共 Wi-Fi，比如机场、酒店，板子连不了，这时请用手机热点），也可以填城市和 chess.com 用户名。城市决定时钟的时区（含夏令时）和天气的地点；
有重名的城市，可以在逗号后面加上省、州或国家（`Springfield, IL`、`Lyon, France`）。板子下次联网时用
[Open-Meteo](https://open-meteo.com/en/docs/geocoding-api) 查找，屏幕上会提示"城市已更新"
（或"没查到这个城市"），再打开设置页就能看到它找到的是哪里。不填城市时，`config_private.h` 里没写地点的板子
（比如网页安装的版本）会在联网后用 [ipapi.co](https://ipapi.co/) 按网络自动定位（这个服务能看到板子的公网
IP，和板子访问的其他网站一样）。时钟按保存这个页面的手机的时区走（页面从手机设置里读出来），因为网络运营商的
出口可能很远，甚至在另一个时区；这种情况下，天气改用手机时区所指的城市（`America/Chicago` → Chicago）。开了
VPN 或用某些手机热点时地点可能不准，这时在这里填的城市优先。
勾选**轻松地区**可以玩得快一点：一个地区登记任意 10 只宝可梦，下一个地区就开放，不用把普通和稀有的都登记齐
（之后再取消，已经开放的地区也不会关上）。
最后一栏 **Stack-chan 语音控制** 只有 Stack-chan 或其他小智语音设备才需要
（见 [Stack-chan / 小智](#stack-chan--小智可选)），没有就留空。这些信息只保存在板子上，
之后不会再显示（页面只标出哪几个 Wi-Fi 已经存过，以及找到的城市）。不改的项留空即可；填一个减号 `-` 会删掉
某个 Wi-Fi（填在它的名称里）、城市（回到默认地点或自动定位）或语音控制地址。

## 怎么玩

### 界面

在主屏幕上：

| 操作 | 打开 |
|---|---|
| 向**右**滑 | 图鉴：每个地区一张封面，继续滑换地区；点封面进入该地区的列表（上下滑翻页，点某只看详情） |
| 向**左**滑 | 活动菜单，五行：**农场**（底部有相册按钮）、**路线**、**道馆**、**趣玩**和**联盟杯** |
| 向**上**滑 | 宠物卡片：资料、**状态和技能**、奖章（左右滑翻页） |
| 向**下**滑 | 设置：时钟（24 小时制，或带 AM/PM 的 12 小时制）、温度单位（°C/°F）、声音（大声、中等、小声或关）、Wi-Fi、语言、备份（立即备份或恢复）、统计、屏幕亮度（三档） |
| 点顶部的**积分** | 商店（道具、蛋、装饰品） |
| **长按**宠物 | 送去农场，或放生 |

底部按钮：**喂食**（树果、糖果、药）、**玩耍**、**开关灯**（睡觉 / 起床）、**洗澡**（顺便清理便便）。

和宠物互动：点一下是摸摸它，来回划是抚摸，双击会让它跳一下，可以戳头或戳肚子，挠痒痒
（挠太多它会烦），拖着它走，画圈让它转圈。把板子倾斜，它会往低处走；屏幕朝下放，它会
睡觉；用力摇晃，它会头晕。

<table><tr><td align="center"><img src="docs/screenshots/zh/sleep.png" width="220" alt="主屏幕（夜里睡着了）"><br>主屏幕（夜里睡着了）</td><td align="center"><img src="docs/screenshots/zh/card.png" width="220" alt="宠物卡片"><br>宠物卡片</td><td align="center"><img src="docs/screenshots/zh/settings.png" width="220" alt="设置"><br>设置</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/zh/stats.png" width="220" alt="统计"><br>统计</td><td align="center"><img src="docs/screenshots/zh/standby.png" width="220" alt="待机时钟"><br>待机时钟</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/zh/activities.png" width="220" alt="活动（向左滑）"><br>活动（向左滑）</td></tr></table>

### 照顾

- 四项需求，每项 0 到 100：饱食、心情、精力、清洁。醒着时每分钟下降，睡着时慢很多。
  便便会拉低清洁。
- 任何一项降到 10 或以下，算一次**照顾失误**（每小时最多算一次）。便便有两坨以上、
  太胖，或者任何一项降到 20 或以下，都可能让它**生病**：要喂药，否则生病期间每 2 小时
  算一次失误。如果它醒着病了 10 分钟，会自己从背包里拿药吃。它从不花你的积分：背包里没有药，
  就会一直病着，等你喂药。
- 四项全部为 0 并持续一小时，会出现"逃走"按钮。
- **夜里：** 如果灯还开着，它会在 23:00 自己睡着，07:00 醒来。用 PWR 键关掉屏幕，它也会去睡；
  这时只有再按一下 PWR 键才能重新点亮，碰屏幕没反应，放在口袋里不会被蹭亮（如果是屏幕朝下关掉的，
  翻回正面也会亮）。
- **用电池时：** 5 分钟没人碰，屏幕会自己关掉，它也跟着去睡，和按了 PWR 键一样，
  所以你不在的时候它的状态基本不掉。要叫醒它就按 PWR 键。插着电时屏幕不会关，而是显示待机时钟。
- **自己照顾自己：** 插着电、10 分钟没人碰时，它会把低于 40 的需求补到 50，每分钟补一项，
  这段时间里也不会生病。整个过程是静默的：没有动画，没有声音，屏幕上还是待机时钟。这不算你的照顾。
- **性格**（孵化时随机，商店的薄荷能让它随机换一种新性格）：乖巧、贪吃、爱玩、爱干净、懒洋洋。某一项需求会掉得稍快，
  它喜欢的那种照顾效果也更好。

<table><tr><td align="center"><img src="docs/screenshots/zh/care_feed.png" width="220" alt="喂食"><br>喂食</td><td align="center"><img src="docs/screenshots/zh/care_bath.png" width="220" alt="洗澡"><br>洗澡</td><td align="center"><img src="docs/screenshots/zh/care_pat.png" width="220" alt="摸摸头"><br>摸摸头</td></tr></table>

### 成长

- 进化看**天数**，所有进化链都一样：第一次在第 3 天，第二次在第 5 天。每次照顾失误推迟
  2 小时，而且四项需求都要在 40 以上。时间到了会出现按钮，可以选择进化，也可以保持现在的
  样子。**进化药水**（100 积分）能省掉要等的天数，但四项需求仍要在 40 以上。
- **等级**跟着进化走：每个阶段在该进化的时候，正好升到这种宝可梦在正作里的进化等级（妙蛙种子
  16 级、妙蛙草 32 级）。最终形态或等着进化时，每 4 小时升 1 级，最高 100 级。等级奖章在 10、
  20、30 级。
- 最终形态满 **7 天**后它会想去农场养老（你可以选择再陪它一段时间）。之后它会住进**农场**，
  随时可以换回来；回忆录里会留一页，然后你可以开一个新蛋。
- **能力**（0-100，没有对战）：力量（力量药剂）让精力最多慢一半下降；速度（速度药剂）让
  心情最多慢一半下降；耐力在连续好好照顾时每 3 小时加 1（白天关屏也算，晚上睡觉和关灯时暂停），最多让生病的几率降低 60%。
  耐力药剂不卖：在主屏幕的草丛和趣玩的寻宝里得到，放在背包的“收获”页。
  在对战里，各自帮对应的种族能力：力量帮攻击，速度帮速度，耐力帮 HP 和防御。

<table><tr><td align="center"><img src="docs/screenshots/zh/abilities.png" width="220" alt="能力"><br>能力</td><td align="center"><img src="docs/screenshots/zh/medals.png" width="220" alt="奖章"><br>奖章</td></tr></table>

### 积分和商店

开局有 10 积分。基本照顾都是免费的。

- **对战**：路线、道馆和联盟杯里每赢一场都给积分，对手越强给得越多
  （见[路线](#路线)、[道馆](#道馆)和[联盟杯](#联盟杯)）。
- **走路步数**（用加速度计识别，关屏时也算，长按电源键关机后不算）：每 1000 步 1 分，
  每天最多 5 分；当天走满 1 万步再加 10 分。iPhone 也可以把自己的步数发过来（见
  [从 iPhone 同步步数](#从-iphone-同步步数)），取两边较多的那个。
- 集齐一个地区的图鉴：200 分、一顶皇冠，以及一个该地区的异色传说蛋。
- 每天 07:00 后农场有一点小收获。
- **家长加分**：家长用 iPhone 给孩子加分，奖励什么都行（做家务、读书、表现好），每天不设上限
  （见[家长用 iPhone 加分](#家长用-iphone-加分)）。

| 道具 | 积分 |
|---|---|
| 糖果（加心情和饱食，但会变胖） | 2 |
| 药 | 3 |
| 力量药剂 / 速度药剂 | 各 5 |
| 进化药水 | 100 |
| Mega石（联盟杯和趣玩里也有） | 150 |
| 薄荷（让伙伴随机换一种新性格） | 50 |
| 异色护符 | 50 |
| 闪光糖（让伙伴马上变成异色） | 500 |
| 普通蛋 / 稀有蛋 / 传说蛋 | 10 / 30 / 100 |
| 装饰品（蝴蝶结、小花、棒球帽、巫师帽、礼帽、皇冠） | 15-80 |

只有在没有搭档时才能开蛋。在商店里继续向左滑依次是背包、**收获**（[趣玩](#趣玩)得到的东西）、饰品，最后是积分本。

<table><tr><td align="center"><img src="docs/screenshots/zh/shop.png" width="220" alt="商店"><br>商店</td><td align="center"><img src="docs/screenshots/zh/bag.png" width="220" alt="背包"><br>背包</td><td align="center"><img src="docs/screenshots/zh/accessories.png" width="220" alt="装饰品"><br>装饰品</td></tr></table>

买东西会先问一下（是 / 否），[趣玩](#趣玩)里要花积分的动作也一样。

**积分本**在商店的最后一页（也可以点商店顶部的积分）：本周每天赚了（绿）和花了（橙）多少，从哪来（走路、冰球、家长加分、其他）、花在哪（商店、趣玩），还有上周的对比。每周一主屏会弹出上周积分小结。

<table><tr><td align="center"><img src="docs/screenshots/zh/shop_confirm.png" width="220" alt="买之前先确认"><br>买之前先确认</td><td align="center"><img src="docs/screenshots/zh/points_book.png" width="220" alt="积分本"><br>积分本</td></tr></table>

### 草丛彩蛋

主屏幕地上有时会有一丛草在晃，点一下就能找到藏在里面的东西。每天一个（两颗糖果、一颗药、
一瓶药剂或一个普通蛋），每周一个（从周一算起；稀有蛋、异色符或两瓶药剂：一瓶耐力药剂，再加一瓶力量或速度药剂，草丛闪蓝光），
每月一个（传说蛋、Mega石或进化药水，草丛闪金光）。同时有好几个时，先出最值钱的那个。
彩蛋不送积分。

<table><tr><td align="center"><img src="docs/screenshots/zh/grass.png" width="220" alt="晃动的草丛"><br>晃动的草丛</td></tr></table>

### 图鉴、农场和相册

- 9 个地区按顺序开放：上一个地区里所有普通和稀有的宝可梦都登记后，下一个地区才开放。
  蛋里只会孵出已开放地区的宝可梦。在 Wi-Fi 设置页勾选**轻松地区**后，一个地区登记任意 10 只，
  下一个地区就开放；之后再取消，已经开放的地区也不会关上。
- **农场**把你送过去的伙伴存在 SD 卡上。它们会以十分之一的速度继续长大（但不会进化），
  接回来时是健康的，偶尔还会走到主屏幕上来串门。农场里已有的种类不会再从蛋里孵出，也不会
  通过进化得到。农场里每种宝可梦只放一只：已经有了的话，同一种的另一只就送不进去（可以放生它）。
  在农场里点开一只宝可梦，点右边的爱心可以收藏它；在道馆和趣玩里挑宝可梦时，收藏的排在最前面。
- **相册**为每位离开的伙伴留一页，记录日期、等级、奖章和它离开的方式。
- 游戏进度每天**备份**到 SD 卡一次（不包括 Wi-Fi 信息）。在设置里点**备份**，可以随时存一份新的（**立即备份**），
  也可以把备份恢复回来（**恢复备份**），两种操作都会先问一下。
- **换一块板子：** 先在旧板子上点立即备份，再把它的 SD 卡插到新板子上（卡里还有农场和相册）。
  给新板子刷机，随便选一只初始宝可梦，连上 Wi-Fi 让时钟校准，然后点恢复备份。确认新板子没问题后，
  用网页安装器把旧板子清空，免得两块板子共用一份存档。

<table><tr><td align="center"><img src="docs/screenshots/zh/dex_cover.png" width="220" alt="地区封面"><br>地区封面</td><td align="center"><img src="docs/screenshots/zh/dex_locked.png" width="220" alt="未开放的地区"><br>未开放的地区</td><td align="center"><img src="docs/screenshots/zh/dex_grid.png" width="220" alt="地区列表"><br>地区列表</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/zh/dex_detail.png" width="220" alt="图鉴详情"><br>图鉴详情</td><td align="center"><img src="docs/screenshots/zh/farm.png" width="220" alt="农场"><br>农场</td><td align="center"><img src="docs/screenshots/zh/album.png" width="220" alt="相册"><br>相册</td></tr></table>

### 状态和技能

向上滑打开宠物卡片，第一页就是**状态页**：等级、属性、六项对战能力（HP、攻击、防御、特攻、特防、速度）、基因、训练值和亲密度，
还有它每场战斗里使用的**辅助招式**和**被动**（各一行）。点一行就能在这个种族在游戏里学得到的技能里换。
**技能圆盘**（联盟杯的奖品之一）可以让某一只宝可梦用上任意辅助招式或被动。在农场里点开一只宝可梦，
看到的是同一个页面。选择在道馆、联盟杯和路线里都有效。

<table><tr><td align="center"><img src="docs/battle/img/status/01-ficha-pet.png" width="220" alt="状态页"><br>状态页</td><td align="center"><img src="docs/battle/img/status/02-troca-habilidade.png" width="220" alt="更换辅助招式"><br>更换技能</td><td align="center"><img src="docs/battle/img/status/05-fazenda-pokemon.png" width="220" alt="农场里的宝可梦"><br>农场里的宝可梦</td></tr></table>

### 初始队伍和招募

一场战斗是三对三：你的伙伴加农场里的两只宝可梦。为了谁都不会没人可用，新存档的农场里会有**两只随机宝可梦**（每个存档一次），
路线胜利时打败的宝可梦还可能作为新成员**加入农场**，并有一小段庆祝动画（任意 7 天内最多招募 3 只）。

<table><tr><td align="center"><img src="docs/battle/img/team-celebracao-trio.png" width="220" alt="初始三只"><br>初始三只</td><td align="center"><img src="docs/battle/img/team-celebracao-recruta.png" width="220" alt="新成员加入农场"><br>新成员</td></tr></table>

### 路线

在主屏幕向左滑，点**路线**。每个已开放的地区有一条路线：**立刻打一场**（对手等级跟着你的队伍），或者打开 **AUTO**，
让伙伴和它的两只农场收藏宝可梦每 2 小时自己打一场（每天最多 12 场，每场耗 10 精力）。赢一场得积分和 +1 训练值
（每天最多 +6），还可能招募被打败的宝可梦。关机期间的战斗会在开机时按 RTC 补上，亮屏时弹出报告。
自动路线不会用到[趣玩](#趣玩)里的厨房料理。

<table><tr><td align="center"><img src="docs/sim/10-ruta-informe.png" width="220" alt="路线报告"><br>路线报告</td></tr></table>

### 联盟杯

在主屏幕向左滑，点**联盟杯**（菜单里的最后一行）。集齐一个地区的 8 枚徽章后开放：先四天王、再冠军，连打五场三对三，
每个地区每天一次。队伍的血量会带到下一场，中途不回血，倒下的宝可梦就一直倒下。赢下第五场得到一个**随机奖品**，
概率相同：传说蛋、Mega石、技能圆盘或异色护符（已经拿过护符的话，这一格变成异色蛋）。输了只消耗精力，
伙伴不会生病。

### 道馆

在主屏幕向左滑，点**道馆**。每个地区有 8 个道馆（共 72 个），有游戏里的馆主和徽章，
每位馆主带三只他在动画里用过的宝可梦。道馆是一场自动的**三对三对战**，对手是电脑，带回放（点一下加速，长按跳过）。

- 队伍是你的伙伴加上你从农场里挑的两只，三只一起上；亲密度高会加强辅助招式。
- 馆主的等级跟着你的队伍走：第一个道馆是队伍平均等级 +3，到第八个是 +10。赢了就拿到徽章；输了只消耗精力，
  伙伴不会受伤。
- 道馆随地区开放，按顺序打：要有前一个的徽章。每个道馆每天一次机会。
- 越往后的道馆越难：馆主的宝可梦基因更好、训练更多。
- 一个地区的第 2、4、6 枚徽章还送稀有蛋，第 8 枚送传说蛋。
- 集齐 8 枚徽章后开放这个地区的[联盟杯](#联盟杯)。

道馆列表也是徽章盒：左右滑换地区。

<table><tr><td align="center"><img src="docs/sim/03-gimnasio.png" width="220" alt="一个道馆"><br>一个道馆</td><td align="center"><img src="docs/sim/05-replay-005.png" width="220" alt="对战回放"><br>回放</td><td align="center"><img src="docs/sim/06-batalla-resultado.png" width="220" alt="结果"><br>结果</td></tr></table>

### 趣玩

在主屏幕向左滑，点**趣玩**（葡萄牙语叫 **Lazer**）。一共八种玩法，都要花积分。前四种按属性：伙伴属性对得上（而且醒着、
没生病、不太累）就由伙伴去；不然就从农场里挑一只属性对的去，所以收集不同属性的宝可梦很有用。
后四种任何宝可梦都能玩，每种**每天一次**。

| 玩法 | 花费 | 怎么玩 | 收获 |
|---|---|---|---|
| 果园（草、虫、地面、毒、妖精） | 每块地 8 分 | 3 块地，按真实时间长：种下、浇一次水（浇了 12 小时熟，不浇 24 小时），熟了收获 | 2–3 个果子 |
| 钓鱼（水、冰、龙） | 5 分 | 抛竿，浮漂沉下去时点屏幕收竿 | 鱼、珍珠，偶尔钓到水属性蛋 |
| 挖矿（岩石、钢、格斗、火） | 10 分 | 一直点石头直到敲开 | Mega石碎片（10 片合成 1 颗），有时是化石蛋 |
| 寻宝（一般、飞行、电、超能力、幽灵、恶） | 8 分 | 出门 1 小时，回来后领取 | 糖果、药、药剂、饰品，极少数时候是异色符 |
| **道场** | 15 分 | 选一只宝可梦（伙伴或农场里任何一只），再选攻击、防御或速度 | 该项训练值 +1（和路线共用每天 +6 的上限） |
| **问答** | 3 分 | "这是哪只宝可梦？"：五个剪影，每个四个名字可选（需要 SD 卡里的缩略图） | 每答对一个 2 分，五题全对再加 3 分 |
| **厨房** | 5 分 | 2 个同种果子 + 1 条鱼，做力量、守护或速度料理（+10%），或 1 个金果 + 1 条鱼的盛宴（全能力 +6%） | 料理加成你的队伍**做完后开打的下一场战斗**；联盟杯里五场都有效 |
| **野生动物园** | 15 分 | 每天一只已开放地区的普通野生宝可梦，点一下尝试 | 有 40-70%（按运气）的概率捉到并送进农场；任意 7 天内最多捉 2 只 |

趣玩**要花积分**（只有问答会返还一点）。收获靠**每日运气**：每天要么普通（40%）、要么好运（40%，每种玩法多收获 1 个）、
要么大吉（20%，稀有东西的概率翻倍），一整天不变，重启后也一样，它还会改变野生动物园的捕获概率。

- **果子**加训练值：力量果、耐力果、速度果各 +3，金果三项都 +3、心情加满。每只宝可梦每天最多 3 个
  果子能加能力（再吃只是填饱肚子）。训练值对战斗有帮助；农场里的宝可梦也能吃（在农场点开它，
  上面一排果子点一下就喂），因为道馆队友用的是它们自己的训练值。
- **鱼**能吃得很饱，**珍珠**让它特别开心。有鱼和果子时，主屏的**喂食**菜单会多一排，可以直接喂。
- 伙伴出门寻宝时，主屏幕上会挂一块牌子，写着还要多少分钟回来。

<table><tr><td align="center"><img src="docs/battle/img/lz-menu.png" width="220" alt="趣玩"><br>趣玩</td><td align="center"><img src="docs/battle/img/lz-dojo2.png" width="220" alt="道场"><br>道场</td><td align="center"><img src="docs/battle/img/lz-quiz4.png" width="220" alt="问答"><br>问答</td></tr></table>

<table><tr><td align="center"><img src="docs/battle/img/lz-cook1.png" width="220" alt="厨房"><br>厨房</td><td align="center"><img src="docs/battle/img/lz-safari2.png" width="220" alt="野生动物园"><br>野生动物园</td></tr></table>

### 超级进化

在背包里用一颗**Mega石**：PMD SpriteCollab 里有超级进化素材的 41 种宝可梦（喷火龙 X、
超梦 Y、耿鬼、路卡利欧、烈空坐……）会超级进化 24 小时，然后变回来。这期间，送去农场的
宝可梦会保持超级进化形态，选进道馆队伍时也一样。伙伴没有超级进化时，
背包里的Mega石是灰的，点不了。素材是 SD 卡里的 `mons/mNNN.bin`（`tools/pack_pmd.py mega` 生成）。
正作里的一些超级进化（比如水箭龟、喷火龙 Y）因为还没有像素图，暂时没有；
网站的指南里列出了所有能超级进化的宝可梦。

### 从 iPhone 同步步数

板子可以读取 iPhone「健康」里当天的步数（板子留在家里时很有用）。板子要连着家里的 Wi-Fi，
并且插着电，或者用电池时醒着（屏幕亮着：先按一下电源键；屏幕自己关掉后会断网省电），手机在同一个网络。配对码在统计页（设置 → 统计 →「手机步数配对码」）。

在「快捷指令」App 里：自动化 → 新建自动化 → **特定时间**（比如每天 21:00）→ 立即运行，
加上这些操作：

1. **查找健康样本**：类型是**步数**，开始日期是**今天**。
2. **计算统计数据**：健康样本的**总和**。
3. **获取 URL 内容**：`http://tamapoke.local/steps?n=` + 总和 + `&k=` + 你的配对码。

第一次运行时 iOS 会问是否允许访问本地网络，选允许。手机锁屏时读不到健康数据，所以选一个
手机平时在用的时间（也可以手动点一下运行）。板子取手机和自己计步中较多的那个，不会重复算。

### 从 iPhone 记录冰球练习

再做一个快捷指令，练完冰球（SuperDeker 或别的都行）报一下练了几分钟：**每 5 分钟 1 分，每天最多 6 分**。
一天练几次会累计，主屏会显示今天练了多少分钟、得了几分，积分本里也有「冰球」一项。快捷指令放在
家长的手机上，积分才可靠。

在「快捷指令」App 里新建一个快捷指令，加上这些操作：

1. **请求输入**：类型选**数字**，提示写「练了几分钟冰球？」。
2. **获取 URL 内容**：`http://tamapoke.local/hockey?min=` + 提供的输入 + `&k=` + 你的配对码（和步数用同一个）。
3. **显示结果**（可选）：板子会回复 `{"ok":true,"min":15}`。

条件和同步步数一样：板子插着电或者醒着，手机连着家里的 Wi-Fi。

### 家长用 iPhone 加分

第三个快捷指令让家长给孩子加分，奖励什么都行（做家务、读书、表现好）：**每次 0 到 100 分，每天不设上限**。
板子会亮屏，显示「家长加分」和分数，积分本里也有「家长」一项。快捷指令放在家长的手机上。

在「快捷指令」App 里新建一个快捷指令，加上这些操作：

1. **请求输入**：类型选**数字**，提示写「加几分？（1-10）」。
2. **获取 URL 内容**：`http://tamapoke.local/reward?pts=` + 提供的输入 + `&k=` + 你的配对码（和步数用同一个）。
3. **显示结果**（可选）：板子会回复 `{"ok":true,"pts":5}`。

条件和同步步数一样：板子插着电或者醒着，手机和板子连着同一个 Wi-Fi。

### 环境和电源

- 天气来自 Open-Meteo：插电时每小时更新一次，用电池时每 3 小时一次（00:00 到 06:00 不更新）。
  雨、雪、雾、雷暴会显示在屏幕上，并按宠物的属性影响心情；日出日落决定白天和黑夜。
- 季节、节日（元旦、春节、元宵、情人节、复活节、母亲节、父亲节、端午、加拿大国庆、中秋、
  感恩节、万圣节、圣诞节）和生日（通过串口用 `BDAY 月 日` 设置）。
- **待机时钟：** 插着电、90 秒没人碰时，屏幕会显示大时钟，以及日期和天气。
- 开机时和之后每小时通过网络校准时间。

<table><tr><td align="center"><img src="docs/screenshots/zh/scene_snow_night.png" width="220" alt="雪夜"><br>雪夜</td><td align="center"><img src="docs/screenshots/zh/scene_christmas.png" width="220" alt="圣诞节"><br>圣诞节</td><td align="center"><img src="docs/screenshots/zh/scene_halloween.png" width="220" alt="万圣节"><br>万圣节</td></tr></table>

### Stack-chan / 小智（可选）

板子不直接和机器人或大模型说话：Stack-chan（以及其他小智设备）背后是小智语音服务，
小智给每个智能体开了一个 MCP 接入点，外部工具可以连进去。在语音助手 App 的 MCP 页面复制
这个地址（形如 `wss://api.xiaozhi.me/mcp/?token=...`），填到 Wi-Fi 设置页的
**Stack-chan 语音控制**一栏。智能体用哪个大模型（千问、DeepSeek……）都没有关系。

保存了这个地址并插着 USB 电源时，板子会一直在线，作为 MCP 服务器。小智的智能体
（比如 Stack-chan 上的）可以查看宠物状态，喂食、陪玩、洗澡、哄睡或叫醒，喂糖果或药，
查询积分和图鉴进度，买便宜的道具，以及列出农场里的宝可梦。

## 开发

```bash
./test/run_tests.sh            # 电脑上跑的 C++ 测试
python3 test/test_tools.py     # 程序和工具的检查
python3 tools/test_i18n_formats.py
```

- 电脑模拟器：[`sim/`](sim/README.md) 在电脑上运行真正的固件代码（SDL2 窗口，鼠标当触摸，串口控制台一样），
  还能截图，不用板子也能检查界面。Windows 上用 MSYS2 UCRT64：`cmake -S sim -B sim/build -G Ninja`，
  再 `cmake --build sim/build`。[`docs/sim/`](docs/sim) 里当前游戏的截图就是它生成的。

- 中日韩字库：`tools/make_zh_font.py` 用 U8g2 仓库（`tools/font/bdf`）里的文泉驿 BDF 文件
  生成 `zhfont.h`，只保留实际会显示的字。新增中文、日文或韩文文字后要重新运行。
- 地区图片：`tools/make_regions.py` 根据 `tools/assets/regions_source.png` 生成 `regions.h`
  和背景文件 `bgN.bin`。
- 图鉴数据：由 PokéAPI 生成（`tools/gen_dex*.py`）。
- 调试用的串口控制台，波特率 115200，比如 `HEALTH`、`STATS`、`SHOT`（截屏）、`WX`。
- 发布前，`tools/privacy_check.py` 会检查要上传的内容里有没有 `config_private.h` 里的值，以及
  本地可选的 `.privacy_denylist` 里的词。它可以作为 `pre-push` 钩子自动运行。
- 网站：`website/` 是一个 Next.js 静态站点（`npm ci && npm run build`，产物在 `website/out`）。
  Website 工作流会把它和安装页（`web/`）一起发布到 GitHub Pages。网站里的锦标赛用的是
  `sport.h` 的移植版：改了 `sport.h` 之后，运行 `bash website/scripts/check-sport.sh` 核对两边是否一致。
- 只改 `website/`、`web/`、`docs/` 或 Markdown 文件的提交不会触发 CI。

## 致谢

- 原项目：[socquique/TamaPoke](https://github.com/socquique/TamaPoke)，作者 Quique Tortosa
  及其他贡献者。
- 精灵图：[PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)（CC BY-NC 4.0，
  每张图的作者见其 `tracker.json`）。
- 宝可梦数据和名字：[PokéAPI](https://pokeapi.co)。
- 中日韩字体：文泉驿点阵宋体，取自 [U8g2](https://github.com/olikraus/u8g2) 仓库。
- 其他语言的徽章名：WikiDex、Poképédia、PokéWiki、Pokémon Central Wiki、韩文宝可梦维基（Fandom）和 Bulbapedia。
- 天气数据由 [Open-Meteo.com](https://open-meteo.com/) 提供（CC BY 4.0）。
- 库：Arduino_GFX（moononournation）、SensorLib 和 XPowersLib（Lewis He）、U8g2（olikraus）、
  ArduinoJson（Benoît Blanchon）、WebSockets（Markus Sattler）。
- 地区风景图：为本分叉用 AI 生成。

## 许可

- 代码：CC BY-NC-SA 4.0，见 [LICENSE](LICENSE)，和原项目 v1.22 起用的许可相同：可以分享、修改、
  自己做板子，但不能出售代码或运行它的设备，修改后的版本也要用这个许可。本分叉以前发布的版本是 MIT，
  仍然是 MIT；来自原项目 v1.18（MIT）的部分也一样。
- 精灵图（`tools/sdcard/mons`）：CC BY-NC 4.0，来自 PMD SpriteCollab，不可商用。
- 原项目在 MakerWorld 上的 3D 外壳：CC BY-NC-SA。网站上的 3D 模型
  （`website/public/models/tamapoke_case.glb`）由它制作，采用同样的许可，见
  [website/case3d](website/case3d/README.md)。
- 宝可梦的名字和角色归其权利人所有。
