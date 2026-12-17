#include <Arduino.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>

// =====================================================
// WI-FI ACCESS POINT CONFIGURATION
// =====================================================
const char* ssid = "ESP32_Robot_Arm";
const char* password = "password123";

WebServer server(80);

// =====================================================
// SERVO OBJECTS & PIN ASSIGNMENTS
// =====================================================
Servo fingerServo;
Servo fRotateServo;
Servo wristServo;
Servo shoulder2Servo;
Servo elbowServo;
Servo shoulder1Servo;
Servo baseServo;

const int FINGER_PIN    = 23;
const int F_ROTATE_PIN  = 22;
const int WRIST_PIN     = 21;
const int SHOULDER2_PIN = 19;
const int ELBOW_PIN     = 18;
const int SHOULDER1_PIN = 5;
const int BASE_PIN      = 4;

// =====================================================
// ROBOT DIMENSIONS (mm)
// =====================================================
const float L1 = 200.0;
const float L2 = 150.0;
const float L3 = 130.0;

// =====================================================
// ROBOT STATE (X, Y, Theta pitch, Base, Finger, FRotate)
// =====================================================
float currentX = 250.0;
float currentY = 100.0;
float currentTheta = 0.0;
float currentBase = 90.0;
float currentFinger = 90.0;
float currentFRotate = 90.0;

// Servo Interpolation Angles
// [0]=Shoulder1, [1]=Shoulder2, [2]=Elbow, [3]=Wrist, [4]=Base, [5]=Finger, [6]=Finger Rotate
float currentAngle[7] = {178.0, 0.0, 175.0, 90.0, 90.0, 90.0, 90.0};
float targetAngle[7]  = {178.0, 0.0, 175.0, 90.0, 90.0, 90.0, 90.0};

float servoSpeed = 2.0;
const unsigned long UPDATE_INTERVAL = 10;
unsigned long lastUpdateTime = 0;

