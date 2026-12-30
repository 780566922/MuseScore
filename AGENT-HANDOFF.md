# AGENT-HANDOFF — MuseScore 安卓桌面版移植工程

> 本文档写给接手的 AI Agent。读完即可直接在 `/Users/youwei/WorkBuddy/2026-10-11-09-26-54/MuseScore-Android/` 继续开发。
> 项目背景与历史决策的细节记录在 `/Users/youwei/WorkBuddy/2026-10-11-09-26-54/.workbuddy/memory/`（MEMORY.md + 2026-*.md 日志），遇到疑问先查那里。

## 一、项目目标（用户原话）

把 MuseScore 硬移植到安卓平板/手机：**打开软件即桌面端全屏最大化状态**，类似"安卓平板上运行的 WPS 电脑版、剪映电脑版"：

- 顶部一行完整菜单栏（文件/编辑/视图/添加/格式/工具/插件/帮助/诊断），操作逻辑与 Windows/Linux 桌面一致；
- 完整桌面工具栏、面板、谱面、状态栏；
- 第一版默认键鼠输入，触屏输入（TouchNotePad/touchnoteinputmodel）代码保留在构建中但未实例化，留作第二阶段材料；
- **所有功能都要正常**（保存、打开、导出、播放、打印等）。

## 二、工程位置与环境

| 项 | 值 |
|---|---|
| 工程（git 仓库） | `/Users/youwei/WorkBuddy/2026-10-11-09-26-54/MuseScore-Android/` |
| 分支 | `feat/android`（基于上游 fork `780566922/MuseScore`，remote 名为 `fork`） |
| 构建目录 | `MuseScore-Android/build.android/` |
| Qt | `/Users/youwei/Qt/6.10.2/android`（Qt 6.10.2 android arm64） |
| SDK | `/Users/youwei/Android/sdk`（platform-tools 在其中，adb 需加 PATH） |
| NDK | `/Users/youwei/Android/sdk/ndk/27.2.12479018` |
| 签名 keystore | `~/.android/musescore-android.jks`（alias `musescore`，密码 `musescore2026`，配置在 `build.android/src/app/android-build/build.gradle` 的 signingConfigs.debug） |
| 交付 APK | `build.android/src/app/android-build/build/outputs/apk/debug/android-build-debug.apk`，工作区根目录有一份拷贝 `MuseScore-Android-arm64-debug.apk` |
| 包名 | `org.musescore.studio.android`，入口 `org.qtproject.qt.android.bindings.QtActivity` |
| macOS 桌面构建（另一条线） | 参见工作区根目录 `musescore-build-setup.md`，交付 `applebuild/mscore.app` |

## 三、构建 → 部署 → 真机测试（核心循环）

```bash
cd /Users/youwei/WorkBuddy/2026-10-11-09-26-54/MuseScore-Android/build.android
ninja MuseScoreStudio          # 编 native .so（改 CMake 后 ninja 会自动重新 configure）
cd src/app/android-build
cp ../libMuseScoreStudio_arm64-v8a.so libs/arm64-v8a/   # 关键！见下方陷阱
./gradlew assembleDebug
cd /Users/youwei/WorkBuddy/2026-10-11-09-26-54
./.workbuddy-tmp/install_pad.sh   # 推送并安装到平板，自动处理 ColorOS 安装确认
```

**致命陷阱**：Gradle `jniLibs.srcDirs = ['libs']` 指向 `android-build/libs/`。每次 `ninja MuseScoreStudio` 后**必须**手动拷贝新 `.so` 到 `android-build/libs/arm64-v8a/` 再 `gradlew assembleDebug`，否则 APK 打包的是旧库——改了代码没生效先查这里。

### 真机（一加平板 OPD2513，Android 16，ColorOS）

- adb 地址：`192.168.112.67:5555`（无线），先 `adb connect`；platform-tools 不在默认 PATH，要 `export PATH="$PATH:$HOME/Android/sdk/platform-tools:$PATH"`。
- 屏幕横屏 3392x2400、竖屏 2400x3392（adb input 坐标按当前朝向）。
- 锁屏密码：962464（用户授权用于自动化测试解锁）。
- 应用日志（业务日志，比 logcat 好用）：
  ```bash
  LOG=$(adb -s $D shell run-as org.musescore.studio.android ls files/logs | tail -1)
  adb -s $D shell run-as org.musescore.studio.android cat "files/logs/$LOG" | tail -30
  ```
