# Complete Beginner Setup Guide
## ESP32-S3 IR-to-USB HID Controller

This guide assumes you're starting from scratch on macOS. Follow each step in order.

---

## Part 1: Install Required Software

### Step 1: Install VS Code

1. Go to https://code.visualstudio.com/
2. Download the macOS version (Apple Silicon or Intel, depending on your Mac)
3. Open the downloaded `.zip` file
4. Drag "Visual Studio Code" to your Applications folder
5. Open VS Code from Applications

### Step 2: Install Homebrew (if you don't have it)

Homebrew is a package manager for macOS that makes installing developer tools easy.

1. Open **Terminal** (press `Cmd + Space`, type "Terminal", press Enter)
2. Paste this command and press Enter:
   ```bash
   /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
   ```
3. Follow the prompts (you'll need to enter your password)
4. **Important**: After installation, Homebrew will show you commands to add it to your PATH. Run those commands!

### Step 3: Install Git

In Terminal, run:
```bash
brew install git
```

Then configure Git with your name and email:
```bash
git config --global user.name "Your Name"
git config --global user.email "your.email@example.com"
```

### Step 4: Install PlatformIO Extension in VS Code

1. Open VS Code
2. Click the **Extensions** icon in the left sidebar (looks like 4 squares)
3. Search for "PlatformIO IDE"
4. Click **Install** on "PlatformIO IDE" by PlatformIO
5. Wait for installation (may take a few minutes, watch the bottom status bar)
6. When prompted, **Restart VS Code**

### Step 5: Install Python (PlatformIO needs it)

```bash
brew install python
```

### Step 6: Verify USB Drivers

macOS should recognize ESP32-S3 boards automatically. To verify:

1. Plug your ESP32-S3 into your Mac via the **USB-UART port** (try both ports - the UART one will show up as a serial device)
2. In Terminal, run:
   ```bash
   ls /dev/cu.*
   ```
3. You should see something like `/dev/cu.usbserial-XXXX` or `/dev/cu.wchusbserial-XXXX`

If nothing shows up, you may need to install drivers:
- For CH340 chip: https://github.com/adrianmihalko/ch340g-ch34g-ch34x-mac-os-x-driver
- For CP2102 chip: https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers

---

## Part 2: Identify Your USB Ports

Your ESP32-S3 dev board has two USB-C ports:

### USB-UART Port (for programming & debugging)
- Usually labeled "UART" or "COM" or just "USB"
- This is what you'll use to upload code
- Serial monitor output appears here
- **Use this port during development**

### USB-OTG Port (for native USB / HID)
- Usually labeled "USB" or "OTG" or "USB-OTG"
- This becomes your keyboard device when the project is done
- **Connect this to your Raspberry Pi later**

### How to tell which is which:
1. Plug into one port
2. Run `ls /dev/cu.*` in Terminal
3. If you see a new serial device, that's the UART port
4. The other port is the OTG port

**Write this down!** Note which physical port (left/right, top/bottom) is UART and which is OTG.

---

## Part 3: Create Project Folder Structure

### Step 1: Create the project directory

In Terminal:
```bash
# Create a projects folder in your home directory (if you don't have one)
mkdir -p ~/Projects

# Create the project folder
mkdir -p ~/Projects/esp32-ir-remote

# Navigate into it
cd ~/Projects/esp32-ir-remote
```

### Step 2: Initialize Git repository

```bash
git init
```

### Step 3: Create initial project files

Create a `.gitignore` file:
```bash
cat > .gitignore << 'EOF'
.pio
.vscode/.browse.c_cpp.db*
.vscode/c_cpp_properties.json
.vscode/launch.json
.vscode/ipch
.DS_Store
*.pyc
__pycache__
EOF
```

Create the initial `claude.md` file (this is what Claude Code reads/updates):
```bash
cat > claude.md << 'EOF'
# ESP32-S3 IR-to-USB HID Controller

## Project Overview
Building a Flirc-style IR receiver that converts infrared remote signals to USB keyboard inputs for controlling Kodi on a Raspberry Pi.

## Hardware
- ESP32-S3-N16R8 dev board (16MB Flash, 8MB PSRAM)
- HX-M121 IR receiver module (38kHz)
- Two USB-C ports: one for UART (programming), one for OTG (HID output)
- Buttons: RST (reset), BOOT (can be used for mode switching)

## Pin Assignments
- IR Receiver Data: GPIO4
- BOOT Button: GPIO0 (directly accessible, directly on the board)
- USB OTG: GPIO19 (D-), GPIO20 (D+) - directly connected to USB-OTG port

## Development Status

### Current Phase: Setup
- [ ] PlatformIO project created
- [ ] Basic blink test working
- [ ] IR receiver test working
- [ ] USB HID test working

### Phase 1: Basic IR + USB HID (MVP)
- [ ] IR receiving with IRremoteESP8266
- [ ] USB HID keyboard output
- [ ] Hardcoded test mappings
- [ ] End-to-end test: remote → keystroke

### Phase 2: Storage + Basic Web UI
- [ ] NVS storage for mappings
- [ ] WiFi AP mode
- [ ] Basic web server
- [ ] API endpoints

### Phase 3: Learning Mode
- [ ] Learning state machine
- [ ] Web UI for learning flow
- [ ] Visual feedback

### Phase 4: Polish
- [ ] Full web UI with visual remote layout
- [ ] Profile templates (Kodi, etc.)
- [ ] Import/export JSON
- [ ] OTA updates

## Architecture Notes
(Claude Code will fill this in as the project develops)

## Known Issues / Bugs
(Track issues here as they arise)

## Git Commit Convention
- Use descriptive commit messages
- Commit after each working feature
- Format: "type: description" (e.g., "feat: add IR receiver initialization")
- Types: feat, fix, refactor, docs, test, chore

## Files Overview
(Claude Code will update this as files are created)

## Testing Notes
(Document test results and observations here)
EOF
```

### Step 4: Make initial Git commit

```bash
git add .
git commit -m "chore: initial project setup with claude.md"
```

### Step 5: Open project in VS Code

```bash
code .
```

This opens VS Code in the current folder.

---

## Part 4: Wire Up Your Hardware

Before coding, connect your IR receiver to the ESP32-S3:

### HX-M121 IR Receiver Connections:
| IR Module Pin | ESP32-S3 Pin |
|---------------|--------------|
| VCC           | 3.3V         |
| GND           | GND          |
| DAT (or S/OUT)| GPIO4        |

**Note**: Use 3.3V, not 5V. The ESP32-S3 GPIOs are 3.3V and the HX-M121 works fine at 3.3V.

### Finding the pins on your board:
- Look for pins labeled "3V3" or "3.3V" for power
- Look for "GND" for ground
- GPIO4 might be labeled "4", "IO4", "D4", or "GPIO4"

If you don't have jumper wires, you'll need:
- 3x female-to-female jumper wires (if your IR module has pins)
- Or a small breadboard and male-to-male wires

---

## Part 5: Verify Everything is Working

### Test 1: PlatformIO is working

1. In VS Code, click the PlatformIO icon in the left sidebar (alien head icon)
2. Click "New Project" under "PIO Home"
   - Name: test-blink
   - Board: Espressif ESP32-S3-DevKitC-1
   - Framework: Arduino
   - Location: Use a temporary location
3. Wait for it to initialize
4. Once done, you can close this test project

### Test 2: Your ESP32 is detected

1. Plug in your ESP32-S3 via the UART port
2. In VS Code, open the PlatformIO sidebar
3. Look for "Devices" - your board should appear

---

## Part 6: Create the Real Project with Claude Code

Now you're ready to have Claude Code create the actual project!

### The Prompt to Give Claude Code:

Copy and paste this entire prompt:

---

**START OF PROMPT**

I want to build an ESP32-S3 IR-to-USB HID controller (a DIY Flirc clone). I have my project folder set up at the current location with a claude.md file that tracks project status.

**CRITICAL INSTRUCTIONS:**
1. **Always update claude.md** after completing any significant work - update the checklist, add architecture notes, document any issues found, and keep the "Files Overview" section current.
2. **Commit to git frequently** with descriptive messages after each working feature or significant change. Use the format "type: description" (feat/fix/refactor/docs/test/chore).
3. **Test incrementally** - don't write too much code before testing. Build features one at a time.
4. **If something doesn't work**, document it in claude.md under "Known Issues" before moving on.

**Hardware:**
- ESP32-S3-N16R8 dev board with two USB-C ports (UART for programming, OTG for HID)
- HX-M121 IR receiver on GPIO4
- BOOT button on GPIO0 (can use for mode switching)

**Project Goal:**
Create a device that:
1. Receives IR signals from any universal remote
2. Maps those signals to USB HID keyboard keys
3. Outputs keystrokes to control Kodi on a Raspberry Pi
4. Has a web interface for configuring the mappings

**Start with Phase 1 (MVP):**
1. Create the PlatformIO project with proper ESP32-S3 USB configuration
2. Get IR receiving working (print received codes to serial)
3. Get USB HID keyboard output working (send test keystrokes)
4. Create a few hardcoded mappings to test end-to-end

Use these libraries:
- IRremoteESP8266 for IR decoding
- Arduino framework's built-in TinyUSB for USB HID
- ESPAsyncWebServer for later web interface

For the platformio.ini, make sure to configure USB properly:
- The OTG port should be the HID device
- The UART port should remain available for serial debugging

Please start by creating the project structure and a basic test to verify the IR receiver is working. Update claude.md as you go.

**END OF PROMPT**

---

## Part 7: Working with Claude Code

### Basic Claude Code Commands:
- Type your request in natural language
- Claude Code can create files, edit files, run terminal commands
- It will ask for permission before making changes

### Tips for Success:

1. **Be patient with builds** - First PlatformIO build downloads a lot of files

2. **If USB HID doesn't work**, check:
   - You're using the OTG port, not the UART port
   - The build flags in platformio.ini are correct

3. **To test IR receiver:**
   - Open Serial Monitor (PlatformIO sidebar → Monitor)
   - Point remote at IR receiver
   - Press buttons - you should see codes printed

4. **If serial monitor shows garbage:**
   - Check baud rate is 115200
   - Make sure you're connected to UART port

5. **Keep Claude Code on track:**
   - If it goes off-course, remind it to update claude.md
   - Ask it to commit before moving to new features
   - Request it test things before moving on

### Common Commands You'll Use:

"Please commit the current changes with message 'feat: add IR receiver'"

"Update claude.md with what we just completed"

"Can you test if the IR receiver is working before we continue?"

"Let's pause and make sure this compiles before adding more"

---

## Troubleshooting

### PlatformIO won't install
- Make sure Python is installed: `python3 --version`
- Try restarting VS Code
- Check PlatformIO home for error messages

### Board not detected
- Try a different USB cable (some are charge-only)
- Try both USB ports
- Check System Information → USB to see if device appears

### Code won't upload
- Hold BOOT button while pressing RST, then release both
- Try lower upload speed in platformio.ini: `upload_speed = 115200`

### Serial monitor blank
- Check baud rate matches code (115200)
- Make sure you're on the UART port, not OTG port

### IR receiver not working
- Check wiring (VCC→3.3V, GND→GND, DAT→GPIO4)
- Try a different GPIO pin
- Make sure nothing is blocking the IR receiver

---

## Quick Reference

### Your Project Location
```
~/Projects/esp32-ir-remote
```

### Key Terminal Commands
```bash
cd ~/Projects/esp32-ir-remote    # Go to project
code .                            # Open in VS Code
git status                        # See what's changed
git log --oneline                 # See commit history
```

### VS Code Shortcuts
- `Cmd + Shift + P` - Command palette
- `Cmd + `` ` - Toggle terminal
- `Cmd + S` - Save file
- `Cmd + B` - Toggle sidebar

### PlatformIO Shortcuts (bottom toolbar)
- ✓ (checkmark) - Build/compile
- → (arrow) - Upload to board
- 🔌 (plug) - Serial monitor
- 🗑️ (trash) - Clean build

---

## Next Steps After Setup

Once Claude Code has Phase 1 working:
1. Test with your actual remote
2. Note which protocol your remote uses (NEC, RC5, etc.)
3. Move to Phase 2 for web configuration

Good luck! 🎉
