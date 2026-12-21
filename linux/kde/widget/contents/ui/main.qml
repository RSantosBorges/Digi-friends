pragma ComponentBehavior: Bound
import QtQuick
import "Dueto.js" as Lines
import "DigiEngine" as Native
import QtQuick.Layouts
import QtQml.Models
import org.kde.taskmanager as TaskManager
import QtQuick.Controls as Controls
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore

PlasmoidItem {
    id: root
    Native.Behavior { id: engine }
    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    preferredRepresentation: fullRepresentation
    readonly property Item stage: findStage()
    readonly property var preferences: Plasmoid.configuration
    readonly property bool paused: !!preferences.paused
    readonly property bool tucked: !!preferences.tuckedAway
    readonly property bool walking: !paused && !tucked && !fullscreenBlocked && visible && stage !== null
    readonly property bool veemonHidden: !!preferences.veemonHidden
    readonly property bool growlmonHidden: !!preferences.growlmonHidden
    readonly property string language: preferences.language === "en" || preferences.language === "es" ? preferences.language : "pt"
    readonly property var localeCatalog: language === "pt" ? null : Lines.localized[language]
    readonly property string accountName: preferences.accountName || wording("amigo", "friend", "amigo")
    property bool languageReady: false
    Component.onCompleted: languageReady = true
    onLanguageChanged: {
        if (!languageReady) return
        stopEncounter()
        requestKind = -1
        lastScenes = ({})
        speechEnd.stop()
        retryGreeting.stop()
        speaking = false
        pairLine = ""
        replyText = ""
        clickGreeting = false
        lineIndex = 0
        lastClickLine = -1
        automaticCount = 0
    }
    function wording(portuguese, english, spanish) {
        return language === "en" ? english : language === "es" ? spanish : portuguese
    }
    readonly property int availableMask: walking ? 1 | (veemonHidden ? 0 : 2) | (growlmonHidden ? 0 : 4) : 0
    readonly property int partyRequest: preferences.partyRequest
    readonly property int lopmonGrowlmonRequest: preferences.lopmonGrowlmonRequest
    readonly property int veemonGrowlmonRequest: preferences.veemonGrowlmonRequest
    readonly property int trioRequest: preferences.trioRequest
    onPartyRequestChanged: if (partyRequest > 0) queueEncounter(3)
    onLopmonGrowlmonRequestChanged: if (lopmonGrowlmonRequest > 0) queueEncounter(5)
    onVeemonGrowlmonRequestChanged: if (veemonGrowlmonRequest > 0) queueEncounter(6)
    onTrioRequestChanged: if (trioRequest > 0) queueEncounter(7)
    onAvailableMaskChanged: {
        if (inEncounter && !canMeet(encounterMask)) stopEncounter()
        if (requestKind > 0 && !canMeet(requestKind)) requestKind = -1
        if (!canMeet(0)) requestKind = -1
    }
    property int requestKind: -1 // none, automatic (0), or a specific participant mask
    property int encounterMask: 0
    property int encounterPhase: 0 // approach, dialogue, then gesture
    readonly property bool inEncounter: encounterPhase > 0
    readonly property bool lopmonInEncounter: (encounterMask & 1) !== 0
    property int lastPair: 0
    property var lastScenes: ({})
    property var encounter: null
    property string pairLine: ""
    property int taskRevision: 0
    TaskManager.TasksModel {
        id: taskModel
        filterByCurrentVirtualDesktop: true
        filterByActivity: true
        filterMinimized: true
        groupMode: TaskManager.TasksModel.GroupDisabled
    }
    component TaskFlag : QtObject {
        required property var model
        readonly property bool activelyFullscreen: !!model.IsWindow && !!model.IsActive && !!model.IsFullScreen
    }
    Instantiator {
        id: taskRows
        model: taskModel
        delegate: TaskFlag {}
        onObjectAdded: root.taskRevision++
        onObjectRemoved: root.taskRevision++
    }
    readonly property bool fullscreenBlocked: {
        const revision = taskRevision
        for (let i = 0; i < taskRows.count; ++i) {
            if ((taskRows.objectAt(i) as TaskFlag)?.activelyFullscreen) return true
        }
        return false
    }
    onFullscreenBlockedChanged: {
        console.info("Lopmon: pausa de tela cheia =", fullscreenBlocked)
        if (fullscreenBlocked) {
            root.speaking = false
            root.dragging = false
            root.pressedPet = false
            dragPrep.stop()
            hop.stop()
            root.hopCrouch = false
            root.hopOffset = 0
        }
    }
    property int pose: 0
    property bool facingRight: true
    property bool speaking: false
    property bool clickGreeting: false
    property bool hopCrouch: false
    readonly property bool crouching: hopCrouch || dragPrep.running
    property bool dragging: false
    property bool resting: false
    property bool pressedPet: false
    property bool sitting: false
    property bool backTurn: false
    property int backCount: 0
    readonly property bool strolling: walking && !lopmonInEncounter && !speaking && !hop.running && !pressedPet && !resting && !sitting
    readonly property int spriteFrame: {
        if (crouching) return 12
        if (dragging) return pose === 2 || pose === 3 ? 13 : pose === 4 ? 14 : 12
        if (lopmonInEncounter && hop.running) return 13
        if (sitting) return 14
        if (!strolling) return backTurn ? (facingRight ? 11 : 6) : (facingRight ? 5 : 0)
        if (backTurn) return facingRight ? (pose % 2 ? 9 : 10) : (pose % 2 ? 7 : 8)
        return facingRight ? (pose % 2 ? 3 : 4) : (pose % 2 ? 1 : 2)
    }
    property int portraitPose: 0
    property int lineIndex: 0
    property real hopOffset: 0
    readonly property var phrases: localeCatalog ? localeCatalog.solo[0].map(Lines.phrase) : ([
        {text:"Oi, {usuario}! Tudo bem por aí?"},
        {text:"Olha meu pulinho!"},
        {text:"Só dando uma voltinha."},
        {text:"Pausa pra tomar água?", yes:"Bora", no:"Daqui a pouco", replyYes:"Boa! Eu espero aqui.", replyNo:"Combinado. Sem pressa!"},
        {text:"Quer ver minhas orelhas de perto?", yes:"Quero", no:"Agora não", replyYes:"São enormes, né?", replyNo:"Elas ficam por aqui."},
        {text:"Será que o Veemon tá dando outra volta?"},
        {text:"Dia bom pra ouvir música, né?", yes:"Demais", no:"Prefiro silêncio", replyYes:"Então aumenta um pouquinho!", replyNo:"Vou falar baixinho."},
        {text:"Hoje eu tô guardando esse cantinho."}
    ]).concat(Lines.lopmon.map(Lines.phrase))
    property string replyText: ""
    property int automaticCount: 0
    property int lastClickLine: -1
    readonly property var conversation: phrases[lineIndex] || phrases[0]
    readonly property bool canAnswer: speaking && !pairLine && !crouching && !replyText && !!conversation.yes
    readonly property bool showPortrait: speaking || (hopCrouch && clickGreeting)
    readonly property int activePortrait: hopCrouch ? 4 : clickGreeting && hop.running ? 3 : portraitPose

    function greet(fromClick) {
        if (root.fullscreenBlocked || root.tucked || !root.stage || (!fromClick && (root.paused || root.speaking || root.pressedPet || root.resting || root.sitting || root.backTurn))) return false
        if (fromClick) { root.sitting = false; root.backTurn = false }
        root.replyText = ""
        root.clickGreeting = fromClick
        if (fromClick) hop.restart()
        root.speaking = true
        root.portraitPose = 0
        speechEnd.interval = root.conversation.yes ? 11500 : 5200
        speechEnd.restart()
        return true
    }
    function answer(yes) {
        if (!canAnswer) return
        replyText = yes ? conversation.replyYes : conversation.replyNo
        portraitPose = 0
        speechEnd.interval = 4200
        speechEnd.restart()
    }
    Timer {
        interval: root.automaticCount === 0 ? 9000 : 29000
        repeat: false
        running: root.walking && !root.speaking && !root.lopmonInEncounter
        onTriggered: {
            if (root.automaticCount > 0) {
                root.lineIndex = engine.pick(root.phrases.length, root.lineIndex, Math.random())
            } else root.lineIndex = 0
            if (root.greet(false)) {
                root.automaticCount++
                console.info("Lopmon: balão automático exibido")
            } else retryGreeting.restart()
        }
    }
    Timer {
        id: retryGreeting
        interval: 2200
        onTriggered: if (root.walking && !root.speaking && !root.lopmonInEncounter) {
            if (root.greet(false)) root.automaticCount++
            else retryGreeting.restart()
        }
    }
    Timer { id: speechEnd; interval: 5200; onTriggered: root.speaking = false }
    Timer {
        interval: 185; repeat: true
        running: root.speaking && !root.fullscreenBlocked && !hop.running
        onTriggered: root.portraitPose = (root.portraitPose + 1) % 3
    }
    Timer {
        id: sitClock
        interval: 23000 + Math.round(Math.random() * 24000)
        running: root.walking
        repeat: true
        onTriggered: if (root.strolling && !root.backTurn) {
            root.sitting = true
            sitEnd.restart()
        }
    }
    Timer { id: sitEnd; interval: 3600; onTriggered: root.sitting = false }
    Timer {
        interval: 105000; repeat: true; running: root.walking
        onTriggered: if (root.strolling && companion.y > companion.topBound + 35) {
            root.backTurn = true
            root.backCount = 0
        }
    }
    Timer { id: dragPrep; interval: 110 }
    Timer { id: dropRest; interval: 1600; onTriggered: root.resting = false }
    Timer { interval: 90; repeat: true; running: root.dragging; onTriggered: root.pose = (root.pose + 1) % 6 }
    onTuckedChanged: if (tucked) root.speaking = false
    onPausedChanged: if (paused) root.speaking = false
    SequentialAnimation {
        id: hop
        PropertyAction { target: root; property: "hopCrouch"; value: true }
        PauseAnimation { duration: 125 }
        PropertyAction { target: root; property: "hopCrouch"; value: false }
        NumberAnimation { target: root; property: "hopOffset"; to: -42; duration: 170; easing.type: Easing.OutQuad }
        NumberAnimation { target: root; property: "hopOffset"; to: 0; duration: 210; easing.type: Easing.InQuad }
    }

    Veemon {
        id: veemon
        stage: root.stage
        active: !root.tucked && !root.veemonHidden && !root.fullscreenBlocked && root.visible
        paused: root.paused
        accountName: root.accountName
        language: root.language
        pairBusy: (root.encounterMask & 2) !== 0
        onInterrupted: if (pairBusy) root.stopEncounter()
        onMeetRequested: root.queueEncounter(3)
        onHideRequested: root.preferences.veemonHidden = true
        onPauseRequested: root.togglePause()
        onArrivedChanged: root.checkArrival()
    }

    Veemon {
        id: growlmon
        isGrowlmon: true
        stage: root.stage
        active: !root.tucked && !root.growlmonHidden && !root.fullscreenBlocked && root.visible
        paused: root.paused
        accountName: root.accountName
        language: root.language
        pairBusy: (root.encounterMask & 4) !== 0
        onInterrupted: if (pairBusy) root.stopEncounter()
        onMeetRequested: root.queueEncounter(7)
        onHideRequested: root.preferences.growlmonHidden = true
        onPauseRequested: root.togglePause()
        onArrivedChanged: root.checkArrival()
    }
    function canMeet(mask) {
        return mask ? (availableMask & mask) === mask : availableMask > 1
    }
    function queueEncounter(mask) {
        if (canMeet(mask)) requestKind = mask
    }
    function stopEncounter() {
        if (!inEncounter) return
        duetStep.stop()
        if (encounterMask & 1) {
            pairLine = ""
            speaking = false
        }
        if (encounterMask & 2) veemon.clearPair()
        if (encounterMask & 4) growlmon.clearPair()
        encounterMask = 0
        encounterPhase = 0
    }
    function findMeetX(origin, voyager, farther, blocked) {
        return engine.meetX(origin, voyager.x, farther, voyager.maxX, blocked)
    }
    function setApproach(pet, x, y) {
        pet.arrived = false
        pet.approachX = x
        pet.approachY = y
        pet.approaching = true
    }
    function planMeeting(mask) {
        if (!canMeet(mask)) return null
        if ((mask & 1) && (!companion.ready || !strolling || backTurn)) return null
        if ((mask & 2) && !veemon.readyToMeet) return null
        if ((mask & 4) && !growlmon.readyToMeet) return null

        const anchor = (mask & 1) ? companion : veemon
        const veemonX = (mask & 2)
            ? ((mask & 1) ? findMeetX(anchor.x, veemon, 132, -1) : veemon.x) : -1
        const growlmonX = (mask & 4) ? findMeetX(anchor.x, growlmon, 152, veemonX) : -1
        if ((mask & 2) && (veemonX < 0 || anchor.y > veemon.maxY + 35)) return null
        if ((mask & 4) && (growlmonX < 0 || anchor.y > growlmon.maxY + 35)) return null
        if (anchor.y < 90) return null
        return {mask: mask, y: anchor.y, veemonX: veemonX, growlmonX: growlmonX}
    }
    function prepareEncounter() {
        if (inEncounter || requestKind < 0) return
        let meeting = requestKind > 0 ? planMeeting(requestKind) : null
        if (requestKind === 0) {
            if (Math.random() < .25) meeting = planMeeting(7)
            const pairs = [3, 5, 6]
            const previous = pairs.indexOf(lastPair)
            for (let offset = 1; offset <= pairs.length && !meeting; ++offset)
                meeting = planMeeting(pairs[(previous + offset) % pairs.length])
        }
        if (!meeting) return
        const mask = meeting.mask
        const pool = localeCatalog ? localeCatalog.scenes[mask] : Lines.scenesFor(mask)
        const which = engine.pick(pool.length, lastScenes[mask] ?? -1, Math.random())
        lastScenes[mask] = which
        if (mask !== 7) lastPair = mask
        encounter = pool[which]
        requestKind = -1
        encounterMask = mask
        encounterPhase = 1
        if (mask & 2) setApproach(veemon, meeting.veemonX, meeting.y)
        if (mask & 4) setApproach(growlmon, meeting.growlmonX, meeting.y)
        duetStep.interval = 18000
        duetStep.restart()
    }
    function checkArrival() {
        if (encounterPhase !== 1) return
        if ((encounterMask & 2) && !veemon.arrived) return
        if ((encounterMask & 4) && !growlmon.arrived) return
        if (encounterMask & 2) veemon.approaching = false
        if (encounterMask & 4) growlmon.approaching = false
        encounterPhase = 2
        console.info("DigiFriends: encontro iniciado, grupo " + encounterMask + ", idioma " + language)
        sayPart(0)
    }
    function sayPart(n) {
        const [who, text] = encounter.turns[n]
        const participants = [companion, veemon, growlmon]
        const speakerX = participants[who].x
        let listenerX = speakerX
        for (let i = 0; i < participants.length; ++i) {
            if (i === who || !(encounterMask & (1 << i))) continue
            const pet = participants[i]
            if (listenerX === speakerX || Math.abs(pet.x - speakerX) < Math.abs(listenerX - speakerX))
                listenerX = pet.x
            if (i === 0) facingRight = speakerX > pet.x
            else pet.facingRight = speakerX > pet.x
        }

        if (encounterMask & 2) veemon.speaking = false
        if (encounterMask & 4) growlmon.speaking = false
        if (who === 0) {
            facingRight = listenerX > speakerX
            pairLine = text
            clickGreeting = false
            replyText = ""
            portraitPose = 0
            speechEnd.stop()
            speaking = true
        } else {
            if (encounterMask & 1) {
                speaking = false
                pairLine = ""
            }
            const pet = participants[who]
            pet.facingRight = listenerX > speakerX
            pet.say(text, false)
        }
        duetStep.interval = 3150
        duetStep.restart()
    }
    function finalGesture() {
        const action = encounter.action
        const restingScene = action === "sit" || action === "rest"
        if (encounterMask & 1) {
            speaking = false
            pairLine = ""
            if (restingScene) { sitting = true; sitEnd.restart() }
            else hop.restart()
        }
        for (const pet of [veemon, growlmon]) {
            if (!(encounterMask & (pet.isGrowlmon ? 4 : 2))) continue
            pet.speaking = false
            if (restingScene) pet.rest()
            else if (action === (pet.isGrowlmon ? "roar" : "bump")) pet.recoil()
            else pet.hop()
        }
        const message = encounterMask === 7 ? "DigiFriends: cena do trio concluída" : "DigiFriends: cena da dupla concluída, grupo " + encounterMask
        console.info(message + ", idioma " + language)
        duetStep.interval = restingScene ? 3100 : 1000
        duetStep.restart()
    }
    Timer {
        interval: root.lastPair ? 49000 : 18500
        repeat: true
        running: root.canMeet(0) && !root.inEncounter && root.requestKind < 0
        onTriggered: root.queueEncounter(0)
    }
    Timer {
        interval: 850
        repeat: true
        running: root.requestKind >= 0 && !root.inEncounter
        onTriggered: root.prepareEncounter()
    }
    Timer {
        id: duetStep
        onTriggered: {
            const part = root.encounterPhase-1
            if (root.encounterPhase < 2 || part > root.encounter.turns.length) root.stopEncounter()
            else {
                root.encounterPhase++
                if (part < root.encounter.turns.length) root.sayPart(part)
                else root.finalGesture()
            }
        }
    }

    function findStage(): Item {
        let p = root.parent
        // Use a visual ancestor of this desktop applet, never a separate window.
        while (p) {
            if (p.width >= 500 && p.height >= 380)
                return p
            p = p.parent
        }
        return null
    }
    function togglePause() { preferences.paused = !paused }
    function toggleHide() { preferences.tuckedAway = !tucked }
    onStageChanged: if (companion) companion.begin()

    fullRepresentation: Item {
        Layout.minimumWidth: 40
        Layout.minimumHeight: 40
        Layout.preferredWidth: 40
        Layout.preferredHeight: 40
        Controls.ToolButton {
            anchors.fill: parent
            visible: root.tucked || !root.stage
            icon.name: "face-smile"
            Accessible.name: root.wording("Mostrar Lopmon", "Show Lopmon", "Mostrar a Lopmon")
            Controls.ToolTip.text: root.wording("Mostrar Lopmon", "Show Lopmon", "Mostrar a Lopmon")
            Controls.ToolTip.visible: hovered
            onClicked: {
                if (root.tucked) root.toggleHide()
                else petMenu.popup(this)
            }
        }
    }

    Item {
        id: companion
        parent: root.stage || root
        width: 106
        height: 126
        z: 30
        visible: !root.tucked && !root.fullscreenBlocked && root.visible && (root.stage !== null || root.width >= width)
        objectName: "prismLopmonPet"
        property bool ready: false
        readonly property real stageWidth: root.stage ? root.stage.width : width
        readonly property real stageHeight: root.stage ? root.stage.height : height
        readonly property real leftBound: Math.min(63, stageWidth * .1)
        readonly property real rightBound: Math.max(leftBound + 1, Math.min(stageWidth - width - 50, stageWidth * .72 - width))
        readonly property real topBound: Math.max(42, stageHeight * .63 - height)
        readonly property real bottomBound: Math.max(topBound, stageHeight - height - 90)
        property real targetY: 0
        function begin() {
            if (!root.stage) { ready = false; return }
            x = leftBound + (rightBound - leftBound) * .43
            y = topBound + (bottomBound - topBound) * .40
            targetY = y
            ready = true
        }
        function step() {
            if (!ready) begin()
            if (!ready) return
            if (root.backTurn) {
                y = Math.max(topBound, y - .84)
                if (++root.backCount >= 36 || y <= topBound) {
                    root.backTurn = false
                    targetY = y
                }
                return
            }
            if (x < leftBound - 1.65) { root.facingRight = true; x += 1.65 }
            else if (x > rightBound + 1.65) { root.facingRight = false; x -= 1.65 }
            else {
              x += root.facingRight ? 1.65 : -1.65
            if (x >= rightBound || x <= leftBound) {
                x = Math.max(leftBound, Math.min(rightBound, x))
                root.facingRight = x <= leftBound
                targetY = topBound + (bottomBound - topBound) * (.18 + Math.random() * .65)
            }
            }
            y = engine.step(y, targetY, .75)
        }
        Component.onCompleted: begin()
        Timer { interval: 32; repeat: true; running: root.strolling; onTriggered: companion.step() }
        Timer { interval: 120; repeat: true; running: root.strolling; onTriggered: root.pose = (root.pose + 1) % 6 }

        Repeater {
            model: 15
            delegate: Image {
                required property int index
                anchors.horizontalCenter: companion.horizontalCenter
                y: 24 + (root.crouching ? 0 : root.dragging ? (root.pose === 2 || root.pose === 3 ? -12 : -3) : root.hopOffset)
                width: 102; height: 96
                smooth: false
                source: Qt.resolvedUrl("lopmon/small-" + index + ".png")
                visible: !root.showPortrait && index === root.spriteFrame
                fillMode: Image.PreserveAspectFit
            }
        }
        Item {
            anchors.horizontalCenter: companion.horizontalCenter
            y: -94
            width: 212
            height: 208
            visible: root.showPortrait
            Repeater {
                model: 5
                delegate: Image {
                    required property int index
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: root.clickGreeting && hop.running ? -root.hopOffset : 0
                    width: 200; height: 116
                    source: Qt.resolvedUrl("lopmon/portrait-" + index + ".png")
                    smooth: false
                    visible: index === root.activePortrait
                }
            }
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: root.canAnswer ? 8 : 48
                width: 208
                height: root.canAnswer ? 76 : 43
                radius: 12
                visible: root.speaking && !root.crouching
                color: "#f3283652"
                border.color: "#e1a7e6dc"
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 5
                    spacing: 2
                    Text {
                        id: speech
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        wrapMode: Text.WordWrap
                        font.pixelSize: 12
                        text: Lines.personalize(root.pairLine || root.replyText || root.conversation.text, root.accountName)
                        color: "#f5fcf9"
                    }
                    RowLayout {
                        Layout.alignment: Qt.AlignHCenter
                        visible: root.canAnswer
                        Controls.Button {
                            text: root.conversation.yes || ""
                            focusPolicy: Qt.NoFocus
                            onClicked: root.answer(true)
                        }
                        Controls.Button {
                            text: root.conversation.no || ""
                            focusPolicy: Qt.NoFocus
                            onClicked: root.answer(false)
                        }
                    }
                }
            }
        }
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 3
            width: statusLabel.implicitWidth + 18
            height: 22
            radius: 10
            color: "#d922344a"
            border.color: "#6898d9de"
            visible: !root.speaking && (interaction.containsMouse || root.paused)
            Text {
                id: statusLabel
                anchors.centerIn: parent
                color: "#e8fcff"
                font.pixelSize: 11
                text: root.paused ? "Lopmon  ·  " + root.wording("Pausado", "Paused", "En pausa") : "Lopmon"
            }
        }
        MouseArea {
            id: interaction
            y: 24
            width: parent.width
            height: 96
            hoverEnabled: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            cursorShape: Qt.PointingHandCursor
            preventStealing: true
            property point pressPoint: Qt.point(0, 0)
            property point localPoint: Qt.point(0, 0)
            onPressed: mouse => {
                if (root.lopmonInEncounter) root.stopEncounter()
                root.backTurn = false
                root.sitting = false
                if (mouse.button !== Qt.LeftButton || !root.stage) return
                pressPoint = mapToItem(root.stage, mouse.x, mouse.y)
                localPoint = Qt.point(pressPoint.x - companion.x, pressPoint.y - companion.y)
                root.pressedPet = true
            }
            onPositionChanged: mouse => {
                if (!root.pressedPet || !root.stage) return
                const point = mapToItem(root.stage, mouse.x, mouse.y)
                if (!root.dragging && Math.hypot(point.x - pressPoint.x, point.y - pressPoint.y) >= 8) {
                    root.dragging = true
                    dragPrep.restart()
                    root.speaking = false
                    hop.stop()
                    root.hopCrouch = false
                    root.hopOffset = 0
                }
                if (root.dragging) {
                    const x = Math.max(8, Math.min(companion.stageWidth - companion.width - 8, point.x - localPoint.x))
                    if (Math.abs(x - companion.x) > 1) root.facingRight = x > companion.x
                    companion.x = x
                    companion.y = Math.max(100, Math.min(companion.stageHeight - companion.height - 12, point.y - localPoint.y))
                }
            }
            onReleased: mouse => {
                if (mouse.button === Qt.RightButton) { petMenu.popup(companion); return }
                if (!root.pressedPet) return
                const wasDragging = root.dragging
                root.dragging = false
                dragPrep.stop()
                root.pressedPet = false
                if (wasDragging) {
                    root.resting = true
                    root.pose = 0
                    dropRest.restart()
                } else {
                    root.lastClickLine = root.lastClickLine < 0 ? 1 : engine.pick(root.phrases.length, root.lastClickLine, Math.random())
                    root.lineIndex = root.lastClickLine
                    root.greet(true)
                }
            }
            onCanceled: { root.pressedPet = false; root.dragging = false; dragPrep.stop() }
        }
    }

    Controls.Menu {
        id: petMenu
        Controls.MenuItem { text: root.wording("Juntar o trio", "Gather the trio", "Reunir al trío"); enabled: root.canMeet(7); onTriggered: root.queueEncounter(7) }
        Controls.MenuItem { text: root.wording("Lopmon e Veemon", "Lopmon and Veemon", "Lopmon y Veemon"); enabled: root.canMeet(3); onTriggered: root.queueEncounter(3) }
        Controls.MenuItem { text: root.wording("Lopmon e Growlmon", "Lopmon and Growlmon", "Lopmon y Growlmon"); enabled: root.canMeet(5); onTriggered: root.queueEncounter(5) }
        Controls.MenuItem { text: root.wording("Veemon e Growlmon", "Veemon and Growlmon", "Veemon y Growlmon"); enabled: root.canMeet(6); onTriggered: root.queueEncounter(6) }
        Controls.MenuItem { text: root.paused ? root.wording("Voltar a passear", "Resume walking", "Volver a pasear") : root.wording("Pausar a dupla", "Pause the pair", "Pausar a la pareja"); onTriggered: root.togglePause() }
        Controls.MenuItem { text: root.tucked ? root.wording("Mostrar Lopmon", "Show Lopmon", "Mostrar a Lopmon") : root.wording("Guardar Lopmon", "Hide Lopmon", "Ocultar a Lopmon"); onTriggered: root.toggleHide() }
    }

    Plasmoid.contextualActions: [
        PlasmaCore.Action { text: root.paused ? root.wording("Voltar a passear", "Resume walking", "Volver a pasear") : root.wording("Pausar Lopmon", "Pause Lopmon", "Pausar a Lopmon"); onTriggered: root.togglePause() },
        PlasmaCore.Action { text: root.tucked ? root.wording("Mostrar Lopmon", "Show Lopmon", "Mostrar a Lopmon") : root.wording("Guardar Lopmon", "Hide Lopmon", "Ocultar a Lopmon"); onTriggered: root.toggleHide() }
    ]
}