- 崩溃检查：`adb -s $D logcat -b crash -d`。
- 截图：`adb -s $D shell screencap -p /sdcard/s.png && adb -s $D pull /sdcard/s.png <本地>`（放 `.workbuddy-tmp/`，用完删）。**注意**：放 `/sdcard/` 下的 png 会被 MediaStore 索引并出现在相册里；截图直接 `adb exec-out screencap -p > 本地文件`，别落 `/sdcard`。已删的媒体文件也要 `content delete --uri content://media/external/file --where "_id=..."` 清掉 MediaStore 行，否则相册里仍会留影子。
- 菜单栏触控坐标参考（横屏）：文件菜单 `tap 90 125`，导出项 `tap 200 1059`。SAF 选择器导航：文件 tab `1760 250`、全部文件 `1695 911`。

## 四、已完成（均已真机验证）

1. **桌面硬移植**：安卓 Main.qml 复用桌面 WindowContent + AppMenuBar；窄屏菜单栏可横向滚动（Flickable）。
2. **中文界面**：`MUSE_MODULE_LANGUAGES ON`，lrelease 打包 zh_CN/HK/TW 的 .qm，首启解压到应用 files/share/MuseScore/locale，跟随系统语言。
3. **弹窗旋转跟随**：DialogView 监听主窗口尺寸/屏幕变化重定位（commit 372baff06a）。
4. **旋转/隐藏弹窗 SIGSEGV**：InteractiveProvider::onClose 未注册对象保护（commit 372baff06a）。
5. **KDDockWidgets 面板拖拽重入崩溃**：StateDragging 空指针防御（commit 743aac6d85）。
6. **播放无声**：DriverMode 回调线程补 `async::processMessages()`，prepareToPlay promise 得以执行（commit 1b5cdd7aa1，最后一条已提交记录）。
7. **欢迎向导末页**：Android 落在 musescore://home 而非英文 Learn stub（未提交）。
8. **导出模块**：SetupConfigure.cmake 安卓块开启 `MUE_BUILD_IMPEXP_IMAGESEXPORT_MODULE`、`MUE_BUILD_IMPEXP_AUDIOEXPORT_MODULE`；导出对话框有 PDF/PNG/SVG/MP3/WAV/OGG/FLAC/AAC/MIDI/MusicXML（未提交）。
9. **SAF 保存/打开/导出全链路**（未提交，详见下节）：
   - 保存：SAF 选位置 → 建私有暂存 `files/saf_staging/<名>.mscz` → 正常保存 → `commitAndroidSafSave` 经 openOutputStream 写回目标 URI（保存流程在 projectactionscontroller.cpp，导出在 exportprojectscenario.cpp:244）。
   - 打开：staged 到 `files/saf_open/<名>.mscz`，读取顺序 = 直读外部真实路径 → 同名 MediaStore 项 → SAF 流。
   - `MANAGE_EXTERNAL_STORAGE` 权限 + 失败时自动跳系统设置（见踩坑 5）。
   - 实测：保存→重开、外部传入《烤马铃薯.mscz》打开、导出 PNG 落盘，全部通过。
10. **音频导出（WAV/MP3/OGG/FLAC/AAC）修复**（2026-12-30 追加，已真机验证）：
   - 现象：导出 WAV 弹「写入文件 xxx.wav 时出错」，Download 里只留下 0 字节 `.wave`。
   - 根因：`SetupConfigure.cmake` 的 `APP-ANDROID` 块里 `MUSE_MODULE_AUDIO_EXPORT OFF`，`EnginePlayback::saveSoundTrack` 直接返回 `DisabledAudioExport`。已改为 ON（同时启用 lame/opusenc/flac/fdk-aac）。
   - fdk-aac 2.0.3 `libSBRdec/src/lpp_tran.cpp` 在 __ANDROID__ 下 include `<log/log.h>` / 调 `android_errorWriteLog`，NDK r27 已删除 → 条件改为 `defined(__ANDROID__) && __ANDROID_API__ < 30`。
   - ColorOS 自带的保存位置选择器（`com.oplus.filemanager.picker`）会把扩展名按自己的映射改写：`.wav`→`.wave`、`.ogg`→`.vorbis`（PDF 正常）。`androidStageSaveUri` 检测到后缀不符时本来就改用 MediaStore 重建正确命名的文档，现已改为**建在 picker 所选目录**（`androidSafRelativePathForUri` 按 document id 查 `relative_path`），不再固定落到 `Documents/MuseScore`。
   - 导出完成后 `exportprojectscenario` 会删除私有暂存文件（原先 46MB WAV 会残留在 `files/saf_staging`）。
   - 实测：导出 `4-7烤马铃薯.wav` 到 Download，46MB / 44.1kHz 立体声 float32 / 131.3 秒，有音频内容；PDF 两页渲染正常。
