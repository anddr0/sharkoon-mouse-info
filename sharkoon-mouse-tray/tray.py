import time
import os
import pystray
from PIL import Image, ImageDraw
from pystray import MenuItem as item

FILE_PATH = "/tmp/sharkoon-mouse-info.txt"

def get_icon_image():
    if os.path.exists("/home/anddro/my-scripts/sharkoon-mouse-tray/mouse.png"):
        return Image.open("/home/anddro/my-scripts/sharkoon-mouse-tray/mouse.png")
    
    width = 64
    height = 64
    image = Image.new('RGB', (width, height), 'black')
    dc = ImageDraw.Draw(image)
    dc.rectangle((width // 2, 0, width, height // 2), fill='white')
    dc.rectangle((0, height // 2, width // 2, height), fill='white')
    return image

def on_exit(icon, item):
    icon.stop()

def read_mouse_status():
    try:
        info = {}
        with open(FILE_PATH, 'r') as f:
            for line in f:
                if '=' in line:
                    key, value = line.strip().split('=', 1)
                    info[key] = value
        
        dpi = info.get('DPI_LEVEL', '?')
        battery = info.get('BATTERY', '?')
        
        return f"🔋 Батарея: {battery}%\n🎯 Уровень DPI: {dpi}"
        
    except FileNotFoundError:
        return "⏳ Ожидание данных от мыши..."
    except Exception:
        return "❌ Ошибка чтения"

def monitor_loop(icon):
    icon.visible = True
    last_status = ""
    
    while icon.visible:
        current_status = read_mouse_status()
        
        if current_status != last_status:
            icon.menu = pystray.Menu(
                item(current_status, lambda: None, enabled=False),
                pystray.Menu.SEPARATOR,
                item('Выход', on_exit)
            )
            icon.update_menu()
            last_status = current_status
            
        time.sleep(1)

icon = pystray.Icon(
    "mouse_tray", 
    get_icon_image(), 
    "Sharkoon Monitor"
)

icon.run(setup=monitor_loop)
