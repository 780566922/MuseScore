/*
 * SPDX-License-Identifier: GPL-3.0-only
 * Local in-app help for the Android community build (b站大伟鼓谱).
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

StyledDialogView {
    id: root

    title: "使用帮助"

    contentHeight: Qt.platform.os === "android" ? 760 : 640
    contentWidth: 660

    ColumnLayout {
        anchors.fill: parent
        spacing: 10

        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 12
            Layout.leftMargin: 24
            Layout.rightMargin: 24
            clip: true

            Text {
                width: scroll.availableWidth
                wrapMode: Text.WordWrap
                textFormat: Text.RichText
                color: ui.theme.fontPrimaryColor
                text: "<style>
                         h3 { margin: 10px 0 4px 0; }
                         p, li { line-height: 150%; }
                       </style>
                       <h3>打开与保存</h3>
                       <ul>
                         <li>启动后进入乐谱库。点击「文件 → 打开」或首页「打开其他文件」，可以选择手机/平板上的 .mscz、.mscx、MusicXML 等乐谱。</li>
                         <li>编辑后点击「文件 → 保存」会写回原文件；「另存为」和「保存副本」可以选择新的位置。</li>
                         <li>在文件选择器中进入「下载」等目录即可看到已保存的乐谱。</li>
                       </ul>

                       <h3>导出</h3>
                       <ul>
                         <li>点击「文件 → 导出」，在格式下拉框中选择 PDF、PNG、SVG、MP3、WAV、OGG、FLAC、AAC、MIDI 或 MusicXML 等格式。</li>
                         <li>Android 版导出文件默认保存到系统「下载」目录，可在系统文件管理器中查看。</li>
                         <li>多页 PNG / SVG 导出会在文件名后自动加上 -1、-2 等页号。</li>
                       </ul>

                       <h3>编辑与播放</h3>
                       <ul>
                         <li>使用顶部工具栏切换选择模式、音符输入模式等；按键盘 N 也可以切换音符输入。</li>
                         <li>「视图」菜单中可以打开混音器、钢琴键盘、播放面板等；底部播放栏可播放、暂停、回到开头和开关节拍器。</li>
                         <li>「编辑 → 偏好设置」中可以调整界面主题、音频输出、语言等常用选项。</li>
                       </ul>

                       <h3>伴奏音频</h3>
                       <ul>
                         <li>点击「文件 → 添加音频文件…」，选择 WAV、MP3、OGG、FLAC、M4A 等音频，即可把伴奏附加到当前乐谱。</li>
                         <li>底部「Audio」轨道会显示伴奏波形，网格和小节位置会自动跟随乐谱的 BPM、拍号及中途变化；播放乐谱时伴奏会同步播放。</li>
                         <li>点击「文件 → 移除音频文件」可以删除伴奏；保存 .mscz 时伴奏会打包进工程文件。</li>
                       </ul>

                       <h3>版本更新</h3>
                       <ul>
                         <li>本应用由 b站大伟鼓谱 维护，版本号格式为「官方版本号-内部版本号」，例如 4.7.8-1。</li>
                         <li>打开「帮助 → 关于」可手动「检查更新」；有新版时点击「下载并安装」，应用会在内部下载安装包并拉起安卓系统安装界面。</li>
                         <li>导出的 .mscz 工程保持与官方最新稳定版 MuseScore 4.7.8 兼容，官方版可以正常打开。</li>
                       </ul>

                       <h3>常见问题</h3>
                       <ul>
                         <li><b>导出失败：</b>请确认文件管理权限正常，并留出足够的存储空间；也可以换一个较短的文件名重试。</li>
                         <li><b>文件打不开：</b>确认文件扩展名是 .mscz、.mscx、.musicxml、.xml 或 .mid，部分特殊格式可能不受支持。</li>
                         <li><b>更新下载慢：</b>应用会自动尝试多条下载线路，请保持网络连接后重试。</li>
                         <li><b>反馈问题：</b>可以在 B 站「b站大伟鼓谱」私信，或在介绍视频下方留言。</li>
                       </ul>

                       <h3>隐私与权限</h3>
                       <p>乐谱和导出文件都保存在本机，不会上传到云端。应用仅在进行版本更新检查/下载时访问网络；文件访问权限仅用于读写乐谱和导出文件。</p>"
            }
        }

        RowLayout {
            Layout.alignment: Qt.AlignRight
            Layout.rightMargin: 16
            Layout.bottomMargin: 12
            spacing: 12

            FlatButton {
                text: qsTrc("global", "OK")
                onClicked: root.hide()
            }
        }
    }
}
