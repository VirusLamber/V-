@echo off
REG ADD "HKCU\Environment" /v PATH /t REG_EXPAND_SZ /d "%PATH%;C:\Users\Student\Desktop\V\V+\bin"
echo done
pause