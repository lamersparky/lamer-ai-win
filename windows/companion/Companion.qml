import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 390
    height: 620
    minimumWidth: 330
    minimumHeight: 420
    visible: true
    title: "LAMER-AI // COMPANION"
    color: "#11191d"

    property string modelName: "No model selected"
    property string modelState: "OFFLINE"
    property int contextUsed: 0
    property int contextLimit: 0
    property bool unreadReply: false

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 68
            radius: 10
            color: "#1b292d"
            border.color: "#3e6660"
            RowLayout {
                anchors.fill: parent
                anchors.margins: 12
                ColumnLayout {
                    spacing: 2
                    Label { text: "LAMER-AI"; color: "#d5eee5"; font.bold: true; font.pixelSize: 17 }
                    Label { text: "A little space to think bigger"; color: "#89aaa0"; font.pixelSize: 10 }
                }
                Item { Layout.fillWidth: true }
                Rectangle {
                    width: 9; height: 9; radius: 5
                    color: root.unreadReply ? "#e8b75f" : "#70b89c"
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Label { text: root.modelName; color: "#c7d7d2"; elide: Text.ElideRight; Layout.fillWidth: true }
            Label { text: root.modelState; color: "#8dc9ad"; font.bold: true }
        }

        ScrollView {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            TextArea {
                id: transcript
                readOnly: true
                wrapMode: TextEdit.Wrap
                color: "#d4e0dc"
                text: "Companion interface shell.\n\nThe Windows IPC adapter is defined in windows/ipc and must be connected to the shared application state before this view is considered operational."
                background: Rectangle { color: "#172126"; radius: 8; border.color: "#30434a" }
            }
        }

        Label {
            text: root.contextUsed + " / " + root.contextLimit + " context tokens"
            color: "#8fa9a2"
            font.pixelSize: 10
        }

        RowLayout {
            Layout.fillWidth: true
            TextField {
                id: prompt
                Layout.fillWidth: true
                placeholderText: "Message the local model…"
                color: "#e2ece8"
                background: Rectangle { color: "#1b292d"; radius: 7; border.color: "#45635d" }
            }
            Button { text: "SEND"; enabled: prompt.text.trim().length > 0 }
        }
    }
}