11. **导出后「打开目标文件夹」修复**（2026-12-30 追加，已真机验证）：原逻辑 `revealInFileBrowser` 落到 `openUrl(file://私有暂存目录)`，安卓只会弹「用什么方式打开」的选择器（且没有系统文件管理器）。现改为：`revealInFileBrowser` 在 Android 分支里用 `s_safSaveTargets` 找到该暂存文件对应的真实目标 URI → `androidSafRelativePathForUri` 查 MediaStore `relative_path` → `androidOpenSafFolder` 发 `ACTION_VIEW` + `DocumentsContract.buildDocumentUri("com.android.externalstorage.documents", "primary:<相对路径>")` + type `vnd.android.document/directory`，直接拉起系统「文件」（com.android.documentsui）打开到该文件夹。实测 PDF 勾选后导出，直接进入 Download 并显示导出文件。无映射的路径返回 NotSupported。

## 五、未提交改动（当前 git status，共 10 个文件）

```
SetupConfigure.cmake                                  # 导出模块开关 + MUSE_MODULE_AUDIO_EXPORT ON
src/appshell/qml/.../FirstLaunchSetup/firstlaunchsetupmodel.cpp   # 向导末页
src/appshell/qml/.../platform/android/Main.qml        # 菜单栏 Flickable
src/framework/audio/thirdparty/fdk-aac/fdk-aac-2.0.3/libSBRdec/src/lpp_tran.cpp  # NDK r27 <log/log.h> 兼容
src/framework/global/iinteractive.h                   # +commitAndroidSafSave 接口
src/framework/global/internal/interactive.{h,cpp}     # SAF 全部逻辑（核心）
src/project/internal/exportprojectscenario.cpp        # 导出 commit 调用 + 暂存清理
src/project/internal/projectactionscontroller.cpp     # 保存 commit 调用
src/project/qml/.../Export/exportdialogmodel.cpp      # 导出类型列表修正
```

另有构建树文件不在 git 内：`build.android/src/app/android-build/AndroidManifest.xml`（加了 MANAGE_EXTERNAL_STORAGE）和 `build.gradle`（固定签名）——**重建 configure 不会重置 android-build 目录，但换机器重新初始化构建目录时要重新加**。

## 六、Git 约定（用户明确要求，勿违反）

- commit 不加 `Co-authored-by`；`Assisted-by` 尾注不要默认加，由用户逐次决定（2026-12-30 用户澄清从未约定必带）。
- 不主动 push；Route C 原则：fork 本地改 → 实机跑通 → 再整理 PR。
- 测试阶段不要每改一处就跑完整回归；功能做完、语法自检即可，完整测试留给用户。

## 七、踩坑清单（已踩过，勿重踩）

1. **gradle jniLibs 陷阱**：见第三节，最高频问题。
2. **Qt6**：QQuickItem 虚函数是 `geometryChange`（非 geometryChanged）；Qt 6.10 无 `QEvent::ApplicationLayoutChanged`。
3. **QML 对话框**：FileDialog.qml 设 `selectExisting` 会报不支持（Qt 6.10 移除）；DialogView 旋转重定位已处理。
4. **MUSE_MODULE_UI_SYNCINTERACTIVE_SUPPORTED ON**（SetupConfigure.cmake 安卓块）——同步交互弹窗必需；配套在 interactiveprovider.cpp 有 onClose 未注册对象保护。
5. **ColorOS/安卓 SAF**（全部在 `src/framework/global/internal/interactive.cpp`）：
   - ExternalStorageProvider 的 content URI 没有读授权，openInputStream 必失败 → 靠直读路径或 MediaStore 兜底；
   - `QJniObject::fromString(x).object<j>()` **只能作调用参数**（临时对象析构即删引用 → CheckJNI SIGABRT），不能赋给裸 JNI 变量；
   - `Cursor.getLong` 必须 `callMethod<jlong>`（配 `(I)J` 签名），用 jint 会 SIGABRT；
   - kors `AsyncByBody` promise 的 body 在构造函数里立即执行，body 内**同步 resolve 会被丢弃**（接收者还没挂上）→ 必须 `async::Async::call` 延后（selectOpeningFile 是现成范例）；
   - MediaStore `is_pending` 1→0 的 update 被 OEM 拒绝（"Update not supported"），已弃用 pending 方案；
   - ColorOS 不响应 `ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION`（静默失败），跳设置页用 `ACTION_APPLICATION_DETAILS_SETTINGS`，授权路径：权限管理→其他权限→特殊应用权限→所有文件访问权限。
