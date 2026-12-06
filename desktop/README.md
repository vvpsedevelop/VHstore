# VHstore Desktop

Windows companion for VHstore. It displays the shared catalog, discovers a PS4
on the same LAN, pairs using a code displayed by the console, and submits a
selected catalog ID to the console.

## Run from source
Python 3.10+ with Tkinter:
    py -3 desktop/vhstore_desktop.py

## Build Windows executable
    py -3 -m pip install pyinstaller
    py -3 -m PyInstaller --onefile --windowed --name VHstore-Desktop desktop/vhstore_desktop.py

The executable is written to dist/VHstore-Desktop.exe.

## Status
The desktop client is implemented and its Windows executable is built by GitHub Actions. The PS4 LAN receiver is not. Pairing and
queue submission will fail until the console-side endpoints described in
../docs/pc-companion-protocol.md are implemented in the PS4 app. The PC does
not transfer files; the PS4 is intended to download directly from its validated
source after accepting the job.