// =====================================================
// DUAL-PAGE HTML & JAVASCRIPT UI
// =====================================================
const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
    <title>ESP32 Robot Arm Controller</title>
    <style>
        * { box-sizing: border-box; touch-action: manipulation; }
        body { font-family: Arial, sans-serif; background-color: #121212; color: #ffffff; margin: 0; padding: 10px; }
        h2 { text-align: center; color: #00adb5; margin: 5px 0 15px 0; }
        
        /* Navigation Tabs */
        .tab-bar { display: flex; justify-content: center; gap: 10px; margin-bottom: 15px; }
        .tab-btn { background: #222; border: 1px solid #444; color: #888; padding: 10px 25px; font-size: 16px; font-weight: bold; border-radius: 5px; cursor: pointer; }
        .tab-btn.active { background: #00adb5; color: #fff; border-color: #00adb5; }
        
        .page { display: none; }
        .page.active { display: block; }

        /* General Layout */
        .container { display: flex; flex-wrap: wrap; gap: 20px; justify-content: center; align-items: flex-start; }
        .card { background: #1e1e1e; padding: 15px; border-radius: 8px; box-shadow: 0 4px 10px rgba(0,0,0,0.5); }
        .control-card { width: 320px; }
        
        /* Joystick Styling */
        .joystick-panel { display: flex; flex-wrap: wrap; gap: 20px; justify-content: center; }
        .joystick-container { text-align: center; }
        .joystick-title { font-weight: bold; color: #00adb5; margin-bottom: 8px; }
        .joy-base { width: 180px; height: 180px; background: #2a2a2a; border: 2px solid #00adb5; border-radius: 50%; position: relative; touch-action: none; margin: 0 auto; }
        .joy-stick { width: 60px; height: 60px; background: #ff2e63; border-radius: 50%; position: absolute; top: 60px; left: 60px; box-shadow: 0 0 10px rgba(0,0,0,0.5); }

        /* Sliders & Readouts */
        .slider-group { margin-bottom: 12px; }
        label { display: block; font-size: 13px; color: #bbb; margin-bottom: 4px; }
        input[type=range] { width: 100%; }
        .readout { font-weight: bold; color: #00adb5; }
        .status { margin-top: 10px; font-weight: bold; padding: 6px; text-align: center; border-radius: 4px; }
        .status.in-reach { background: #1b4332; color: #52b788; }
        .status.out-of-reach { background: #4a151b; color: #ff6b6b; }
        svg { background-color: #1e1e1e; border: 1px solid #333; border-radius: 5px; cursor: crosshair; }
        hr { border: 0; height: 1px; background: #333; margin: 15px 0; }
    </style>
</head>
<body>

<h2>ESP32 Robot Arm Controller</h2>

<div class="tab-bar">
    <button class="tab-btn active" onclick="switchPage('normal')">NORMAL</button>
    <button class="tab-btn" onclick="switchPage('advance')">ADVANCE</button>
</div>

<!-- ===================================================== -->
<!-- NORMAL PAGE (JOYSTICKS + BOTTOM SLIDERS) -->
<!-- ===================================================== -->
<div id="pageNormal" class="page active">
    <div class="joystick-panel">
        <!-- Joystick 2 (Wrist & Base) -->
        <div class="card joystick-container">
            <div class="joystick-title">Joystick 2 (Wrist / Base)</div>
            <div id="joyBase2" class="joy-base">
                <div id="joyStick2" class="joy-stick"></div>
            </div>
            <p style="font-size: 11px; color:#888; margin-top:8px;">UP/DN: Wrist (&plusmn;5&deg;) | L/R: Base (&plusmn;5&deg;)</p>
        </div>

        <!-- Joystick 1 (Arm End-Effector XY) -->
        <div class="card joystick-container">
            <div class="joystick-title">Joystick 1 (End-Effector XY)</div>
            <div id="joyBase1" class="joy-base">
                <div id="joyStick1" class="joy-stick"></div>
            </div>
            <p style="font-size: 11px; color:#888; margin-top:8px;">UP/DN: Y Axis (&plusmn;10mm) | L/R: X Axis (&plusmn;10mm)</p>
        </div>
    </div>

    <div class="card" style="max-width: 400px; margin: 20px auto 0 auto;">
        <h3>Auxiliary Gripper Controls</h3>
        <div class="slider-group">
            <label>Finger Clamp: <span id="valFingerNorm" class="readout">90</span>&deg;</label>
            <input type="range" id="sliderFingerNorm" min="0" max="180" value="90" step="1">
        </div>
        <div class="slider-group">
            <label>Finger Rotation (rFinger): <span id="valFRotateNorm" class="readout">90</span>&deg;</label>
            <input type="range" id="sliderFRotateNorm" min="0" max="180" value="90" step="1">
        </div>
    </div>
</div>

<!-- ===================================================== -->
<!-- ADVANCE PAGE (KINEMATICS & CANVAS VISUALIZER) -->
<!-- ===================================================== -->
<div id="pageAdvance" class="page">
    <div class="container">
        <div class="card">
            <svg id="simCanvas" width="550" height="520"></svg>
        </div>

        <div class="card control-card">
            <h3>IK Coordinates</h3>
            <div class="slider-group">
                <label>Target X: <span id="valX" class="readout">250</span> mm</label>
                <input type="range" id="sliderX" min="-300" max="480" value="250" step="0.5">
            </div>
            <div class="slider-group">
                <label>Target Y: <span id="valY" class="readout">100</span> mm</label>
                <input type="range" id="sliderY" min="-150" max="450" value="100" step="0.5">
            </div>
            <div class="slider-group">
                <label>Pitch Theta: <span id="valTheta" class="readout">0</span>&deg;</label>
                <input type="range" id="sliderTheta" min="-180" max="180" value="0" step="1">
            </div>

            <div id="reachStatus" class="status in-reach">Status: IN REACH</div>

            <hr>
            <h3>All Motors Control</h3>
            <div class="slider-group">
                <label>Base Angle: <span id="valBaseAdv" class="readout">90</span>&deg;</label>
                <input type="range" id="sliderBaseAdv" min="0" max="180" value="90" step="1">
            </div>
            <div class="slider-group">
                <label>Finger Clamp: <span id="valFingerAdv" class="readout">90</span>&deg;</label>
                <input type="range" id="sliderFingerAdv" min="0" max="180" value="90" step="1">
            </div>
            <div class="slider-group">
                <label>Finger Rotation: <span id="valFRotateAdv" class="readout">90</span>&deg;</label>
                <input type="range" id="sliderFRotateAdv" min="0" max="180" value="90" step="1">
            </div>
        </div>
    </div>
</div>

<script>
    // Tab Page Navigation
    function switchPage(page) {
        document.querySelectorAll('.tab-btn').forEach(b => b.classList.remove('active'));
        document.querySelectorAll('.page').forEach(p => p.classList.remove('active'));

        if (page === 'normal') {
            document.querySelectorAll('.tab-btn')[0].classList.add('active');
            document.getElementById('pageNormal').classList.add('active');
        } else {
            document.querySelectorAll('.tab-btn')[1].classList.add('active');
            document.getElementById('pageAdvance').classList.add('active');
            updateIK();
        }
    }

    // Dynamic Kinematics Math Constants
    const L1 = 200.0, L2 = 150.0, L3 = 130.0;
    const scale = 0.8, originX = 250, originY = 450;
    
    let state = { x: 250.0, y: 100.0, theta: 0.0, base: 90.0, finger: 90.0, frotate: 90.0 };

    // Canvas SVG Mapping
    const svg = document.getElementById("simCanvas");
    function toCanvas(x, y) { return { cx: originX + (x * scale), cy: originY - (y * scale) }; }
    function toWorld(cx, cy) { return { wx: (cx - originX) / scale, wy: (originY - cy) / scale }; }

    function syncUI() {
        document.getElementById("sliderX").value = state.x;
        document.getElementById("sliderY").value = state.y;
        document.getElementById("sliderTheta").value = state.theta;
        document.getElementById("sliderBaseAdv").value = state.base;
        
        document.getElementById("sliderFingerNorm").value = state.finger;
        document.getElementById("sliderFRotateNorm").value = state.frotate;
        document.getElementById("sliderFingerAdv").value = state.finger;
        document.getElementById("sliderFRotateAdv").value = state.frotate;

        document.getElementById("valX").innerText = parseFloat(state.x).toFixed(1);
        document.getElementById("valY").innerText = parseFloat(state.y).toFixed(1);
        document.getElementById("valTheta").innerText = state.theta;
        document.getElementById("valBaseAdv").innerText = state.base;
        
        document.getElementById("valFingerNorm").innerText = state.finger;
        document.getElementById("valFRotateNorm").innerText = state.frotate;
        document.getElementById("valFingerAdv").innerText = state.finger;
        document.getElementById("valFRotateAdv").innerText = state.frotate;
    }

    function updateIK() {
        syncUI();

        const thetaRad = state.theta * (Math.PI / 180.0);
        const wristX = state.x - L3 * Math.cos(thetaRad);
        const wristY = state.y - L3 * Math.sin(thetaRad);

        const c = Math.sqrt(wristX * wristX + wristY * wristY);
        const maxReach = L1 + L2;
        const minReach = Math.abs(L1 - L2);

        const statusElem = document.getElementById("reachStatus");

        if (c > maxReach || c < minReach || c === 0) {
            statusElem.innerText = "Status: OUT OF REACH";
            statusElem.className = "status out-of-reach";
            drawArm(wristX, wristY, false);
            return;
        }

        statusElem.innerText = "Status: IN REACH";
        statusElem.className = "status in-reach";

        const alpha = Math.atan2(wristY, wristX);
        let cosBeta = (L1*L1 + c*c - L2*L2) / (2.0 * L1 * c);
        cosBeta = Math.max(-1.0, Math.min(1.0, cosBeta));
        const beta = Math.acos(cosBeta);
        const phi1 = alpha + beta;

        drawArm(wristX, wristY, true, phi1);
    }

    function drawArm(wristX, wristY, reachable, phi1 = 0) {
        svg.innerHTML = '';
        const maxR = (L1 + L2 + L3) * scale;
        const p0 = toCanvas(0, 0);

        const boundary = document.createElementNS("http://www.w3.org/2000/svg", "circle");
        boundary.setAttribute("cx", p0.cx); boundary.setAttribute("cy", p0.cy);
        boundary.setAttribute("r", maxR); boundary.setAttribute("stroke", "#333");
        boundary.setAttribute("stroke-dasharray", "4,4"); boundary.setAttribute("fill", "none");
        svg.appendChild(boundary);

        const base = document.createElementNS("http://www.w3.org/2000/svg", "rect");
        base.setAttribute("x", p0.cx - 30); base.setAttribute("y", p0.cy);
        base.setAttribute("width", 60); base.setAttribute("height", 15);
        base.setAttribute("fill", "#555");
        svg.appendChild(base);

        if (reachable) {
            const j2_x = L1 * Math.cos(phi1);
            const j2_y = L1 * Math.sin(phi1);

            const p1 = toCanvas(0, 0);
            const p2 = toCanvas(j2_x, j2_y);
            const p3 = toCanvas(wristX, wristY);
            const p4 = toCanvas(state.x, state.y);

            createLine(p1, p2, "#00adb5", 8);
            createLine(p2, p3, "#ff2e63", 6);
            createLine(p3, p4, "#f08a5d", 4);

            [p1, p2, p3].forEach(pt => createJoint(pt.cx, pt.cy));
            createTargetHandle(p4.cx, p4.cy, "#00ffcc");
        } else {
            const p1 = toCanvas(0, 0);
            const p4 = toCanvas(state.x, state.y);
            createLine(p1, p4, "red", 2, "4,4");
            createTargetHandle(p4.cx, p4.cy, "red");
        }
    }

    function createLine(pA, pB, color, width, dash = "") {
        const line = document.createElementNS("http://www.w3.org/2000/svg", "line");
        line.setAttribute("x1", pA.cx); line.setAttribute("y1", pA.cy);
        line.setAttribute("x2", pB.cx); line.setAttribute("y2", pB.cy);
        line.setAttribute("stroke", color); line.setAttribute("stroke-width", width);
        line.setAttribute("stroke-linecap", "round");
        if (dash) line.setAttribute("stroke-dasharray", dash);
        svg.appendChild(line);
    }

    function createJoint(cx, cy) {
        const circle = document.createElementNS("http://www.w3.org/2000/svg", "circle");
        circle.setAttribute("cx", cx); circle.setAttribute("cy", cy);
        circle.setAttribute("r", 6); circle.setAttribute("fill", "#eeeeee");
        svg.appendChild(circle);
    }

    function createTargetHandle(cx, cy, color) {
        const circle = document.createElementNS("http://www.w3.org/2000/svg", "circle");
        circle.setAttribute("cx", cx); circle.setAttribute("cy", cy);
        circle.setAttribute("r", 8); circle.setAttribute("fill", "#222");
        circle.setAttribute("stroke", color); circle.setAttribute("stroke-width", 2);
        svg.appendChild(circle);
    }

    // Dynamic Visual Drag Handler for Advance View
    let isCanvasDragging = false;
    svg.addEventListener('mousedown', (e) => { isCanvasDragging = true; processCanvasDrag(e); });
    window.addEventListener('mouseup', () => { isCanvasDragging = false; });
    svg.addEventListener('mousemove', (e) => { if (isCanvasDragging) processCanvasDrag(e); });

    function processCanvasDrag(e) {
        const rect = svg.getBoundingClientRect();
        const world = toWorld(e.clientX - rect.left, e.clientY - rect.top);
        state.x = parseFloat(world.wx.toFixed(1));
        state.y = parseFloat(world.wy.toFixed(1));
        updateIK();
        sendState();
    }

    // HTTP State Transmission
    let lastSendTime = 0;
    function sendState() {
        const now = Date.now();
        if (now - lastSendTime < 50) return;
        lastSendTime = now;

        fetch(`/set_arm?x=${state.x}&y=${state.y}&theta=${state.theta}&base=${state.base}&finger=${state.finger}&frotate=${state.frotate}`)
            .catch(err => console.error(err));
    }

    // Joystick Class Implementation
    class VirtualJoystick {
        constructor(baseId, stickId, onMove) {
            this.base = document.getElementById(baseId);
            this.stick = document.getElementById(stickId);
            this.onMove = onMove;
            this.active = false;
            this.vector = { x: 0, y: 0 };

            const handleStart = (e) => { this.active = true; this.handleInput(e); };
            const handleMove = (e) => { if (this.active) this.handleInput(e); };
            const handleEnd = () => {
                this.active = false;
                this.stick.style.left = '60px';
                this.stick.style.top = '60px';
                this.vector = { x: 0, y: 0 };
            };

            this.base.addEventListener('mousedown', handleStart);
            window.addEventListener('mousemove', handleMove);
            window.addEventListener('mouseup', handleEnd);

            this.base.addEventListener('touchstart', handleStart, {passive: false});
            window.addEventListener('touchmove', handleMove, {passive: false});
            window.addEventListener('touchend', handleEnd);
        }

        handleInput(e) {
            if (e.preventDefault && e.type.startsWith('touch')) e.preventDefault();
            const rect = this.base.getBoundingClientRect();
            const clientX = e.touches ? e.touches[0].clientX : e.clientX;
            const clientY = e.touches ? e.touches[0].clientY : e.clientY;

            let dx = clientX - (rect.left + rect.width / 2);
            let dy = clientY - (rect.top + rect.height / 2);
            const dist = Math.sqrt(dx * dx + dy * dy);
            const maxR = 60;

            if (dist > maxR) {
                dx = (dx / dist) * maxR;
                dy = (dy / dist) * maxR;
            }

            this.stick.style.left = `${60 + dx}px`;
            this.stick.style.top = `${60 + dy}px`;

            // Normalize vector to [-1, 1] range
            this.vector = { x: dx / maxR, y: -dy / maxR };
        }
    }

    // Initialize Virtual Joysticks
    const joy1 = new VirtualJoystick('joyBase1', 'joyStick1');
    const joy2 = new VirtualJoystick('joyBase2', 'joyStick2');

    // Continuous Joystick Processing Loop (20Hz)
    setInterval(() => {
        let stateChanged = false;

        // Joystick 1: End-Effector XY Controls
        if (Math.abs(joy1.vector.y) > 0.3) {
            state.y += (joy1.vector.y > 0 ? 10.0 : -10.0);
            state.y = Math.max(-150, Math.min(450, state.y));
            stateChanged = true;
        }
        if (Math.abs(joy1.vector.x) > 0.3) {
            state.x += (joy1.vector.x > 0 ? 10.0 : -10.0);
            state.x = Math.max(-300, Math.min(480, state.x));
            stateChanged = true;
        }

        // Joystick 2: Wrist Theta & Base Controls
        if (Math.abs(joy2.vector.y) > 0.3) {
            state.theta += (joy2.vector.y > 0 ? 5.0 : -5.0);
            state.theta = Math.max(-180, Math.min(180, state.theta));
            stateChanged = true;
        }
        if (Math.abs(joy2.vector.x) > 0.3) {
            state.base += (joy2.vector.x > 0 ? 5.0 : -5.0);
            state.base = Math.max(0, Math.min(180, state.base));
            stateChanged = true;
        }

        if (stateChanged) {
            syncUI();
            sendState();
        }
    }, 100);

    // Manual Slider Control Binding Handlers
    document.getElementById("sliderX").addEventListener('input', (e) => { state.x = parseFloat(e.target.value); updateIK(); sendState(); });
    document.getElementById("sliderY").addEventListener('input', (e) => { state.y = parseFloat(e.target.value); updateIK(); sendState(); });
    document.getElementById("sliderTheta").addEventListener('input', (e) => { state.theta = parseFloat(e.target.value); updateIK(); sendState(); });
    document.getElementById("sliderBaseAdv").addEventListener('input', (e) => { state.base = parseFloat(e.target.value); syncUI(); sendState(); });

    document.getElementById("sliderFingerNorm").addEventListener('input', (e) => { state.finger = parseFloat(e.target.value); syncUI(); sendState(); });
    document.getElementById("sliderFRotateNorm").addEventListener('input', (e) => { state.frotate = parseFloat(e.target.value); syncUI(); sendState(); });
    document.getElementById("sliderFingerAdv").addEventListener('input', (e) => { state.finger = parseFloat(e.target.value); syncUI(); sendState(); });
    document.getElementById("sliderFRotateAdv").addEventListener('input', (e) => { state.frotate = parseFloat(e.target.value); syncUI(); sendState(); });

    // Initial load
    syncUI();
</script>
</body>
</html>
)rawliteral";

// =====================================================
// INVERSE KINEMATICS ENGINE
// =====================================================
void inverseKinematics(float x, float y, float theta) {
    float thetaRad = radians(theta);

    float wristX = x - L3 * cos(thetaRad);
    float wristY = y - L3 * sin(thetaRad);

    float c = sqrt(wristX * wristX + wristY * wristY);

    if (c > (L1 + L2) || c < fabs(L1 - L2) || c == 0) {
        return;
    }

    float alpha = atan2(wristY, wristX);
    float cosBeta = (L1 * L1 + c * c - L2 * L2) / (2.0 * L1 * c);
    cosBeta = constrain(cosBeta, -1.0, 1.0);
    float beta = acos(cosBeta);
    float phi1 = alpha + beta;

    float cosGamma = (L1 * L1 + L2 * L2 - c * c) / (2.0 * L1 * L2);
    cosGamma = constrain(cosGamma, -1.0, 1.0);
    float gamma = acos(cosGamma);
    float phi2 = PI - gamma;

    float shoulderDeg = degrees(phi1);
    float elbowDeg = degrees(phi2);

    float wristJointDeg = theta - shoulderDeg + elbowDeg;
    float wristServoDeg = 90.0 - wristJointDeg;

    shoulderDeg = constrain(shoulderDeg, 0.0, 170.0);
    elbowDeg = constrain(elbowDeg, 0.0, 180.0);
    wristServoDeg = constrain(wristServoDeg, 0.0, 180.0);

    float shoulder2Deg = constrain(178.0 - shoulderDeg, 0.0, 180.0);

    targetAngle[0] = shoulderDeg - 1.0;
    targetAngle[1] = shoulder2Deg;
    targetAngle[2] = elbowDeg;
    targetAngle[3] = wristServoDeg;
}

// =====================================================
// HTTP API REQUEST HANDLERS
// =====================================================
void handleRoot() {
    server.send(200, "text/html", HTML_PAGE);
}

void handleSetArm() {
    if (server.hasArg("x") && server.hasArg("y") && server.hasArg("theta")) {
        currentX = server.arg("x").toFloat();
        currentY = server.arg("y").toFloat();
        currentTheta = server.arg("theta").toFloat();

        // Workspace protection bounds
        if (currentY < -60) {
            if (currentX < 150) currentX = 150;
            currentY = 60;
        }

        inverseKinematics(currentX, currentY, currentTheta);
    }

    if (server.hasArg("base")) {
        currentBase = constrain(server.arg("base").toFloat(), 0.0, 180.0);
        targetAngle[4] = currentBase;
    }
    if (server.hasArg("finger")) {
        currentFinger = constrain(server.arg("finger").toFloat(), 0.0, 180.0);
        targetAngle[5] = currentFinger;
    }
    if (server.hasArg("frotate")) {
        currentFRotate = constrain(server.arg("frotate").toFloat(), 0.0, 180.0);
        targetAngle[6] = currentFRotate;
    }

    server.send(200, "text/plain", "OK");
}

// =====================================================
// NON-BLOCKING SERVO INTERPOLATION ENGINE
// =====================================================
void updateAllServos() {
    unsigned long now = millis();
    if (now - lastUpdateTime < UPDATE_INTERVAL) return;
    lastUpdateTime = now;

    for (int i = 0; i < 7; i++) {
        if (currentAngle[i] < targetAngle[i]) {
            currentAngle[i] += servoSpeed;
            if (currentAngle[i] > targetAngle[i]) currentAngle[i] = targetAngle[i];
        } else if (currentAngle[i] > targetAngle[i]) {
            currentAngle[i] -= servoSpeed;
            if (currentAngle[i] < targetAngle[i]) currentAngle[i] = targetAngle[i];
        }
    }

    shoulder1Servo.write((int)currentAngle[0]);
    shoulder2Servo.write((int)currentAngle[1]);
    elbowServo.write((int)currentAngle[2]);
    wristServo.write((int)currentAngle[3]);
    baseServo.write((int)currentAngle[4]);
    fingerServo.write((int)currentAngle[5]);
    fRotateServo.write((int)currentAngle[6]);
}

// =====================================================
// INITIAL SETUP
// =====================================================
void setup() {
    Serial.begin(115200);

    // Attach PWM Pins
    fingerServo.attach(FINGER_PIN);
    fRotateServo.attach(F_ROTATE_PIN);
    wristServo.attach(WRIST_PIN);
    shoulder2Servo.attach(SHOULDER2_PIN);
    elbowServo.attach(ELBOW_PIN);
    shoulder1Servo.attach(SHOULDER1_PIN);
    baseServo.attach(BASE_PIN);

    // Initial Servo Home Positions
    shoulder1Servo.write(90);
    shoulder2Servo.write(88);
    elbowServo.write(90);
    wristServo.write(90);
    baseServo.write(90);
    fingerServo.write(90);
    fRotateServo.write(90);

    // WiFi SoftAP Setup
    WiFi.softAP(ssid, password);
    IPAddress myIP = WiFi.softAPIP();

    Serial.println();
    Serial.println("======================================");
    Serial.println(" Dual-Page Web Servo Controller Running");
    Serial.print(" AP SSID: "); Serial.println(ssid);
    Serial.print(" IP:      "); Serial.println(myIP);
    Serial.println("======================================");

    // Web Routes
    server.on("/", HTTP_GET, handleRoot);
    server.on("/set_arm", HTTP_GET, handleSetArm);
    server.begin();
}

// =====================================================
// MAIN LOOP
// =====================================================
void loop() {
    server.handleClient();
    updateAllServos();
}