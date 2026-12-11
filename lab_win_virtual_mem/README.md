TASK 1

1. Нажми Win.
2. Начни вводить x64 Native Tools Command Prompt.
3. Открой найденную программу.

4. Компиляция и запуск
В Developer Command Prompt:
cl /W4 virtual_memory.c

В Developer Command Prompt выполни:
cd /d "C:\Users\home\Documents\Polytech\OS\labs_operating_systems\lab_win_virtual_mem"

Затем:
code .

Шаг 4. Компилируем
Уже во встроенном терминале VS Code:
cl /W4 virtual_memory.c

Запускаем:
.\virtual_memory.exe

TASK 2

cl /W4 /DREALTIME /D_CRT_SECURE_NO_WARNINGS task23.c
