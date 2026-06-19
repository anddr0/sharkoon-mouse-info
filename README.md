## Sharkoon Mouse Monitor

A lightweight, event-driven hardware monitor for Sharkoon wireless mice on Linux (tested on Pop!_OS / Ubuntu). It captures vendor-defined HID reports directly from the kernel to track battery status and DPI levels without interfering with regular mouse movement or causing micro-stutters.

### Architecture

The project splits the driver logic into two isolated layers:

1. **C Daemon:** Runs as a root-level `systemd` service triggered by `udev`. It listens to the raw `/dev/hidrawX` file stream, filters out cursor coordinates, and updates device state in the RAM-disk (`/tmp/`).
2. **Python Tray:** Runs in the user space via desktop autostart. It utilizes `pystray` and `Pillow` to display a system tray icon with an dynamic, non-clickable info panel, refreshing instantly when state changes.

---

### Installation & Deployment

#### 1. Backend Setup (C Daemon)

Compile the C source code and move the binary to your local system path:

```bash
gcc main.c -o mouse_daemon
sudo cp mouse_daemon /usr/local/bin/mouse_daemon

```

Create a template `systemd` service to handle dynamic `hidraw` device assignments:

```bash
sudo nano /etc/systemd/system/sharkoon@.service

```

```ini
[Unit]
Description=Sharkoon Mouse Daemon for %I

[Service]
Type=simple
ExecStart=/usr/local/bin/mouse_daemon /dev/%I
Restart=no
KillMode=control-group

```

Create a `udev` rule to automatically spawn or kill the service whenever the USB receiver is plugged in, removed, or waking up from system suspend:

```bash
sudo nano /etc/udev/rules.d/99-sharkoon.rules

```

```udev
ACTION=="add", SUBSYSTEM=="hidraw", ATTRS{idVendor}=="1ea7", ATTRS{idProduct}=="0064", TAG+="systemd", ENV{SYSTEMD_WANTS}="sharkoon@%k.service"
ACTION=="remove", SUBSYSTEM=="hidraw", ENV{ID_VENDOR_ID}=="1ea7", ENV{ID_MODEL_ID}=="0064", RUN+="/bin/systemctl stop sharkoon@%k.service"

```

Reload the kernel subsystems to apply rules immediately:

```bash
sudo systemctl daemon-reload
sudo udevadm control --reload-rules
sudo udevadm trigger

```

#### 2. Frontend Setup (Python Tray)

Navigate to your script directory, initialize a localized virtual environment, and install required UI bindings:

```bash
cd ~/my-scripts/sharkoon-mouse-tray
python3 -m venv .venv
./.venv/bin/pip install -r requirements.txt

```

*(Make sure a `mouse.png` asset is present in this folder for the tray icon).*

To launch the tray application seamlessly upon user desktop login, create an autostart entry:

```bash
mkdir -p ~/.config/autostart
nano ~/.config/autostart/sharkoon-mouse-tray.desktop

```

```ini
[Desktop Entry]
Type=Application
Exec=/home/anddro/my-scripts/sharkoon-mouse-tray/.venv/bin/python /home/anddro/my-scripts/sharkoon-mouse-tray/tray.py
X-GNOME-Autostart-Delay=5
Hidden=false
NoDisplay=false
X-GNOME-Autostart-enabled=true
Name=Sharkoon Mouse Monitor
Comment=Displays battery life and current DPI levels in the system tray

```

---

### IPC File Format

Communication between components relies on a text-based format written straight to a volatile RAM-buffer, ensuring zero wear on physical SSD sectors:

`cat /tmp/sharkoon-mouse-info.txt`

```text
DPI_LEVEL=2
BATTERY=99

```
