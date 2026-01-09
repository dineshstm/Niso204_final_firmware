#ifndef WEBRESOURCES_H
#define WEBRESOURCES_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>NISO204 Device Management</title>
    <style>
        :root {
            /* Professional Medical Purple Theme Palette */
            --md-sys-color-background: #F8F4FF; 
            --md-sys-color-on-background: #311B92; 
            --md-sys-color-surface: #FFFFFF; 
            --md-sys-color-surface-variant: #F3E5F5; 
            --md-sys-color-on-surface: #4A148C; 
            --md-sys-color-primary: #673AB7; 
            --md-sys-color-on-primary: #FFFFFF;
            --md-sys-color-secondary: #5E35B1; 
            --md-sys-color-border: #D1C4E9; 
            --md-sys-color-error: #B00020;
            --md-elevation-level-1: 0px 4px 12px rgba(103, 58, 183, 0.08); 
        }

        body {
            background-color: var(--md-sys-color-background);
            color: var(--md-sys-color-on-background);
            font-family: 'Roboto', sans-serif;
            margin: 0; padding: 24px;
            display: flex; flex-direction: column; align-items: center;
            min-height: 100vh;
        }

        h1 { font-weight: 600; font-size: 24px; margin-bottom: 24px; color: var(--md-sys-color-secondary); text-align: center; }
        h2 { font-weight: 500; font-size: 18px; margin-top: 0; margin-bottom: 16px; color: var(--md-sys-color-secondary); border-bottom: 2px solid var(--md-sys-color-primary); padding-bottom: 8px; }

        .container { width: 100%; max-width: 500px; display: flex; flex-direction: column; gap: 24px; }
        .card { background-color: var(--md-sys-color-surface); border-radius: 12px; padding: 24px; box-shadow: var(--md-elevation-level-1); border: 1px solid var(--md-sys-color-border); }
        .input-group { margin-bottom: 20px; }
        label { display: block; margin-bottom: 8px; font-size: 14px; font-weight: 500; color: var(--md-sys-color-secondary); }

        input, select {
            width: 100%; background-color: var(--md-sys-color-surface-variant);
            color: var(--md-sys-color-on-surface); border: 1px solid var(--md-sys-color-border);
            border-radius: 8px; padding: 12px 16px; font-size: 16px; box-sizing: border-box;
        }

        input:focus { outline: none; border: 2px solid var(--md-sys-color-primary); background-color: #FFFFFF; }

        .password-container { position: relative; display: flex; align-items: center; }
        .toggle-password { position: absolute; right: 12px; cursor: pointer; color: var(--md-sys-color-primary); display: flex; align-items: center; padding: 4px; }

        button {
            background-color: var(--md-sys-color-primary); color: var(--md-sys-color-on-primary);
            border: none; border-radius: 8px; padding: 14px 24px; font-size: 14px; font-weight: 600;
            cursor: pointer; text-transform: uppercase; width: 100%; transition: all 0.3s;
        }

        button:hover { background-color: var(--md-sys-color-secondary); box-shadow: 0px 4px 8px rgba(103, 58, 183, 0.3); }
        button.secondary { background-color: transparent; color: var(--md-sys-color-secondary); border: 1px solid var(--md-sys-color-secondary); margin-top: 10px; }
        
        .mode-hint { font-size: 12px; color: #757575; margin-top: 4px; display: block; }

        .toast {
            position: fixed; bottom: 24px; left: 50%; transform: translateX(-50%);
            background-color: var(--md-sys-color-secondary); color: white;
            padding: 12px 24px; border-radius: 50px; opacity: 0; transition: opacity 0.3s;
            pointer-events: none; z-index: 1000;
        }
        .toast.show { opacity: 1; }
        .exit-screen { text-align: center; padding: 40px; display: none; }
    </style>
</head>
<body>
    <div id="mainContainer" class="container">
        <h1 id="deviceTitle">NISO204 Device Management</h1>
        
        <div class="card">
            <h2>WiFi Configuration</h2>
            <form id="wifiForm" onsubmit="saveWifi(event)">
                <div class="input-group">
                    <label for="ssid">SSID</label>
                    <input type="text" id="ssid" name="ssid" placeholder="Network Name" required>
                </div>
                <div class="input-group">
                    <label for="password">Password</label>
                    <div class="password-container">
                        <input type="password" id="password" name="password" placeholder="Network Password" required>
                        <span class="toggle-password" onclick="togglePassword()">
                            <svg viewBox="0 0 24 24" width="24" height="24" fill="currentColor"><path d="M12 4.5C7 4.5 2.73 7.61 1 12c1.73 4.39 6 7.5 11 7.5s9.27-3.11 11-7.5c-1.73-4.39-6-7.5-11-7.5zM12 17c-2.76 0-5-2.24-5-5s2.24-5 5-5 5 2.24 5 5-2.24 5-5 5zm0-8c-1.66 0-3 1.34-3 3s1.34 3 3 3 3-1.34 3-3-1.34-3-3-3z"/></svg>
                        </span>
                    </div>
                </div>
                <button type="submit">Save WiFi Credentials</button>
            </form>
        </div>

        <div class="card">
            <h2>Operation Mode</h2>
            <form id="appForm" onsubmit="saveApp(event)">
                <div class="input-group">
                    <label for="appMode">System Routing Mode</label>
                    <select id="appMode" name="mode" onchange="toggleModeFields()">
                        <option value="nexus">Nexus Mode</option>
                        <option value="UbiqVue">UbiqVue Mode</option>
                    </select>
                </div>

                <div id="nexusFields">
                    <div class="input-group">
                        <label for="nexusUrl">Nexus API URL</label>
                        <input type="text" id="nexusUrl" name="nexusUrl" placeholder="https://nexus.endpoint.com/data">
                        <span class="mode-hint">Routing: Any network (LS_ABCDE, LSPL20, Custom)</span>
                    </div>
                </div>

                <div id="UbiqVueFields" style="display: none;">
                    <div class="input-group">
                        <label for="gateway">MPR Gateway IP</label>
                        <input type="text" id="gateway" name="gateway" placeholder="e.g. 10.45.245.10">
                    </div>
                    <div class="input-group">
                        <label for="port">MPR Gateway Port</label>
                        <input type="number" id="port" name="port" placeholder="8084">
                    </div>
                </div>

                <div style="display: flex; gap: 12px; margin-top: 10px;">
                    <div class="input-group" style="flex:1">
                        <label for="cycleDuration">SPO2 Interval (3-300 min)</label>
                        <input type="number" id="cycleDuration" name="cycleDuration" min="3" max="300" step="1" required
                               onkeypress="return (event.charCode >= 48 && event.charCode <= 57)">
                    </div>
                    <div class="input-group" style="flex:1">
                        <label for="bpCycleDuration">NIBP Interval (Multiples of SPO2)</label>
                        <input type="number" id="bpCycleDuration" name="bpCycleDuration" min="3" max="300" step="1" required
                               onkeypress="return (event.charCode >= 48 && event.charCode <= 57)">
                    </div>
                </div>

                <button type="submit">Save Application Settings</button>
            </form>
        </div>

        <div class="card">
            <h2>Firmware Update</h2>
            <form id="otaForm" onsubmit="uploadOta(event)">
                <div class="input-group">
                    <label for="firmware">Select Update Binary (.bin)</label>
                    <input type="file" id="firmware" name="firmware" accept=".bin" required>
                </div>
                <div id="progressContainer" style="display:none; margin-bottom: 16px;">
                    <div style="background-color: var(--md-sys-color-surface-variant); height: 10px; border-radius: 5px; overflow: hidden;">
                        <div id="progressBar" style="width: 0%; height: 100%; background-color: var(--md-sys-color-primary);"></div>
                    </div>
                    <div id="progressText" style="text-align: center; font-size: 12px; margin-top: 4px; color: var(--md-sys-color-primary);">0%</div>
                </div>
                <button type="submit">Start System Update</button>
            </form>
        </div>
        
        <button class="secondary" onclick="exitConfig()">Exit Setup Mode</button>
    </div>

    <div id="exitScreen" class="exit-screen">
        <h1 style="color: var(--md-sys-color-secondary);">System Online</h1>
        <p>Device management finished. Starting clinical monitoring.</p>
        <p><b>Please close this console tab.</b></p>
    </div>
    
    <div id="toast" class="toast">Settings Saved!</div>

    <script>
        function showToast(message, isError = false) {
            const toast = document.getElementById('toast');
            toast.textContent = message;
            toast.style.backgroundColor = isError ? "#B00020" : "#5E35B1";
            toast.classList.add('show');
            setTimeout(() => toast.classList.remove('show'), 3000);
        }

        function togglePassword() {
            const pwd = document.getElementById('password');
            pwd.type = (pwd.type === 'password') ? 'text' : 'password';
        }

        function toggleModeFields() {
            const mode = document.getElementById('appMode').value.toLowerCase();
            document.getElementById('nexusFields').style.display = (mode === 'nexus') ? 'block' : 'none';
            document.getElementById('UbiqVueFields').style.display = (mode === 'ubiqvue') ? 'block' : 'none';
        }

        function saveWifi(e) {
            e.preventDefault();
            const pwd = document.getElementById('password').value;
            if (!pwd || pwd.trim() === "") { showToast("Error: Password required!", true); return; }
            fetch('/saveWifi', { method: 'POST', body: new URLSearchParams(new FormData(e.target)) })
                .then(() => showToast('WiFi Saved. Rebooting...'))
                .catch(() => showToast('Error saving WiFi', true));
        }

        function saveApp(e) {
            e.preventDefault();
            const sVal = document.getElementById('cycleDuration').value;
            const bVal = document.getElementById('bpCycleDuration').value;
            
            if(sVal.includes('.') || bVal.includes('.')) { showToast("Error: Whole numbers only!", true); return; }

            const spo2 = parseInt(sVal);
            const nibp = parseInt(bVal);

            // RANGE VALIDATION (3-300)
            if(isNaN(spo2) || spo2 < 3 || spo2 > 300 || isNaN(nibp) || nibp < 3 || nibp > 300) {
                showToast("Error: Intervals must be between 3 and 300!", true);
                return;
            }

            // --- MULTIPLE VALIDATION LOGIC ---
            if(nibp % spo2 !== 0) {
                showToast("Error: NIBP Interval must be a multiple of SPO2 Interval!", true);
                return;
            }

            fetch('/saveApp', { method: 'POST', body: new URLSearchParams(new FormData(e.target)) })
                .then(() => showToast('Settings Applied Successfully!'))
                .catch(() => showToast('Save Failed.', true));
        }

        function uploadOta(e) {
            e.preventDefault();
            const input = document.getElementById('firmware');
            if(input.files.length === 0) return;
            const formData = new FormData();
            formData.append('firmware', input.files[0]);
            document.getElementById('progressContainer').style.display = 'block';
            const xhr = new XMLHttpRequest();
            xhr.upload.addEventListener('progress', (ev) => {
                if(ev.lengthComputable) {
                    const percent = Math.round((ev.loaded / ev.total) * 100);
                    document.getElementById('progressBar').style.width = percent + '%';
                    document.getElementById('progressText').textContent = percent + '%';
                }
            });
            xhr.onload = function() {
                if(xhr.status === 200) { showToast('Update Success! Rebooting...'); setTimeout(() => location.reload(), 5000); }
                else { showToast('Update Failed!', true); }
            };
            xhr.open('POST', '/update');
            xhr.send(formData);
        }

        function exitConfig() {
            if(confirm("Exit configuration?")) {
                fetch('/exit').then(() => {
                    document.getElementById('mainContainer').style.display = 'none';
                    document.getElementById('exitScreen').style.display = 'block';
                });
            }
        }
        
        fetch('/getConfig')
            .then(res => res.json())
            .then(data => {
                // Update Heading with Device Details
                if(data.devId && data.ver) {
                    document.getElementById('deviceTitle').textContent = `NISO204 Device Management | ${data.devId} | ${data.ver}`;
                }

                if(data.ssid) document.getElementById('ssid').value = data.ssid;
                if(data.nexusUrl) document.getElementById('nexusUrl').value = data.nexusUrl;
                if(data.gateway) document.getElementById('gateway').value = data.gateway;
                if(data.port) document.getElementById('port').value = data.port;
                
                // Persistence Logic for Mode
                if(data.mode) {
                    const modeSelect = document.getElementById('appMode');
                    const savedMode = data.mode.trim().toLowerCase();
                    for(let i=0; i < modeSelect.options.length; i++) {
                        if(modeSelect.options[i].value.toLowerCase() === savedMode) {
                            modeSelect.selectedIndex = i;
                            break;
                        }
                    }
                    toggleModeFields();
                }
                
                document.getElementById('cycleDuration').value = (data.cycleDuration >= 3) ? data.cycleDuration : 15;
                document.getElementById('bpCycleDuration').value = (data.bpCycleDuration >= 3) ? data.bpCycleDuration : 60;
            });
    </script>
</body>
</html>
)rawliteral";

#endif