#!/bin/bash
set -e
echo "[*] Limpiando..."
make clean
echo "[*] Construyendo el módulo..."
make
echo "[*] Insertando el módulo..."
sudo insmod sjf_scheduler.ko
echo "[*] Verificando el módulo..."
sudo dmesg | tail
ls -l /proc/sjf_scheduler
echo "[*] Añadiendo procesos de prueba..."
echo "0 6" > /proc/sjf_scheduler
echo "2 8" > /proc/sjf_scheduler
echo "4 3" > /proc/sjf_scheduler
echo "[*] Resultados..."
cat /proc/sjf_scheduler
echo "[*] Removiendo el módulo..."
sudo rmmod sjf_scheduler
sudo dmesg | tail
echo "[*] Fin."
