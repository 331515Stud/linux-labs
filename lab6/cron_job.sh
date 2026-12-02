#!/bin/sh
# Скрипт, который запускает cron. Он печатает отметку времени и запускает
# программу из лабораторной №4. Весь вывод дописывается в cron.log.
DIR="$(cd "$(dirname "$0")" && pwd)"
LAB4="$DIR/../lab4"
{
    echo "===== Запуск cron: $(date '+%d.%m.%Y %H:%M:%S') ====="
    "$LAB4/thread_close" "$LAB4/input.txt"
    echo
} >> "$DIR/cron.log" 2>&1
