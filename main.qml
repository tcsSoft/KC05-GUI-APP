import QtQuick 2.6
import QtQuick.Window 2.2
import QtQuick.Controls 2.0
import QtGraphicalEffects 1.0

Window {
    id: root
    visible: true
    width: 800
    height: 480

    // Properties that can be modified from C++
    property string timerString: "TIME"
    property string backgroundImage: ""
    property string logoImage: ""
    property string centerText: "Proszę zeskanować bilet."
    property string centerTextColor: "white"
    property int centerTextSize: 50
    property bool showArrow: true
    property string debugText: ""
    property string screenColor: "default"  // Can be "red", "green", or "default"
    property real colorIntensity: 1.0   // 0.0 - 1.0 for color overlay intensity
    property int overlayMode: 0  // 0=none, 1=red, 2=green
    property bool visibleArrow: false
    property bool visibleBanner: false

    // Background with image
    Rectangle {
        id: background
        anchors.fill: parent

        Image {
            id: bgImage
            anchors.fill: parent
            source: root.backgroundImage
            fillMode: Image.PreserveAspectCrop
            opacity: root.screenColor === "default" ? 1.0 : 0.7
        }

        Behavior on color {
            ColorAnimation { duration: 500 }
        }
    }

    // Foreground logo - top banner
    Image {
        id: logo
        anchors {
            top: parent.top
            right: parent.right
            margins: 0
        }
        visible: root.visibleBanner
        source: root.logoImage
        fillMode: Image.PreserveAspectFit
        opacity: 1.0
    }


    // Debug panel (bottom red bar)
    Rectangle {
        id: debugPanel
        anchors {
            bottom: parent.bottom
            left: parent.left
            right: parent.right
        }
        height: 30 // your desired HEIGHT in pixels
        color: "#CCFF0000" // semi-transparent red
        visible: root.debugText !== ""  // hide when text is empty
        z: 10000 // stays above overlay if needed

        // Smooth fade-in / fade-out
        Behavior on opacity {
            NumberAnimation { duration: 200; easing.type: Easing.InOutQuad }
        }
        opacity: visible ? 1.0 : 0.0

        Text {
            id: debugTextItem
            anchors.centerIn: parent
            text: root.debugText
            color: "white"
            font.pixelSize: 16
            font.bold: true
            font.family: "Courier New"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    // Timer text
    Text {
        id: statusText
        anchors {
            left: parent.left
            top: parent.top
            leftMargin: 20
            topMargin: 20   // adjust this value to move it lower
        }
        text: root.timerString
        color: "white"
        font.pixelSize: 25
        z: 60
    }


    Canvas {
        id: overlayCanvas
        anchors.fill: parent
        z: 99
        opacity: 0.0
        visible: opacity > 0

        onPaint: {
            var ctx = getContext("2d");
            ctx.clearRect(0, 0, width, height);

            if (root.overlayMode === 1) {
                var radius = Math.sqrt(width*width + height*height) / 2;
                var grd = ctx.createRadialGradient(width/2, height/2, 0, width/2, height/2, radius);
                grd.addColorStop(0, "transparent");
                grd.addColorStop(1, "#FFFF0000");
                ctx.fillStyle = grd;
                ctx.fillRect(0, 0, width, height);
            }
            else if (root.overlayMode === 2) {
                var radius = Math.sqrt(width*width + height*height) / 2;
                var grd = ctx.createRadialGradient(width/2, height/2, 0, width/2, height/2, radius);
                grd.addColorStop(0, "transparent");
                grd.addColorStop(1, "#FF00FF00"); // green
                ctx.fillStyle = grd;
                ctx.fillRect(0, 0, width, height);
            }
        }

        Connections {
            target: root
            onOverlayModeChanged: {
                overlayCanvas.requestPaint();
                if (root.overlayMode !== 0) {
                    overlayCanvas.opacity = 0.7   // show instantly
                } else {
                    overlayCanvas.opacity = 0.0   // hide instantly
                }
            }
        }

        function flashRed() {
            root.overlayMode = 1
            overlayCanvas.requestPaint()
            overlayCanvas.opacity = 0.6
        }
    }

    // Center text (full width, no border)
  /*  Rectangle {
        id: textBackground
        z: 100
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 100
        width: parent.width
        height: centerTextItem.height + 20
        color: "#80000000" // semi-transparent black background
        radius: 0 // no rounded corners (optional)

        Text {
            id: centerTextItem
            anchors.centerIn: parent
            text: root.centerText
            color: root.centerTextColor
            font.pixelSize: root.centerTextSize
            font.bold: true
            style: Text.Outline
            styleColor: "black"
            horizontalAlignment: Text.AlignHCenter
        }
    }*/
    // Center text (full width, no border)
    // Center text (full width, no border)
    Rectangle {
        id: textBackground
        z: 100
        anchors.centerIn: parent
        anchors.verticalCenterOffset: 100
        width: parent.width
        height: centerTextItem.height + (centerTextItem.lineCount > 1 ? 40 : 20)
        color: "#80000000"
        radius: 0

        Text {
            id: centerTextItem
            anchors.centerIn: parent
            width: parent.width - 40 // Constrain width to force wrapping
            text: root.centerText
            color: root.centerTextColor
            font.pixelSize: root.centerTextSize
            font.bold: true
            style: Text.Outline
            styleColor: "black"
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            maximumLineCount: 2
            elide: Text.ElideRight // Add ellipsis if text still doesn't fit
        }
    }

    // Bottom triangl
    Item {
        anchors.fill: parent

        // External property to hide/show arrow
        property bool visibleArrow: true

        Canvas {
            id: arrowCanvas
            width: 500
            height: 80
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 10

            // Animation step: 0 = nothing, 1 = top, 2 = top+middle, 3 = full arrow
            property int animationStep: 0

            // Optional blinking toggle (can be removed if not needed)
            property bool visibleFlag: true
            opacity: visibleFlag && parent.visibleArrow ? 1 : 0

            onPaint: {
                var ctx = getContext("2d");
                ctx.clearRect(0, 0, width, height);

                if (!root.visibleArrow) return;

                var step = arrowCanvas.animationStep;
                var space = 8;
                var stripeHeight = (height - 2*space) / 3;
                ctx.fillStyle = "white";

                // Step 1: Top stripe
                if (step >= 1) {
                    var yTop = 0;
                    var yBottom = stripeHeight;
                    var leftTop = (width/2) * (yTop / height);
                    var rightTop = width - leftTop;
                    var leftBottom = (width/2) * (yBottom / height);
                    var rightBottom = width - leftBottom;

                    ctx.beginPath();
                    ctx.moveTo(leftTop, yTop);
                    ctx.lineTo(rightTop, yTop);
                    ctx.lineTo(rightBottom, yBottom);
                    ctx.lineTo(leftBottom, yBottom);
                    ctx.closePath();
                    ctx.fill();
                }

                // Step 2: Middle stripe
                var middleLeftBottom = 0
                var middleRightBottom = 0
                if (step >= 2) {
                    var yTop = stripeHeight + space;
                    var yBottom = yTop + stripeHeight;
                    var leftTop = (width/2) * (yTop / height);
                    var rightTop = width - leftTop;
                    var leftBottom = (width/2) * (yBottom / height);
                    var rightBottom = width - leftBottom;

                    // Save bottom coordinates for the bottom triangle
                    middleLeftBottom = leftBottom;
                    middleRightBottom = rightBottom;

                    ctx.beginPath();
                    ctx.moveTo(leftTop, yTop);
                    ctx.lineTo(rightTop, yTop);
                    ctx.lineTo(rightBottom, yBottom);
                    ctx.lineTo(leftBottom, yBottom);
                    ctx.closePath();
                    ctx.fill();
                }

                // Step 3: Bottom triangle
                if (step >= 3) {
                    var yTop = 2*(stripeHeight + space);
                    var yBottom = height;

                    // Width matches bottom of middle stripe
                    var bottomHalfWidth = (middleRightBottom - middleLeftBottom) / 2;

                    ctx.beginPath();
                    ctx.moveTo(width/2 - bottomHalfWidth, yTop); // left
                    ctx.lineTo(width/2 + bottomHalfWidth, yTop); // right
                    ctx.lineTo(width/2, yBottom);               // tip
                    ctx.closePath();
                    ctx.fill();
                }
            }

            Timer {
                interval: 500
                running: true
                repeat: true
                onTriggered: {
                    arrowCanvas.animationStep = (arrowCanvas.animationStep + 1) % 4
                    arrowCanvas.requestPaint()
                }
            }
        }
    }

}
