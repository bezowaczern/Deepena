"""Windows launcher for esptool 4/5, using the same interpreter as pyserial."""
from importlib.metadata import version, PackageNotFoundError
from pathlib import Path
import subprocess
import sys

def main():
    try:
        major = version("esptool").split(".")[0]
        from serial.tools.list_ports import comports
    except (PackageNotFoundError, ImportError):
        sys.exit('Install esptool with py -3 -m pip install "esptool>=4,<6"')
    if major not in ("4","5"):
        sys.exit("Expected esptool 4 or 5.")
    root = Path(__file__).resolve().parent
    app = (root if (root/"dp666").is_dir() else root/".pio/build")/"dp666/firmware.bin"
    if not app.is_file() or not 0 < app.stat().st_size <= 0x3B0000:
        sys.exit("Missing or oversized firmware.bin.")
    ports = sorted(comports())
    if not ports:
        sys.exit("No serial ports detected.")
    print("Deepena ESP32 - app only at 0x10000 - 921600 baud - no backup or partition check")
    for n,port in enumerate(ports,1):
        print(f"{n}. {port.device}  {port.description}")
    choice = input("Select the radio port number to flash immediately (Enter cancels): ").strip()
    if not choice.isdecimal() or not 1 <= int(choice) <= len(ports):
        sys.exit("Cancelled.")
    reset,write = ("no-reset","write-flash") if major=="5" else ("no_reset","write_flash")
    result = subprocess.run([sys.executable,"-m","esptool","--chip","esp32","--port",
        ports[int(choice)-1].device,"--baud","921600","--before",reset,"--after",reset,write,"0x10000",str(app)])
    if result.returncode:
        sys.exit(result.returncode)
    print("Flash complete. Power cycle the radio without BOOT.")

if __name__=="__main__":
    main()
