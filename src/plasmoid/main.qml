import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.kirigami as Kirigami
import "org/lamersparky/lamerbridge" as LamerBridge

PlasmoidItem {
    id: root

    implicitWidth: 460
    implicitHeight: 620
    Plasmoid.title: "LAMER-AI"
    Plasmoid.icon: "lamer-ai"
    toolTipMainText: "LAMER-AI"
    toolTipSubText: bridge.unreadMessage ? "New Gemma reply · click to read" : "Your local assistant · click to open the studio"

    LamerBridge.LamerBridge {
        id: bridge
    }

    Connections {
        target: bridge
        function onConnectedChanged() {
            if (bridge.connected && root.expanded)
                popup.scheduleContextCount()
        }
    }

    // Explicit compact target. Plasma's default compact item normally does
    // this itself, but we bind directly to PlasmoidItem.expanded here so the
    // click never depends on the global `plasmoid` context object.
    compactRepresentation: Item {
        id: compactButton
        implicitWidth: 42
        implicitHeight: 42
        Layout.minimumWidth: 42
        Layout.minimumHeight: 42
        Layout.preferredWidth: 42
        Layout.preferredHeight: 42

        Kirigami.Icon {
            anchors.centerIn: parent
            width: Math.min(28, parent.width - 6, parent.height - 6)
            height: width
            source: bridge.unreadMessage ? Qt.resolvedUrl("../images/brain-circuit-red.svg") : "lamer-ai"
        }

        Rectangle {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin: 3
            anchors.bottomMargin: 3
            width: 8
            height: 8
            radius: 4
            color: bridge.unreadMessage ? "#f06570" : (bridge.busy ? "#e2b875" : (bridge.modelReady ? "#6fc5a1" : "#7890a6"))
            border.width: 1
            border.color: "#101923"
        }

        MouseArea {
            anchors.fill: parent
            z: 10
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton
            preventStealing: true
            // Keep the normal desktop arrow over the panel icon.
            cursorShape: Qt.ArrowCursor
            Accessible.name: bridge.unreadMessage ? "Open Lamer AI chat, new Gemma reply waiting" : "Open Lamer AI chat"
            onClicked: {
                root.expanded = !root.expanded
                console.info("[Lamer AI] Compact button clicked; expanded=" + root.expanded)
            }
        }
    }

    fullRepresentation: Item {
        id: popup
        implicitWidth: 460
        implicitHeight: 620
        Layout.minimumWidth: 410
        Layout.minimumHeight: 540
        Layout.preferredWidth: 460
        Layout.preferredHeight: 620
        property int contextRequestSequence: 0
        property int promptFocusRetries: 0

        // Plasma can take focus back while its popup is opening. Retry focus
        // briefly after activation so the prompt is ready without a second click.
        Timer {
            id: promptFocusTimer
            interval: 90
            repeat: true
            onTriggered: {
                if (!root.expanded || promptField.activeFocus || popup.promptFocusRetries >= 12) {
                    stop()
                    return
                }
                popup.promptFocusRetries += 1
                popup.focusPrompt()
            }
        }

        Timer {
            id: contextTokenTimer
            interval: 320
            repeat: false
            onTriggered: {
                popup.contextRequestSequence += 1
                bridge.requestContextCount(promptField.text, popup.contextRequestSequence, "widget")
            }
        }

        Timer {
            id: transcriptReconcileTimer
            interval: 1000
            repeat: true
            running: root.expanded
            onTriggered: bridge.refresh()
        }

        function scheduleContextCount() {
            contextTokenTimer.restart()
        }

        function focusPrompt() {
            if (!root.expanded || !promptField.enabled)
                return
            promptField.forceActiveFocus(Qt.PopupFocusReason)
            promptField.cursorPosition = promptField.length
        }

        function sendPrompt() {
            const message = promptField.text.trim()
            if (message.length > 0 && bridge.modelReady && !bridge.busy && !bridge.pluginActive) {
                bridge.sendMessage(message)
            }
        }

        Rectangle {
            anchors.fill: parent
            radius: 18
            color: "#0b121b"
            border.color: "#435466"
            border.width: 1
            clip: true

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 9

                // Observatory artwork is the widget's titlebar, not a chat bubble.
                Item {
                    id: observatoryTitlebar
                    Layout.fillWidth: true
                    Layout.preferredHeight: 96
                    Layout.minimumHeight: 96

                    Rectangle {
                        anchors.fill: parent
                        radius: 13
                        color: "#101c29"
                        border.color: "#344b60"
                        border.width: 1
                        clip: true

                        Image {
                            anchors.fill: parent
                            source: Qt.resolvedUrl("../images/lamer-observatory.jpg")
                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                            cache: true
                        }

                        Rectangle {
                            anchors.fill: parent
                            gradient: Gradient {
                                GradientStop { position: 0.0; color: "#07111a22" }
                                GradientStop { position: 0.48; color: "#07111a66" }
                                GradientStop { position: 1.0; color: "#07111aeb" }
                            }
                        }

                        Image {
                            id: lamerAiLogo
                            anchors.left: parent.left
                            anchors.leftMargin: 12
                            anchors.top: parent.top
                            anchors.topMargin: 2
                            width: 270
                            height: 54
                            source: Qt.resolvedUrl("../images/ui-sprites/logo.png")
                            fillMode: Image.PreserveAspectFit
                            asynchronous: true
                            smooth: true
                        }

                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: 17
                            anchors.right: parent.right
                            anchors.rightMargin: 14
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 13
                            text: "A little space to think bigger"
                            color: "#ffffff"
                            font.pixelSize: 20
                            font.weight: Font.DemiBold
                            font.letterSpacing: 0.25
                            elide: Text.ElideRight
                        }
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Text {
                            text: bridge.connected ? bridge.status : "CONNECTING TO LAMER AI"
                            color: bridge.busy ? "#e2bd82" : (bridge.modelReady ? "#90d4b0" : "#c2d0df")
                            font.pixelSize: 10
                            font.bold: true
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                        Text {
                            text: bridge.detail
                            color: "#93a8bd"
                            font.pixelSize: 9
                            wrapMode: Text.WordWrap
                            maximumLineCount: 2
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 7

                        Controls.ComboBox {
                            id: modelSelector
                            Layout.fillWidth: true
                            Layout.minimumWidth: 140
                            Layout.preferredHeight: 36
                            model: bridge.modelNames
                            currentIndex: bridge.modelPaths.indexOf(bridge.selectedModelPath)
                            displayText: currentIndex >= 0 ? currentText
                                : (bridge.modelNames.length > 0 ? "SELECT A GGUF MODEL" : "NO GGUF MODELS FOUND")
                            enabled: bridge.connected && !bridge.busy && !bridge.modelReady && !bridge.modelSelectionPending && bridge.modelNames.length > 0
                            font.pixelSize: 10
                            Controls.ToolTip.text: bridge.modelReady
                                ? "Unload the current model before selecting another GGUF model"
                                : "Choose a local GGUF model from ~/AI/models"
                            Controls.ToolTip.visible: hovered
                            onActivated: function(index) {
                                if (index >= 0 && index < bridge.modelPaths.length)
                                    bridge.selectModel(bridge.modelPaths[index])
                            }
                        }

                        Controls.ComboBox {
                            id: contextSelector
                            Layout.preferredWidth: 72
                            Layout.minimumWidth: 72
                            Layout.preferredHeight: 36
                            model: ["8K", "32K", "64K", "96K", "140K"]
                            currentIndex: Math.max(0, [8192, 32768, 65536, 98304, 140282].indexOf(bridge.contextSize))
                            enabled: bridge.connected && !bridge.busy && !bridge.modelReady
                            font.pixelSize: 9
                            Controls.ToolTip.text: "Choose the context window before loading the model"
                            Controls.ToolTip.visible: hovered
                            onActivated: function(index) {
                                const values = [8192, 32768, 65536, 98304, 140282]
                                if (index >= 0 && index < values.length)
                                    bridge.setContextSize(values[index])
                            }
                        }

                        Controls.ToolButton {
                            text: ""
                            Layout.minimumWidth: 42
                            Layout.maximumWidth: 42
                            Layout.preferredWidth: 42
                            Layout.minimumHeight: 40
                            Layout.preferredHeight: 40
                            padding: 0
                            background: null
                            contentItem: Image {
                                source: bridge.modelReady
                                    ? Qt.resolvedUrl("../images/icon-eject.svg")
                                    : Qt.resolvedUrl("../images/ui-sprites/icon-power.png")
                                width: 30
                                height: 30
                                anchors.centerIn: parent
                                fillMode: Image.PreserveAspectFit
                                smooth: true
                                opacity: parent.enabled ? 1.0 : 0.48
                            }
                            enabled: !bridge.busy && !bridge.modelSelectionPending && (bridge.modelReady || bridge.selectedModelPath.length > 0)
                            Accessible.name: bridge.modelReady ? "Unload model" : "Load model"
                            Controls.ToolTip.text: bridge.modelReady
                                ? "Eject and unload the shared model to release its memory"
                                : "Load the selected GGUF model"
                            Controls.ToolTip.visible: hovered
                            onClicked: bridge.modelReady ? bridge.unloadModel() : bridge.loadModel()
                        }
                    }
                }

                Controls.ProgressBar {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 9
                    visible: bridge.busy
                    indeterminate: bridge.progress < 0
                    from: 0
                    to: 100
                    value: bridge.progress < 0 ? 0 : bridge.progress
                    background: Rectangle {
                        radius: 5
                        color: "#192838"
                        border.color: "#3b5368"
                    }
                    contentItem: Item {
                        implicitHeight: 7
                        clip: true
                        Rectangle {
                            width: parent.width * (bridge.progress < 0 ? 0.38 : bridge.progress / 100)
                            height: parent.height
                            radius: 4
                            gradient: Gradient {
                                GradientStop { position: 0.0; color: "#187c87" }
                                GradientStop { position: 0.55; color: "#39b0aa" }
                                GradientStop { position: 1.0; color: "#b3cf9b" }
                            }
                            visible: bridge.progress >= 0
                        }
                        Rectangle {
                            width: parent.width * 0.38
                            height: parent.height
                            radius: 4
                            color: "#56bdb6"
                            opacity: 0.9
                            visible: bridge.progress < 0
                            SequentialAnimation on x {
                                loops: Animation.Infinite
                                NumberAnimation { from: -sweep.width; to: sweep.parent.width; duration: 1250; easing.type: Easing.InOutSine }
                            }
                            id: sweep
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    visible: bridge.pluginActive

                    Text {
                        Layout.fillWidth: true
                        text: bridge.task.toUpperCase()
                        color: "#d8e6f0"
                        font.pixelSize: 9
                        font.bold: true
                        font.letterSpacing: 0.8
                        elide: Text.ElideRight
                    }
                    Controls.Button {
                        text: bridge.pluginPaused ? "RESUME" : "PAUSE"
                        Layout.minimumWidth: 80
                        Layout.preferredWidth: 84
                        Layout.minimumHeight: 54
                        Layout.preferredHeight: 54
                        padding: 0
                        highlighted: bridge.pluginPaused
                        enabled: bridge.pluginCanPause
                        background: null
                        contentItem: Image {
                            source: bridge.pluginPaused
                                ? Qt.resolvedUrl("../images/ui-sprites/button-resume.png")
                                : Qt.resolvedUrl("../images/ui-sprites/button-pause.png")
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            opacity: parent.enabled ? 1.0 : 0.48
                        }
                        onClicked: bridge.pauseResumePlugin()
                        Controls.ToolTip.text: bridge.pluginPaused
                            ? "Resume the plugin from its next section or batch"
                            : "Pause after the current model response is saved"
                        Controls.ToolTip.visible: hovered
                    }
                    Controls.Button {
                        text: bridge.pluginStopping ? "CANCELLING…" : "CANCEL"
                        Layout.minimumWidth: 80
                        Layout.preferredWidth: 84
                        Layout.minimumHeight: 54
                        Layout.preferredHeight: 54
                        padding: 0
                        enabled: bridge.pluginCanCancel
                        background: null
                        contentItem: Image {
                            source: Qt.resolvedUrl("../images/ui-sprites/button-cancel.png")
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            opacity: parent.enabled ? 1.0 : 0.48
                        }
                        onClicked: bridge.cancelPlugin()
                        Controls.ToolTip.text: "Stop after the current section or story is saved; completed output is preserved"
                        Controls.ToolTip.visible: hovered
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 180
                    radius: 12
                    color: "#101c29"
                    border.color: "#2d4256"

                    Flickable {
                        id: transcriptFlick
                        property bool transcriptUpdatePending: false

                        anchors.fill: parent
                        anchors.leftMargin: 9
                        anchors.topMargin: 9
                        anchors.bottomMargin: 9
                        // Reserve a dedicated right-hand rail for the scroll controls
                        // and scrollbar so neither can ever cover transcript text.
                        anchors.rightMargin: 46
                        clip: true
                        LayoutMirroring.enabled: false
                        flickableDirection: Flickable.VerticalFlick
                        boundsBehavior: Flickable.StopAtBounds

                        function scheduleFollowOutput() {
                            transcriptUpdatePending = true
                            transcriptPositionTimer.restart()
                        }

                        function replaceTranscript(html) {
                            transcriptArea.text = html
                            scheduleFollowOutput()
                        }

                        onContentHeightChanged: {
                            if (transcriptUpdatePending)
                                transcriptPositionTimer.restart()
                        }

                        onHeightChanged: {
                            if (root.expanded)
                                scheduleFollowOutput()
                        }

                        Timer {
                            id: transcriptPositionTimer
                            interval: 55
                            repeat: false
                            onTriggered: {
                                if (!transcriptUpdatePending)
                                    return

                                transcriptFlick.cancelFlick()
                                transcriptFlick.contentY = Math.max(
                                    0, transcriptFlick.contentHeight - transcriptFlick.height)
                                transcriptUpdatePending = false
                            }
                        }

                        Component.onCompleted: replaceTranscript(bridge.transcriptHtml)

                        Controls.ScrollBar.vertical: Controls.ScrollBar {
                            id: transcriptScrollBar
                            parent: transcriptFlick.parent
                            anchors.top: transcriptFlick.top
                            anchors.left: transcriptFlick.right
                            anchors.bottom: transcriptFlick.bottom
                            policy: Controls.ScrollBar.AsNeeded
                            width: 8
                        }

                        Controls.TextArea.flickable: Controls.TextArea {
                            id: transcriptArea
                            text: ""
                            textFormat: TextEdit.RichText
                            readOnly: true
                            selectByMouse: true
                            wrapMode: TextEdit.Wrap
                            onLinkActivated: function(link) {
                                const prefix = "lamer-speak://"
                                if (link.startsWith(prefix))
                                    bridge.readAloud(link.substring(prefix.length))
                            }
                            HoverHandler {
                                cursorShape: transcriptArea.hoveredLink.startsWith("lamer-speak://")
                                    ? Qt.PointingHandCursor : Qt.IBeamCursor
                            }
                            color: "#e3edf6"
                            selectedTextColor: "#ffffff"
                            selectionColor: "#286d78"
                            font.pixelSize: 11
                            background: null

                        }
                    }

                    Controls.ToolButton {
                        id: scrollTranscriptToTopButton
                        anchors.top: parent.top
                        anchors.right: parent.right
                        anchors.topMargin: 8
                        anchors.rightMargin: 8
                        width: 26
                        height: 26
                        padding: 0
                        background: null
                        z: 2
                        enabled: transcriptFlick.contentY > 1
                        Accessible.name: "Scroll chat to the oldest message"
                        Controls.ToolTip.text: "Scroll to the top of the chat"
                        Controls.ToolTip.visible: hovered
                        contentItem: Image {
                            source: Qt.resolvedUrl("../images/ui-sprites/icon-up-arrow.png")
                            width: 22
                            height: 22
                            anchors.centerIn: parent
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            opacity: scrollTranscriptToTopButton.enabled ? 1.0 : 0.45
                        }
                        onClicked: {
                            transcriptFlick.cancelFlick()
                            transcriptFlick.contentY = 0
                            transcriptFlick.transcriptUpdatePending = false
                        }
                    }

                    Controls.ToolButton {
                        id: scrollTranscriptToBottomButton
                        anchors.bottom: parent.bottom
                        anchors.right: parent.right
                        anchors.bottomMargin: 8
                        anchors.rightMargin: 8
                        width: 26
                        height: 26
                        padding: 0
                        background: null
                        z: 2
                        enabled: transcriptFlick.contentY <
                                 transcriptFlick.contentHeight - transcriptFlick.height - 1
                        Accessible.name: "Scroll chat to the newest message"
                        Controls.ToolTip.text: "Scroll to the bottom of the chat"
                        Controls.ToolTip.visible: hovered
                        contentItem: Image {
                            source: Qt.resolvedUrl("../images/ui-sprites/icon-down-arrow.png")
                            width: 22
                            height: 22
                            anchors.centerIn: parent
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            opacity: scrollTranscriptToBottomButton.enabled ? 1.0 : 0.45
                        }
                        onClicked: {
                            transcriptFlick.cancelFlick()
                            transcriptFlick.contentY = Math.max(
                                0, transcriptFlick.contentHeight - transcriptFlick.height)
                            transcriptFlick.transcriptUpdatePending = false
                        }
                    }

                    Connections {
                        target: bridge
                        function onTranscriptHtmlChanged() {
                            transcriptFlick.replaceTranscript(bridge.transcriptHtml)
                            popup.scheduleContextCount()
                        }
                        function onMessageAccepted(message) {
                            if (promptField.text.trim() === message)
                                promptField.clear()
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 26
                    spacing: 5
                    Text {
                        text: "CONTEXT"
                        color: "#88a2b7"
                        font.pixelSize: 8
                        font.bold: true
                        font.letterSpacing: 0.9
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: (bridge.contextCountExact ? "" : "~") +
                              Number(bridge.contextTokens).toLocaleString(Qt.locale()) + " / " +
                              Number(bridge.contextSize).toLocaleString(Qt.locale()) + " tokens"
                        color: bridge.contextTokens >= bridge.contextSize * 0.9 ? "#f0a19a" :
                               (bridge.contextTokens >= bridge.contextSize * 0.72 ? "#e2bd82" : "#83d0c7")
                        font.pixelSize: 9
                        font.bold: true
                        Controls.ToolTip.text: "Complete input context: system prompt, retained chat history after trimming, current draft, and attached text. Exact chat-template counts remain available during generation; ~ marks a fallback estimate."
                        Controls.ToolTip.visible: hovered
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: !bridge.modelReady && bridge.modelNames.length === 0
                    text: "No GGUF models found in ~/AI/models. Use STUDIO below to browse for a model."
                    color: "#b5a080"
                    font.pixelSize: 9
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 7
                    Controls.ToolButton {
                        id: toolsButton
                        text: ""
                        implicitWidth: 30
                        implicitHeight: 30
                        width: 30
                        height: 30
                        padding: 0
                        spacing: 0
                        Layout.fillWidth: false
                        Layout.fillHeight: false
                        Layout.minimumWidth: 30
                        Layout.maximumWidth: 30
                        Layout.preferredWidth: 30
                        Layout.minimumHeight: 30
                        Layout.maximumHeight: 30
                        Layout.preferredHeight: 30
                        Layout.alignment: Qt.AlignVCenter
                        enabled: bridge.connected
                        Accessible.name: "Choose Gemma tools"
                        Controls.ToolTip.text: "Choose tools Gemma may use in this conversation"
                        Controls.ToolTip.visible: hovered
                        onClicked: toolsMenu.open()
                        contentItem: Item {
                            Text {
                                anchors.centerIn: parent
                                text: "+"
                                color: toolsButton.hovered || toolsButton.down ? "#d9ffff" : "#a9d9dc"
                                font.pixelSize: 19
                                font.weight: Font.DemiBold
                            }
                        }
                        background: Rectangle {
                            radius: width / 2
                            color: toolsButton.down ? "#24505b" : (toolsButton.hovered ? "#1b3948" : "#142332")
                            border.width: 1
                            border.color: toolsButton.hovered ? "#5fb8b8" : "#3a5267"
                        }
                        Controls.Menu {
                            id: toolsMenu
                            x: 0
                            y: -height - 6
                            width: 238
                            Controls.MenuItem {
                                text: "Save Text to File"
                                checkable: true
                                checked: bridge.enabledTools.indexOf("save_text_to_file") >= 0
                                onTriggered: bridge.setToolEnabled("save_text_to_file", checked)
                            }
                            Controls.MenuSeparator { }
                            Controls.MenuItem {
                                text: "List Source Files"
                                checkable: true
                                checked: bridge.enabledTools.indexOf("list_source_files") >= 0
                                onTriggered: bridge.setToolEnabled("list_source_files", checked)
                            }
                            Controls.MenuItem {
                                text: "Read Source File"
                                checkable: true
                                checked: bridge.enabledTools.indexOf("read_source_file") >= 0
                                onTriggered: bridge.setToolEnabled("read_source_file", checked)
                            }
                            Controls.MenuItem {
                                text: "Search Source Code"
                                checkable: true
                                checked: bridge.enabledTools.indexOf("search_source_code") >= 0
                                onTriggered: bridge.setToolEnabled("search_source_code", checked)
                            }
                            Controls.MenuItem {
                                text: "Run Terminal Command"
                                checkable: true
                                checked: bridge.enabledTools.indexOf("run_terminal_command") >= 0
                                onTriggered: bridge.setToolEnabled("run_terminal_command", checked)
                            }
                        }
                    }
                    Controls.ScrollView {
                        id: promptScroll
                        Layout.fillWidth: true
                        Layout.minimumWidth: 120
                        Layout.minimumHeight: 44
                        Layout.maximumHeight: 112
                        Layout.preferredHeight: Math.min(112, Math.max(44,
                            promptField.contentHeight + promptField.topPadding +
                            promptField.bottomPadding + 4))
                        padding: 0
                        clip: true

                        Controls.TextArea {
                            id: promptField
                            width: promptScroll.availableWidth
                            height: Math.max(promptScroll.availableHeight, implicitHeight)
                            implicitHeight: contentHeight + topPadding + bottomPadding + 4
                            enabled: !bridge.pluginActive
                            placeholderText: bridge.modelReady ? "Ask Gemma something…" : "Type here, then load a model to send…"
                            wrapMode: TextEdit.Wrap
                            verticalAlignment: TextEdit.AlignTop
                            selectByMouse: true
                            font.pixelSize: 12
                            color: "#edf3f8"
                            onTextChanged: popup.scheduleContextCount()

                            Keys.onPressed: function(event) {
                                if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                                    if (event.modifiers & Qt.ShiftModifier)
                                        return

                                    event.accepted = true
                                    popup.sendPrompt()
                                }
                            }

                            background: Rectangle {
                                radius: 10
                                color: "#142332"
                                border.color: promptField.activeFocus ? "#5fb8b8" : "#3a5267"
                            }
                        }
                    }
                    Controls.Button {
                        id: clearChatButton
                        objectName: "clearChatButton"
                        text: "CLEAR"
                        Layout.minimumWidth: 76
                        Layout.preferredWidth: 76
                        Layout.maximumWidth: 76
                        Layout.minimumHeight: 50
                        Layout.preferredHeight: 50
                        Layout.maximumHeight: 50
                        padding: 0
                        background: null
                        contentItem: Image {
                            source: Qt.resolvedUrl("../images/ui-sprites/button-clear.png")
                            width: 70
                            height: 46
                            anchors.centerIn: parent
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            opacity: clearChatButton.enabled ? 1.0 : 0.48
                        }
                        Accessible.name: "Clear chat history and conversation context"
                        enabled: bridge.connected && !bridge.busy
                        Controls.ToolTip.text: "Clear the transcript and reset the shared conversation context"
                        Controls.ToolTip.visible: hovered
                        onClicked: bridge.clearConversation()
                    }
                    Controls.Button {
                        id: sendButton
                        text: "SEND"
                        Layout.minimumWidth: 76
                        Layout.preferredWidth: 76
                        Layout.maximumWidth: 76
                        Layout.minimumHeight: 50
                        Layout.preferredHeight: 50
                        Layout.maximumHeight: 50
                        padding: 0
                        background: null
                        contentItem: Image {
                            source: Qt.resolvedUrl("../images/ui-sprites/button-send.png")
                            width: 70
                            height: 46
                            anchors.centerIn: parent
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            opacity: sendButton.enabled ? 1.0 : 0.48
                        }
                        highlighted: true
                        enabled: bridge.modelReady && !bridge.busy && promptField.text.trim().length > 0
                        Accessible.name: "Send message to Gemma"
                        Controls.ToolTip.text: "Send message to Gemma"
                        Controls.ToolTip.visible: hovered
                        onClicked: popup.sendPrompt()
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: bridge.errorMessage.length > 0
                    text: bridge.errorMessage
                    color: "#f0a29b"
                    font.pixelSize: 9
                    wrapMode: Text.WordWrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: "ONE MODEL · ONE CONVERSATION · YOUR MACHINE"
                        color: "#71879b"
                        font.pixelSize: 8
                        font.bold: true
                        font.letterSpacing: 0.7
                    }
                    Controls.ToolButton {
                        text: "STUDIO"
                        implicitWidth: 76
                        implicitHeight: 34
                        padding: 0
                        background: null
                        Accessible.name: "Open the full Lamer AI studio"
                        contentItem: Image {
                            source: Qt.resolvedUrl("../images/ui-sprites/studio.png")
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                        }
                        Controls.ToolTip.text: "Open the full Lamer AI studio"
                        Controls.ToolTip.visible: hovered
                        onClicked: bridge.toggleDesktopApp()
                    }
                }
            }
        }

    }


    Component.onDestruction: bridge.setWidgetVisible(false)

    onExpandedChanged: {
        console.info("[Lamer AI] Popup expanded state changed: " + root.expanded)
        bridge.setWidgetVisible(root.expanded)
        if (root.expanded) {
            bridge.refresh()
            transcriptFlick.scheduleFollowOutput()
            popup.scheduleContextCount()
            popup.promptFocusRetries = 0
            popup.promptFocusTimer.restart()
        }
    }

    Timer {
        interval: 1000
        repeat: true
        running: root.expanded
        onTriggered: bridge.refresh()
    }
}