6. **音频**：安卓 `MUSE_MODULE_AUDIO_WORKMODE 2`（driver callback）；引擎线程必须每轮回调里调 `async::processMessages()`。
7. **Java 大文件下载/安装**：`install_pad.sh` 用 `adb push /data/local/tmp` + `pm install -r` 绕过 ColorOS 安装监控；固定签名后 `adb install -r` 也可直接成功。
8. **音频导出**：`MUSE_MODULE_AUDIO_EXPORT` 必须保持 ON（改回 OFF 则 WAV/MP3/OGG/FLAC/AAC 全部写失败）；fdk-aac 在 NDK r27 下需屏蔽旧的 `log/log.h` 引用。
9. **ColorOS 保存选择器改扩展名**：wav→wave、ogg→vorbis；靠「后缀不符→同目录 MediaStore 重建 + commit 时 deleteDocument 占位」兜底，别改回直接用 picker URI。
10. **「打开目标文件夹」**：安卓上不要走 `openUrl(file://…)`（会弹选择器且没有系统文件管理器）；用 externalstorage 的目录 document URI + `vnd.android.document/directory` 拉起 DocumentsUI，见上文第 11 条。

## 八、待办 / 已知未验证项

- 手机竖屏下菜单栏 Flickable 滚动（已装机未在手机上最终确认）。
- 完整回归：打印、保存副本、首选项、节拍器声音、混音器、撤销/重做（桌面功能项逐个过）。
- 触屏无键鼠输入方案（第二阶段；TouchNotePad 代码在 `src/appshell/qml/MuseScore/AppShell/touchnoteinputmodel.{h,cpp}` 与 `platform/android/TouchNotePad.qml`，已注册构建未实例化）。
- PR 整理推上游（等用户指示）。

## 九、交接给下一个 Agent 的第一步

1. `adb connect 192.168.112.67:5555` 确认真机在线；
2. 读 `.workbuddy/memory/MEMORY.md` 与 `memory/2026-*.md` 最新一篇对齐细节；
3. 按第三节循环构建部署一次，确认环境可用；
4. 不要重新实现已有功能——所有 SAF/导出/菜单栏逻辑都已能跑，改动前先看第五节的文件清单。

## 十、追加（2026-12-30 12:30–12:58）：完整真机回归 + 崩溃/异常修复

本轮构建安装时间：2026-12-30 12:47:49（APK `MuseScore-Android-arm64-debug.apk`），全部修复已编译进该版。

