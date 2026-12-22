@echo off
setlocal
title Dustwake - Join a LAN raid
pushd "%~dp0"
powershell.exe -NoProfile -Command "$address=(Read-Host 'Host IPv4 address on your local network').Trim(); $ip=$null; if($address -notmatch '^([0-9]{1,3}\.){3}[0-9]{1,3}$' -or ![System.Net.IPAddress]::TryParse($address,[ref]$ip) -or $ip.IPAddressToString -ne $address){Write-Host 'Please use an IPv4 address such as 192.168.1.10';exit 1}; Start-Process -FilePath '.\Dustwake.exe' -ArgumentList $ip.IPAddressToString"
if errorlevel 1 pause
popd
endlocal
