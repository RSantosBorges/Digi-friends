pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as Controls
import "Dueto.js" as Lines
import "DigiEngine" as Native

Item {
    id: pet
    Native.Behavior { id: engine }
    required property Item stage
    required property bool active
    required property bool paused
    required property bool pairBusy
    required property string accountName
    required property string language
    property bool isGrowlmon: false
    readonly property string petName: isGrowlmon ? "Growlmon" : "Veemon"
    readonly property string assetFolder: isGrowlmon ? "growlmon" : "veemon"
    readonly property var choices: language === "pt" ? (isGrowlmon ? Lines.growlmon : Lines.veemon)
        : Lines.localized[language].solo[isGrowlmon ? 2 : 1]
    property bool languageReady: false
    onLanguageChanged: {
        if (!languageReady) return
        endSpeech.stop()
        speaking = false
        reply = ""
        line = ({text:""})
        lastLine = -1
    }
    function wording(portuguese, english, spanish) {
        return language === "en" ? english : language === "es" ? spanish : portuguese
    }
    property bool dragging: false
    property bool pressed: false
    property bool speaking: false
    property bool sitting: false
    property bool backstage: false
    property bool facingRight: false
    property int gait: 0
    property int portrait: 0
    property int lastLine: -1
    property real targetY: 0
    property real approachX: x
    property real approachY: y
    property bool approaching: false
    property bool arrived: false
    property real lift: 0
    property bool crouching: false
    property bool hurt: false
    property string reply: ""
    property var line: ({text:""})
    readonly property bool free: active && !paused && !pairBusy && !pressed && !speaking && !sitting && !jump.running && !hurt
    readonly property bool readyToMeet: free && !backstage
    readonly property bool options: speaking && !reply && !!line.yes && !crouching
    readonly property bool showLarge: (speaking || hurt) && !dragging
    readonly property bool moving: free || (approaching && !arrived && !pressed)
    readonly property int offset: facingRight ? 3 : 0
    readonly property int frameNo: moving ? (gait % 2 ? 1 : 2) : 0
    readonly property int walkFrame: backstage ? offset + (moving ? 1 + (gait % 2) : 0)
        : (facingRight ? 5 - frameNo : frameNo)
    signal interrupted()
    signal meetRequested()
    signal hideRequested()
    signal pauseRequested()
    width: isGrowlmon ? 130 : 106
    height: 126
    z: isGrowlmon ? 32 : 31
    parent: stage
    visible: active && stage !== null
    readonly property real maxX: Math.max(8, (stage ? stage.width : 0) - width - 10)
    readonly property real minY: Math.min(maxY, Math.max(42, (stage ? stage.height : 0) * .62 - height))
    readonly property real maxY: Math.max(12, (stage ? stage.height : 0) - height - 70)

    function clampX(value) { return Math.max(8, Math.min(maxX, value)) }
    function clampY(value) { return Math.max(minY, Math.min(maxY, value)) }
    function seed() {
        if (!stage) return
        x = clampX(stage.width * (isGrowlmon ? .83 : .67))
        y = clampY(minY + (maxY - minY) * (isGrowlmon ? .72 : .58))
        targetY = y
    }
    function say(row, click) {
        if (!active) return
        line = Array.isArray(row) ? Lines.phrase(row) : {text:row}
        backstage = false
        sitting = false
        portrait = 0
        reply = ""
        speaking = true
        if (click) jump.restart()
        endSpeech.interval = line.yes ? 11500 : 3550
        endSpeech.restart()
    }
    function solo(click) {
        lastLine = engine.pick(choices.length, lastLine, Math.random())
        say(choices[lastLine], click)
    }
    function answer(yes) {
        if (!options) return
        reply = yes ? line.replyYes : line.replyNo
        endSpeech.interval = 4100
        endSpeech.restart()
    }
    function clearPair() {
        approaching = false
        arrived = false
        endSpeech.stop()
        speaking = false
        if (hurt) { hurtClock.stop(); hurt = false }
    }
    function hop() {
        sitting = false
        backstage = false
        jump.restart()
    }
    function recoil() {
        sitting = false
        speaking = false
        backstage = false
        hurt = true
        hurtClock.restart()
        jump.restart()
    }
    function rest() {
        sitting = true
        sitEnd.restart()
    }
    function step() {
        if (approaching) {
            const dx = approachX - x
            if (Math.abs(dx) > 3) facingRight = dx > 0
            x = clampX(engine.step(x, approachX, 6.2))
            y = Math.max(10, Math.min(maxY + 60, engine.step(y, approachY, 5)))
            arrived = Math.abs(approachX - x) <= 7 && Math.abs(approachY - y) <= 5
            return
        }
        const edge = Math.min(maxX, 52)
        if (backstage) {
            y = Math.max(minY, y - 1.1)
            return
        }
        x = clampX(x + (facingRight ? 1 : -1) * (isGrowlmon ? 1.24 : 1.82))
        if ((facingRight && x >= maxX - 2) || (!facingRight && x <= edge)) {
            facingRight = !facingRight
            targetY = minY + (maxY - minY) * (.18 + Math.random() * .7)
        }
        y += Math.max(-.72, Math.min(.72, targetY - y))
    }
    function resetMotion() {
        speaking = false; dragging = false; pressed = false; sitting = false; backstage = false
        approaching = false; arrived = false; hurt = false
        jump.stop(); lift = 0; crouching = false
    }
    Component.onCompleted: { seed(); languageReady = true }
    onStageChanged: seed()
    onMaxXChanged: if (stage) x = clampX(x)
    onMaxYChanged: if (stage) { y = clampY(y); targetY = clampY(targetY) }
    onActiveChanged: if (!active) resetMotion()
    onPausedChanged: if (paused) resetMotion()
    Timer { interval: 32; repeat: true; running: pet.moving && pet.active; onTriggered: pet.step() }
    Timer { interval: 116; repeat: true; running: pet.moving || pet.dragging; onTriggered: ++pet.gait }
    Timer { interval: 184; repeat: true; running: pet.speaking; onTriggered: pet.portrait = (pet.portrait+1)%3 }
    Timer { id: endSpeech; onTriggered: pet.speaking = false }
    Timer { id: hurtClock; interval: 730; onTriggered: pet.hurt = false }
    Timer { id: sitEnd; interval: 2750; onTriggered: pet.sitting = false }
    Timer { id: turnEnd; interval: 1050; onTriggered: { pet.backstage = false; pet.targetY = pet.y } }
    Timer {
        interval: pet.isGrowlmon ? 31000 : 23000; repeat: true; running: pet.active && !pet.paused
        onTriggered: if (pet.free) { if (Math.random() < .26) { pet.backstage = true; turnEnd.restart() } else pet.rest() }
    }
    Timer {
        interval: pet.isGrowlmon ? 57000 : 34000; repeat: true; running: pet.active && !pet.paused
        onTriggered: if (pet.free && !pet.backstage) pet.solo(false)
    }
    SequentialAnimation {
        id: jump
        PropertyAction { target: pet; property: "crouching"; value: true }
        PauseAnimation { duration: 115 }
        PropertyAction { target: pet; property: "crouching"; value: false }
        NumberAnimation { target: pet; property: "lift"; to: -38; duration: 165; easing.type: Easing.OutQuad }
        NumberAnimation { target: pet; property: "lift"; to: 0; duration: 205; easing.type: Easing.InQuad }
    }
    readonly property string smallPose: crouching ? "crouch" : (dragging ? (gait%3===0 ? "crouch" : "hop")
        : jump.running ? "hop" : sitting ? "sit" : (backstage ? "back-" : "front-") + walkFrame)
    readonly property string largePose: hurt ? "damage" : jump.running ? "portrait-hop" : "portrait-" + portrait
    Repeater {
        model: ["front-0","front-1","front-2","front-3","front-4","front-5",
            "back-0","back-1","back-2","back-3","back-4","back-5","sit","hop","crouch",
            "portrait-0","portrait-1","portrait-2","portrait-hop","damage"]
        delegate: Image {
            required property string modelData
            readonly property bool large: modelData.startsWith("portrait") || modelData === "damage"
            source: Qt.resolvedUrl(pet.assetFolder + "/" + modelData + ".png")
            smooth: false
            width: large ? (pet.isGrowlmon ? 160 : 136) : (pet.isGrowlmon ? 118 : 88)
            height: large ? (pet.isGrowlmon ? 143 : 124) : (pet.isGrowlmon ? 111 : 90)
            x: (pet.width-width)/2
            y: pet.height-height-6 + pet.lift + (pet.dragging && pet.gait%3!==0 ? -11 : 0)
            mirror: large ? (modelData === "damage" ? !pet.facingRight : pet.facingRight) : (modelData === "hop" || modelData === "crouch") && pet.facingRight
            visible: large ? pet.showLarge && pet.largePose===modelData : !pet.showLarge && pet.smallPose===modelData
            fillMode: Image.PreserveAspectFit
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: (pet.options ? -91 : -51) - (pet.isGrowlmon ? 21 : 0)
        width: 218; height: pet.options ? 76 : 46
        radius: 12; color: "#f3203653"; border.color: "#a7dcff"; z: 2
        visible: pet.speaking && !pet.crouching
        ColumnLayout {
            anchors.fill: parent; anchors.margins: 4; spacing: 2
            Text {
                Layout.fillWidth: true; Layout.fillHeight: true
                horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap; color: "#f5fcff"; font.pixelSize: 12
                text: Lines.personalize(pet.reply || pet.line.text, pet.accountName)
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                visible: pet.options
                Controls.Button { text: pet.line.yes || ""; focusPolicy: Qt.NoFocus; onClicked: pet.answer(true) }
                Controls.Button { text: pet.line.no || ""; focusPolicy: Qt.NoFocus; onClicked: pet.answer(false) }
            }
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 16; width: label.implicitWidth+18; height: 22; radius: 10
        color: "#d922344a"; border.color: "#6898d9de"
        visible: !pet.showLarge && (cursor.containsMouse || pet.paused)
        Text { id: label; anchors.centerIn: parent; color: "#e8fcff"; font.pixelSize: 11
            text: pet.paused ? pet.petName + "  ·  " + pet.wording("Pausado", "Paused", "En pausa") : pet.petName }
    }
    MouseArea {
        id: cursor
        x: 15; y: 29; width: 76; height: 91
        hoverEnabled: true; preventStealing: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor
        property point origin: Qt.point(0,0)
        property point offsetAtPress: Qt.point(0,0)
        onPressed: mouse => {
            if (mouse.button !== Qt.LeftButton || !pet.stage) return
            pet.interrupted()
            pet.sitting = false; pet.backstage = false
            pet.pressed = true
            origin = mapToItem(pet.stage,mouse.x,mouse.y)
            offsetAtPress = Qt.point(origin.x-pet.x,origin.y-pet.y)
        }
        onPositionChanged: mouse => {
            if (!pet.pressed || !pet.stage) return
            const p = mapToItem(pet.stage,mouse.x,mouse.y)
            if (!pet.dragging && Math.hypot(p.x-origin.x,p.y-origin.y) >= 8) {
                pet.dragging = true; pet.speaking = false
                jump.stop(); pet.crouching = false; pet.lift = 0
            }
            if (pet.dragging) {
                const nextX = pet.clampX(p.x-offsetAtPress.x)
                if (Math.abs(nextX-pet.x)>1) pet.facingRight = nextX>pet.x
                pet.x = nextX
                pet.y = Math.max(96,Math.min(pet.stage.height-pet.height-12,p.y-offsetAtPress.y))
                pet.targetY = pet.clampY(pet.y)
            }
        }
        onReleased: mouse => {
            if (mouse.button === Qt.RightButton) { petMenu.popup(pet); return }
            if (!pet.pressed) return
            const moved = pet.dragging
            pet.pressed = false; pet.dragging = false
            if (moved) pet.rest()
            else pet.solo(true)
        }
        onCanceled: { pet.pressed = false; pet.dragging = false }
    }
    Controls.Menu {
        id: petMenu
        Controls.MenuItem { text: pet.isGrowlmon ? pet.wording("Chamar a turma", "Invite the group", "Invitar al grupo") : pet.wording("Chamar Lopmon", "Invite Lopmon", "Invitar a Lopmon"); enabled: !pet.paused; onTriggered: pet.meetRequested() }
        Controls.MenuItem { text: pet.paused ? pet.wording("Retomar a turma", "Resume the group", "Reanudar al grupo") : pet.wording("Pausar a turma", "Pause the group", "Pausar al grupo"); onTriggered: pet.pauseRequested() }
        Controls.MenuItem { text: pet.wording("Guardar ", "Hide ", "Ocultar a ") + pet.petName; onTriggered: pet.hideRequested() }
    }
}