### 新增修复（均已真机验证）
1. **导出多页 PNG/SVG 写回失败（ColorOS MediaProvider 文档 URI）**：picker 返回 `content://com.android.providers.media.documents/document/image%3A<id>`（带 image/video/audio/file/msf 类型前缀），旧正则解析不出目录。新增 `androidMediaStoreIdFromUri()` 统一解析 `content://media/external/file/<id>`、`documents/document/(?:type:)?<id>`、legacy `document%3A<id>`；`androidSafRelativePathForUri` / `androidMediaStoreFilePath` / `androidSafDeletePlaceholder` 全部改用它。实测 2 页 PNG 导出生成 `4-7烤马铃薯_1-1.png`、`-2.png`，0 字节占位被删，无崩溃。
2. **「导出时打开目标文件夹」JNI 崩溃**：`androidOpenSafFolder` 原用 `callObjectMethod("startActivity", ...)`，Android 强制 CheckJNI 校验返回类型（void vs jobject）直接 abort。改 `callMethod<void>("startActivity", ...)`。实测导出后直接拉起系统「文件」并定位到 Download，无选择器、无崩溃。
3. **「打开」文件选择器返回后无反应（重大）**：`Interactive::selectOpeningFile` 里 `async::Async::call(this, [resolve...])` 的延后任务在 Android 上并未送达（改用 `QTimer::singleShot(0, ...)` 后 resolve 正常触发，`Try open project` / SoundFont 加载 / 页面切换齐全）。现改为 `QTimer::singleShot`；`selectOpeningFile` 的 reject 分支同样处理。
4. **已打开乐谱时「文件→打开」「文件→新建」静默失败**：`ProjectActionsController::openProject` Step 4 与 `newProject()` 在已有 currentProject 时调用 `multiwindowsProvider()->openNewWindow(...)`，Android 是无 stub 的 `MultiWindowsStubProvider`（返回 false 且不做事）。改为 `#ifdef Q_OS_ANDROID`：`closeOpenedProject()`（脏谱会弹保存提示）后在本窗口继续打开/新建。实测：打开 A 后 File→Open 选 B 正常切换；已打开谱点 File→New 弹出新建乐谱向导（取消正常）。
5. **打开文件优先用共享存储真实路径**：`androidStageOpenedUri` 若 `androidExternalStoragePath()` 或 `androidMediaStoreFilePath()` 得到可读的真实路径，直接返回该路径（不再复制到 `saf_open`）。好处：保存直接写回原文件、最近文件里是真实路径、冷启动后从「最近」打开再保存仍写回 Download/原位置。只有解析不出/不可读时才回落 staged copy。实测日志 `ANDROID opening shared-storage file directly: /storage/emulated/0/Download/未命名乐谱.mscz`，编辑后 File→Save `NotationProject::doSave success save file: "/storage/emulated/0/Download/未命名乐谱.mscz"`，mtime/字节数更新。
6. **保存已保存工程写回（上轮未验证项）**：上轮 `saveProjectLocally` 的 `savedPath = filePath.empty() ? project->path() : filePath` 修复在 12:47 版验证通过（mapping 路径保存后 `commitAndroidSafSave` 正常写回）。
7. **About 弹窗按钮被裁**：`AboutDialog.qml` 安卓高度 640、`AboutMusicXMLDialog.qml` 560，中文换行后「确定」可点（上轮已验证，12:47 版保持）。

### 本轮实测通过清单（12:47 版为主）
- 菜单精简：文件菜单无 保存云端/发布/转换/打印；视图无盲文；帮助无诊断；工具/视图菜单项完整；顶部仅 主页/乐谱。
- 打开：主页「打开其他文件」→ ColorOS picker（文件 tab→下载）选 `.mscz` → 正常打开；已打开 A 再 File→Open 选 B 正常切换（自动关闭 A，脏谱会先问保存/取消/不保存）。
- 保存：直接打开 Download 里的测试谱 → 加音符 → File→Save，写回 `/storage/emulated/0/Download/未命名乐谱.mscz` 成功；上轮 staging 路径也验证过 commit 写回。
- 导出：PDF（27.7KB）、WAV（默认 44100Hz/32位浮点，23.6MB，日志 `Successfully saved sound track` + `commitAndroidSafSave` 成功）、多页 PNG（2 页）均成功落 Download；导出后勾选「打开目标文件夹」直接进入系统「文件」Download 并显示文件，无崩溃。MP3/OGG/FLAC/AAC/MIDI/MusicXML/SVG 未在本轮重测（同一导出链路，上轮 WAV 已测）。
- 首选项：Edit→偏好设置 打开正常，页面仅 通用/外观/谱面/音符输入/乐谱/音频与MIDI/打击乐器/导入/快捷键/高级；通用页无「检查语言更新」按钮；音频与MIDI 页无 MIDI 设备段，显示 Default Android Output。
- 视图→钢琴键盘 面板弹出正常；新建乐谱向导 选择乐器/从模板创建 正常；File→退出 进程退出（pid 消失）正常。
- 注释：从 Download 打开不是本工程保存的 `4-7烤马铃薯.mscz` 时标签带 `*` 并提示保存，属该文件本身被 MuseScore 判定需要重存（旧版本文件），不要替用户保存覆盖。

