# Crystal Descent 水晶坠井

面向 TrimUI Brick / NextUI 的原创纵向下行街机游戏。沿洞穴不断向下移动，在平台之间寻找落脚点，避开尖刺和顶部岩壁。玩法受 NS-SHAFT 启发，画面、音效和音乐为本项目绘制与合成。

## 先试玩

双击 `preview/index.html`。使用左右方向键或 A / D 移动，按下方向键或 S 穿过脚下平台。上下键选择菜单，Enter / 空格确认，Esc / P 暂停或返回。也可以使用画面下方的触屏按钮。浏览器通常要先有一次点击或按键才允许播放声音。

如需单个可离线打开的 HTML 文件，运行 `node scripts/build-preview.cjs`，输出位于 `build/CrystalDescent-preview.html`。

## 上传 GitHub 并编译

1. 新建一个独立仓库，例如 `CrystalDescent`。
2. 解压项目，把项目内的文件和文件夹上传到仓库根目录。根目录应直接看到 `Makefile`、`src`、`assets`、`pak`、`scripts`、`tests`、`preview` 和 `.github`。
3. 确认 `.github/workflows/build-nextui.yml` 已上传。若网页上传时遗漏隐藏目录，可在仓库中选择 Add file → Create new file，文件名填完整的 `.github/workflows/build-nextui.yml`，再粘贴项目中该文件的内容。
4. 提交后打开 Actions → Build Crystal Descent，等待绿色勾。工作流先测试，再编译桌面版和 tg5040 掌机版。
5. 打开运行详情，在 Artifacts 下载 `CrystalDescent-NextUI`。解压下载包后，再解压里面的 `CrystalDescent-NextUI.zip`。

## 安装到 NextUI

将解压所得的 `Tools` 文件夹合并复制到 SD 卡对应位置。保留目录结构和已有文件。应得到下面的结构。

```text
Tools/tg5040/
  Crystal Descent.pak/
    launch.sh
    crystal-descent
    assets/sounds/
      select.wav
      land.wav
      hurt.wav
      spring.wav
      break.wav
      crash.wav
      start.wav
      music.wav
  .media/
    Crystal Descent.png
```

在 NextUI 的 Tools 中启动 Crystal Descent。封面在 `.media` 中，复制时注意隐藏文件夹也要保留。音频文件必须随 pak 一起复制。若启动失败，检查 NextUI 日志目录中的 `Crystal Descent.txt`。

## 主路线与下落

地图会组合竖直井道、斜向走廊、折返和随机转向区段。平台位置、宽度、层距和可选分岔会变化。金色箭头提示下一层主路线的方向，向下箭头表示可以直接穿落。先移动到合适位置，再按下方向键穿过平台。也可以从平台边缘走下去。

主路线包含普通、崩塌和传送平台。外侧分岔可以出现尖刺、弹簧和其他平台。生成器会给主路线的落点和出口预留空间。

快速下落时镜头会跟随角色。连续下落达到 320 像素时扣 1 格生命，此后每多下落 160 像素再扣 1 格。落到任意平台后重置距离。受过下落伤害的这次落地不会恢复生命。底部警示条会在接近危险距离时显示。顶部岩壁仍会在停留过久时扣除生命。

地图初速为简单 50、普通 68、困难 86 像素/秒。每增加 6 层，速度增加 6 像素/秒，上限为 160 像素/秒。

## 掌机操作

| 操作 | TrimUI Brick | 电脑 |
|---|---|---|
| 左右移动 / 菜单上下选择 | 方向键 | 方向键 / WASD |
| 穿过脚下平台 | 方向键下 | S / ↓ |
| 确认 | A / START | 回车 / 空格 |
| 暂停 / 返回 | B / SELECT / MENU | P / Esc |
| 退出游戏 | 任意菜单选 EXIT，或标题菜单按 B | Q |

## 统一菜单（本合集 5 款游戏一致）

标题、暂停、结算与帮助界面使用同一套面板几何和固定槽位：第一项是主操作（START / RESUME / RETRY），随后是 SOUND ON/OFF、MUSIC ON/OFF，之后是游戏相关的次操作（本作标题菜单还有 DIFFICULTY 与 HOW TO PLAY），**最后一项固定为 EXIT**，可直接退出游戏回到 NextUI。方向键上下移动光标，A / START 确认，B / SELECT / MENU 返回；在标题菜单按 B 也会退出。菜单面板、行位置、标签、底部提示与按键映射由 `src/brick_menu.h` 统一定义；菜单不再画顶部横线，底部 `A SELECT  B BACK` 在页脚区居中，距上方横线的间距与距面板底部的间距相同。

顶部显示当前深度、生命和最高深度。普通平台落地可恢复一格生命。橙色平台短时间后崩塌，紫色平台会传送角色，绿色弹簧平台会弹起角色。尖刺、顶部岩壁和过长的连续下落都会扣除生命。生命耗尽会结束游戏。死亡闪光和粒子结束后才显示结算菜单。标题菜单可调整难度、音效和音乐，最高纪录按难度分别保存。

## 开发和素材

桌面编译需要 C99 编译器、Make、SDL2 开发库和 pkg-config。素材检查与浏览器规则测试需要 Node.js。

```sh
make test
make test-assets
make desktop
./build/crystal-descent
```

像素场景、角色和平台在 `src/visual.c` 中绘制。声音和封面由 `scripts/generate-assets.cjs` 生成。运行 `make assets` 可重新生成，已生成的素材随项目提供。

本地交叉编译可在安装并启动 Docker Desktop 后运行 `powershell -ExecutionPolicy Bypass -File .\scripts\build-nextui.ps1`。工作流使用 [tg5040 工具链](https://github.com/LoveRetro/tg5040-toolchain)。

## 验证范围

GitHub Actions 包含 C 规则测试、浏览器规则测试、素材格式检查和 SDL2 桌面冒烟测试。规则测试使用 100 个随机种子和三档难度，模拟移动与穿落至深度 160，检查是否能无伤到达。浏览器测试还检查路线方向和分岔的多样性。最终掌机画面、按键和声音仍需在 TrimUI Brick 上验证。
