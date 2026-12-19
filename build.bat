@echo off

wsl --cd "%~dp0." -e bash -lic "sudo bash build.sh"

