# THOR — Strong Tones Academy（VST3 開發專案）

**目標環境：Windows 10 x64 / Cubase 16 / VST3**  
**技術：C++17 / JUCE 8.0.6 / CMake**

## 品牌與介面

- 品牌：STRONG TONES ACADEMY（STA）
- 產品：THOR — Modern Metal Amplifier
- 視覺：未來科技、深色鈦金屬、冰藍色能量光效、北歐符文與雷神主題
- 可調整尺寸的 GUI
- GUI 概念圖：`Assets/THOR_STA_GUI_Concept_V2.png`

## 功能範圍（目前原型）

- VST3 / Standalone 插件目標
- Mono / Stereo 音訊輸入輸出
- Input / Output 增益
- 三組獨立 Boost：Drive / Tone / Level / On-Off
- Compressor：Threshold / Ratio / Attack / Release / Mix / Output / On-Off
- 高增益多級軟削波前級原型
- Gain / Low / Mid / High / Presence / Master
- Cabinet Filter 開關
- DAW 參數狀態儲存

## 重要：目前不是已編譯的 VST3 安裝檔

這個交付物是**更新後的 JUCE/C++ 原始碼專案與 Windows 編譯腳本**。此執行環境是 Linux，沒有 Windows x64 的 MSVC 編譯器，也沒有預先安裝 JUCE，因此無法在此處產生或驗證可供 Windows Cubase 16 載入的 `.vst3` 二進位檔。不得將本專案 ZIP 誤認為已安裝插件。

此外，目前 DSP 仍屬功能原型：
- Amp 是多級非線性軟削波近似，不是實體 5150 電路的元件級建模。
- Cabinet 尚未實作 IR 卷積／IR 瀏覽器；目前僅有簡化濾波開關。
- 尚未完成正式音色校準、Oversampling 訊號路徑、CPU／延遲測試與 Cubase 16 驗證。

## Windows 10 x64 編譯方式

### 必要軟體

1. Visual Studio 2022，安裝「使用 C++ 的桌面開發」工作負載。
2. CMake 3.22 或更新版本。
3. Git for Windows。
4. 首次編譯時可連線下載 JUCE 8.0.6。

### 編譯

在 Windows 電腦解壓縮專案，雙擊 `scripts\build_windows10_x64.bat`，或在專案資料夾執行：

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target THOR_VST3
```

成功後檢查：

```text
build\THOR_artefacts\Release\VST3\THOR.vst3
```

將產生的 `THOR.vst3` 複製到：

```text
C:\Program Files\Common Files\VST3\
```

重新啟動 Cubase 16，執行外掛掃描。

## 下一階段正式化工作

1. 實作真正的 Cabinet IR 載入與卷積。
2. 改善 Amp 前級／Tone Stack／Power Amp 的 DSP 與 Oversampling。
3. 加入可管理的 Preset 系統與完整參數自動化測試。
4. 加入 Input / Output 即時電平表、剪波指示與 GUI 音量顯示。
5. 在 Windows 10 x64 + Cubase 16 完成編譯、掃描、載入、播放、專案重開及狀態還原測試。