### 仍未测/已知
- 恢复初始设置（会重置偏好并退出应用，未实际点，避免清掉用户设置）；MP3/OGG/FLAC/AAC/MIDI/MusicXML/SVG 本轮未逐个重测；多分谱、保存副本、保存选中、快捷键导出文件未重测。
- 冷启动后「最近文件」若指向 `files/saf_open` 历史旧条目（旧版遗留）保存只落到私有副本；新打开的文件已走真实路径，不再有此问题。新保存（另存为）的当前项目路径仍是私有 `saf_staging`（在本次进程内 mapping 正常写回；重启后从最近打开会指向 staging 副本，如需可后续改为直接返回目标真实路径）。
- 本轮所有测试产物已清理：Download 下 未命名乐谱.mscz/.pdf/.wav/-1.png、4-7烤马铃薯.png/_1-1.png/_1-2.png 及对应 MediaStore 行、Download/.mscbackup（测试备份）、应用私有 files/saf_open/* 与 files/saf_staging/* 全部删除；用户原文件 `/sdcard/Download/OPPO 互联/4-7烤马铃薯.mscz`（MediaStore 39729）保持不动。截图全部用 `adb exec-out screencap -p > 本地`，未落 /sdcard。

### 关键踩坑补充
- `async::Async::call(this, ...)` 在 Interactive 对象上延后 resolve 不可靠（实测不执行），Android 上用 `QTimer::singleShot(0, ...)` 延后 resolve/reject。
- 任何可达路径里调用 `multiwindowsProvider()` 的 `openNewWindow`/`activateWindow*` 在 Android 都会静默失败，需在调用处 `#ifdef Q_OS_ANDROID` 改为单窗口逻辑。

## 十一、追加（2026-12-30 13:00–15:20）：音频轨移植 + 安卓导出/关于/更新收尾

### 1. 音频轨/伴奏播放器移植（不再单独立插件项目）
- 从本地 fork `/Users/youwei/WorkBuddy/2026-10-11-09-26-54/MuseScore`（`feat/audio-track`，基线 `78f0c2195f`）把源码拷入当前 Android 树：`src/framework/audio/engine/internal/codecs/`（wav/mp3/ogg/flac/aac/mp4）、`.../synthesizers/audiofile/`、`src/notationscene/qml/MuseScore/NotationScene/audiocliptrack/` + `AudioClipPanel.qml`、`src/playback/internal/audioclipresolver.*`、`src/notation/iaudioclipwaveprovider.h` 等；未新建独立插件目录。
- `AudioClipTrackView` 按 `measure->tick()/endTick()/timesig()` 自动对齐网格、BPM、拍号及中途变化；`PlaybackController` 实现 `attachAudioClip/detachAudioClip/moveAudioClip/clipWave`；音频打包进 `.mscz` 的 `Audio/<fileName>`，`audiosettings.json` 存 `audioClip{fileName,inOffset,outOffset,startTick}`。
- 真机用 8 秒 120BPM 点击 MP3 验证添加/保存/重开/播放/WAV 导出（包含伴奏音轨）。文件菜单 Android 中文：“添加音频文件… / 移除音频文件”；旧 `NotationPage.qml` contextMenuModel 报错已修。
- 用户确认“烤马铃薯的音乐放工程文件旁边了”：用户文件 `/sdcard/Download/OPPO 互联/4-7Baked Potato有鼓.mp3` 与 `4-7烤马铃薯.mscz` 保持不动，**未替用户另存覆盖**。

### 2. 安卓导出与「导出后打开目标文件夹」
- 导出模块保持 `MUSE_MODULE_AUDIO_EXPORT ON`；fdk-aac NDK r27 兼容；ColorOS picker 把 `.wav→.wave`、`.ogg→.vorbis` 的兜底用 MediaStore 同目录重建正确文件名 + `commitAndroidSafSave` 写回，导出成功删除 staging。
- 「导出后打开目标文件夹」在 Android **隐藏并跳过**：`ExportOptionsView.qml` 勾选框 `Qt.platform.os !== "android"`；`exportprojectscenario.cpp` 的 `openFolder(destinationPath)` 包 `#ifndef Q_OS_ANDROID`（避免弹选择器且无系统文件管理器）。本地帮助已删掉该选项说明。
- 最新实测（15:04 APK）：PDF 导出到 `/sdcard/Download/audio_test_score.pdf`，70,660 B，PyMuPDF 读出 2 页 595×842，文本含“烤马铃薯 / BAKED POTATO / 上海打击乐协会爵士鼓考级4级 / Henru Thomas”；WAV 16-bit 导出到 `/sdcard/Download/audio_test_score.wav`，23,156,954 B，soundfile 读 44100Hz/2ch/PCM_16/131.27s/peak 0.908（含伴奏）。此前 32-bit float WAV 也成功（44MB）。先取消 picker 再重试导出正常。

### 3. About / 本地帮助 / 首启向导 / 更新
- `AboutDialog.qml`：显示“MuseScore Studio 安卓版”、Version `4.7.8-1`、“作者：b站大伟鼓谱”、唯一外链按钮“作者主页（b站大伟鼓谱）”→ `https://space.bilibili.com/65320474`（真机点击已拉起浏览器）；融合说明“有问题可以在 B 站私信，或在视频下方留言。本软件基于 MuseScore Studio 修改，按 GNU 通用公共许可证第 3 版发布。”；**官方/论坛/贡献/隐私旧链接已移除**。
- About 下方“版本更新”：状态文案、更新说明、进度条、检查更新 / 下载并安装 / 重试下载 / 忽略此版本；打开 About 自动检查一次（`onAboutOpened`），实测当前 latest release 较旧时显示“当前已是最新版本”。
- `AppWindow.qml` 根部 `AboutModel { notifyOnSilentUpdate: true }`：启动 3 秒后 `checkForUpdateSilent()`，发现新版自动 dispatch `about-musescore` 弹 About。
- `HelpDialog.qml` 本地“使用帮助”：打开与保存、导出、编辑与播放、伴奏音频、版本更新、常见问题、隐私与权限；真机验证可打开、内容可滚动、确定关闭正常。帮助菜单 Android `online-handbook` → `musescore://help/local`。
- `androidupdater.{h,cpp}`：更新源 `https://api.github.com/repos/780566922/MuseScore/releases/latest`；版本比较 `versionNumbers()` 把 `4.7.8-1` 拆 `[4,7,8,1]`；资产优先 `.apk` + `arm64`；镜像 gh-proxy.com/gh-proxy.org/ghfast.top/ghproxy.net/直连；SHA256 用 GitHub asset `digest` 校验；下载到 `files/updates/musescore-update.apk`；`installApk()` 用 `androidx.core.content.FileProvider` authority `<pkg>.qtprovider` + ACTION_VIEW + `application/vnd.android.package-archive` + ClipData 拉起系统安装。
- **权限**：`build.android/src/app/android-build/AndroidManifest.xml` 已加 `<uses-permission android:name="android.permission.REQUEST_INSTALL_PACKAGES" />`（此文件不是 git 跟踪，重新 configure/换构建目录要重加；APK manifest 已核验含该权限）。
- `version.cmake`：`MUSE_APP_VERSION 4.7.8`、`MUSE_APP_VERSION_LABEL "1"`、UNSTABLE/PRERELEASE OFF → APK `versionName=4.7.8-1`、`versionCode=470801`；工程格式保持 `MSC_VERSION=470/"4.70"`，不高于官方 4.7.8。
- 首启向导已 Android 本地化：`PlaybackPage.qml`（隐藏 YouTube 视频按钮）、`TutorialsPage.qml`（本地帮助/隐私说明）、`firstlaunchsetupmodel.cpp`（退出提示不再出现 MuseHub）。仅编译通过，因现有设置已过首次启动尚未走三页 UI。
- 插件菜单 Android 已隐藏（`appmenumodel.cpp` `#ifndef Q_OS_ANDROID`），VST3 不走原生路线、不保留。

### 4. 本轮清理结果（已执行）
- 设备测试文件已删除：`/sdcard/Download/audio_test_{score.mscz,score.pdf,score.wav,click.mp3,click.wav}`、`/sdcard/Documents/audio_test_score.wav`、`/sdcard/Download/.mscbackup/.audio_test_score.mscz~`；MediaStore 中 `_data LIKE '%audio_test%'` 行已清理（查询无结果）。
- 误入相册来源：`/sdcard/.FileManagerRecycler` 中今日测试截图 `*png_temp` 已全部删除，仅保留用户原有 `974991326_BiliSail-1.3.4+7-android-arm64.apk_temp`。
- 应用私有：删除 `files/lldb-server`、`files/saf_staging`、`files/saf_open`、`files/updates`，`files/recent_files.json` 清为 `[]`；`/data/local/tmp/lldb-server` 已删。
- 本地：`.workbuddy-tmp/` 仅保留 `drive.sh`、`install_pad.sh`；`/private/tmp` 下本轮构建日志/补丁/解包/诊断脚本测试媒体已删。用户文件 `/sdcard/Download/OPPO 互联/*` 未动。

### 5. 构建与部署（复盘）
```
cd /Users/youwei/WorkBuddy/2026-10-11-09-26-54/MuseScore-Android/build.android
ninja -k 0 MuseScoreStudio
cp src/app/libMuseScoreStudio_arm64-v8a.so src/app/android-build/libs/arm64-v8a/
cd src/app/android-build && ./gradlew assembleDebug --offline -q
# APK: /Users/youwei/WorkBuddy/2026-10-11-09-26-54/MuseScore-Android/build.android/src/app/android-build/build/outputs/apk/debug/android-build-debug.apk
cd /Users/youwei/WorkBuddy/2026-10-11-09-26-54 && ./.workbuddy-tmp/install_pad.sh
```
- 最新 APK 15:04 打包（369,805,102 B），15:05 安装；需保留 `build.android/src/app/android-build/libs/arm64-v8a/libssl_3.so`、`libcrypto_3.so`。
- 设备操作坑：ColorOS 偶发旧进程/旧 surface 残留，先 `adb shell am force-stop org.musescore.studio.android`，`pidof` 仍在则 `run-as ... kill -9 <pid>`，再从桌面/`monkey` 启动等待约 16s；截图坐标必须基于 raw 3392×2400，用 PIL 找按钮填充色 `(219,223,229)` 定位比目测可靠（help/About 的“确定”raw≈(2347,2178)/(2189,2131)，“检查更新”≈(1254,1569)，“作者主页”≈(1696,1173)，帮助菜单≈(984,110)，使用帮助≈(990,215)，关于≈(990,307)）。
- 截图一律 `adb exec-out screencap -p > 本地文件`，禁止写 `/sdcard`，否则会进相册。

### 6. 发布状态
- 目标：提交全部改动，GitHub 仓库 `https://github.com/780566922/MuseScore` 创建 tag `v4.7.8-1` + Release，上传上述 APK（资产名须含 `android`/`arm64`）。走 REST API（github.com 常连不上，api.github.com 可用），token 从 `git credential-osxkeychain get`（host=github.com）取，代理 `http://127.0.0.1:7897`。
- 注意：Release 的 `tag_name` 决定 updater “最新版本”；`v4.7.8-1` 与当前版本相同 → 真机检查更新显示“当前已是最新版本”，已匹配。

### 7. 发布与更新链路真机验证（2026-12-30 15:28–15:35）
- 已向 `https://github.com/780566922/MuseScore` 推送分支 `feat/android`（提交 `96af92d54629ef66360d01cf44f7c366ee45c6fa`，树与本地 `392ce69a91` 完全一致），创建 tag `v4.7.8-1` 与 Release（id 503572111），上传 `MuseScore-Studio-Android-arm64-v4.7.8-1.apk`（369,805,102 B，digest `sha256:d47c78e8dccec79bb3ad9a4d74c9efa507fa6740c663690d637a85a69deb0510`，与本地 APK 一致）；`releases/latest` 已返回 `v4.7.8-1`。
- 真机复测 About 自动检查显示“当前已是最新版本”。
- 临时发布 `v4.7.8-3` + 8.5KB 测试 APK 做完应用内下载/拉起安装端到端测试：启动 3 秒静默检查自动弹出 About（发现新版本 4.7.8-3 + release notes + 下载并安装/忽略按钮）→ 点击下载，文件完整写入 `files/updates/musescore-update.apk`（8,538 B，SHA-256 校验通过）→ 自动拉起系统安装授权页 `com.oplus.appdetail/.model.grant.InstallGrantActivity`（提示“允许 MuseScore Studio 安装应用吗？”），证明 `FileProvider + ACTION_VIEW` 链路可用。测试后已删除临时 Release/tag、app `files/updates` 与缓存，`releases/latest` 恢复为 `v4.7.8-1`。
- 注意：镜像（gh-proxy 等）会按 URL 缓存旧资产；同一 tag/资产名重新发布后短时间可能仍下载到旧包，测试时换新 tag/文件名规避。正式升级只需递增 `MUSE_APP_VERSION_LABEL` 并保持资产名含 `.apk` + `arm64`。
