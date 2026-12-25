param(
    [string]$FirmwarePath = "/mnt/c/Projects/Automation/hikvision_door_fw/.pio/build/esp32-c3/merged-binary.bin"
)

wsl -d Ubuntu-24.04 -u root -- esp-emu --chip esp32c3 --firmware $FirmwarePath
