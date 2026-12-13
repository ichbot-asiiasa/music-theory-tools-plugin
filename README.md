# Music Theory Tools — VST3 / AU plugin

[中文](#中文) · [English](#english)

---

## 中文

把 12 个音乐理论小工具（五度圈、和弦排列、重配和声、负和声、调式、终止式、欧几里得节奏、摇摆律动、音程听辨等）装进一个乐器插件，在 DAW 里直接用。

### 功能
- **格式**：Windows VST3、macOS VST3 + AU、Linux VST3，以及各平台的独立运行版。
- **界面**：中文 / English 一键切换（顶栏右上），顶栏下拉菜单切换工具。
- **MIDI 输出**：工具里每个音符都会作为 MIDI 发给宿主，可以录进轨道，或驱动你自己的钢琴、合成器。
  旋律音默认走第 1 通道，鼓（kick 36 / snare 38 / hat 42）走第 10 通道，可在宿主的插件参数里修改。
- **内置音色**：插件自带一个电钢琴风格的合成器和鼓声，直接输出音频到 DAW。顶栏可开关、调音量。
- 工程保存时会记住当前工具、语言和设置。

### 下载编译好的插件
1. 把这个文件夹推送到你自己的 GitHub 仓库。
2. 打开仓库的 **Actions** 页面，等 “Build plugin” 跑完（约 10–20 分钟）。
3. 在该次运行页面底部的 **Artifacts** 下载 `MusicTheoryTools-Windows` / `-macOS` / `-Linux`。
4. 打一个 `v1.0.0` 这样的标签推送上去，会自动生成 Release 并附上三个平台的压缩包。

### 安装
| 系统 | 放到哪里 |
|---|---|
| Windows | `Music Theory Tools.vst3` 整个文件夹复制到 `C:\Program Files\Common Files\VST3\` |
| macOS | `.vst3` 放到 `~/Library/Audio/Plug-Ins/VST3/`，`.component` 放到 `~/Library/Audio/Plug-Ins/Components/` |
| Linux | `.vst3` 放到 `~/.vst3/` |

然后在 DAW 里重新扫描插件，作为**乐器**插入。

**注意**
- Windows 需要 Microsoft Edge WebView2 运行库（Windows 10/11 一般已自带）。
- macOS 版没有经过 Apple 公证。第一次加载如被拦截，在终端执行：
  `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Music Theory Tools.vst3"`（AU 同理）。
- 想用 MIDI 输出驱动别的音源：在 DAW 里把另一条乐器轨的 MIDI 输入设为本插件（FL Studio、Reaper、Bitwig、Cubase 等支持；Logic 不支持乐器插件输出 MIDI）。
- 欧几里得节奏、摇摆律动的循环靠插件网页里的音频时钟计时。如果声卡被 DAW 以独占模式（如 ASIO 独占）占用导致网页无法发声，循环可能不走；单次播放的和弦不受影响。

### 自己编译
需要 CMake 3.22+，以及 Visual Studio 2022（Windows）/ Xcode（macOS）/ GCC + 依赖包（Linux，见 `.github/workflows/build.yml`）。
```
cmake -B build
cmake --build build --config Release
```
Windows 另需 WebView2 SDK：`nuget install Microsoft.Web.WebView2 -OutputDirectory C:\nuget`，配置时加 `-DJUCE_WEBVIEW2_PACKAGE_LOCATION=C:\nuget`。

### 目录
- `Source/`：插件 C++ 代码（JUCE）。`SimpleSynth.h` 是内置音色。
- `web/zh/`、`web/en/`：12 个工具的中文、英文页面。
- `web/bridge.js`：顶栏 + 把网页里的音符转成 MIDI 送给插件。
- `web/tone.js`：Tone.js 14.8.49（打包在插件内，不需要联网）。

---

## English

Twelve music-theory tools (circle of fifths, voicings, reharmonization, negative harmony, modes, cadences, Euclidean rhythms, swing, interval ear training and more) in one instrument plugin for your DAW.

### Features
- **Formats**: VST3 on Windows, macOS and Linux, AU on macOS, plus a standalone app.
- **Interface**: switch between 中文 and English in the top bar; pick a tool from the drop-down.
- **MIDI out**: every note the tools play is sent to the host as MIDI, so you can record it or drive your own instruments. Melodic notes use channel 1, drums (kick 36 / snare 38 / hat 42) use channel 10; both are plugin parameters.
- **Built-in sound**: an electric-piano-style synth and drum sounds render straight into the DAW. Toggle it and set the volume in the top bar.
- The current tool, language and settings are saved with your project.

### Getting the built plugin
1. Push this folder to a GitHub repository of your own.
2. Open **Actions** and wait for “Build plugin” to finish (about 10–20 minutes).
3. Download `MusicTheoryTools-Windows` / `-macOS` / `-Linux` from **Artifacts** at the bottom of the run.
4. Push a tag such as `v1.0.0` to get a Release with all three zips attached.

### Installing
| System | Where |
|---|---|
| Windows | copy the whole `Music Theory Tools.vst3` folder to `C:\Program Files\Common Files\VST3\` |
| macOS | `.vst3` → `~/Library/Audio/Plug-Ins/VST3/`, `.component` → `~/Library/Audio/Plug-Ins/Components/` |
| Linux | `.vst3` → `~/.vst3/` |

Rescan plugins in your DAW and insert it as an **instrument**.

**Notes**
- Windows needs the Microsoft Edge WebView2 Runtime (included with Windows 10/11).
- The macOS build is not notarized. If it is blocked, run
  `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"Music Theory Tools.vst3"` (same for the AU).
- To drive another instrument, set that track's MIDI input to this plugin (FL Studio, Reaper, Bitwig, Cubase and others support it; Logic doesn't take MIDI out of instrument plugins).
- Euclid Rhythm and Groove Swing loops are clocked by the web view's audio clock. If the DAW holds the sound card exclusively (e.g. exclusive ASIO) and the web view can't open audio, those loops may not run; one-shot chords are unaffected.

### Building yourself
CMake 3.22+ and Visual Studio 2022 (Windows) / Xcode (macOS) / GCC plus packages (Linux, see `.github/workflows/build.yml`).
```
cmake -B build
cmake --build build --config Release
```
On Windows also get the WebView2 SDK: `nuget install Microsoft.Web.WebView2 -OutputDirectory C:\nuget` and configure with `-DJUCE_WEBVIEW2_PACKAGE_LOCATION=C:\nuget`.

---

## Licenses / 许可证
- The 12 tools are adapted from [Emocute/music-theory-tools](https://github.com/Emocute/music-theory-tools) (MIT, © 2026 Emocute Lab), translated to Chinese and English. See `web/LICENSE-original-tools.txt`.
- Tone.js — MIT, © Yotam Mann. See `web/LICENSE-tone.txt`.
- The plugin is built with [JUCE](https://juce.com) 8, which is licensed under AGPLv3 or a commercial JUCE licence. Distributing this plugin under JUCE's free terms means the plugin source must be shared under AGPLv3. Selling it closed-source needs a JUCE commercial licence.
- 12 个工具改编自 Emocute/music-theory-tools（MIT 许可证），本项目做了中英文翻译。插件基于 JUCE 8：免费使用需遵守 AGPLv3（分发时须公开源码）；闭源商用需购买 JUCE 商业许可。
