# N-Body Gravity Simulation (OpenCL + Raylib)

Лабораторная работа по программированию на GPU: моделирование гравитационного взаимодействия $N$ тел с использованием **OpenCL** и 3D-визуализацией на **raylib**. Включает сравнение производительности вычислений на CPU и GPU.

## Структура проекта

* `src/` — исходный код на C (`main.c`) и вычислительное ядро для GPU (`kernel.cl`).
* `include/` — заголовочные файлы OpenCL и raylib.
* `lib/` — предкомпилированные библиотеки (`libraylib.a`, `OpenCL.lib`) для Windows x64 (MinGW).
* `bin/` — директория для итогового исполняемого файла и `OpenCL.dll`.

---

## Сборка и запуск

> **Важно:** Запускать программу необходимо строго из корневой папки репозитория, чтобы исполняемый файл корректно находил путь к `src/kernel.cl`.

### Windows (MinGW / GCC)
Все необходимые зависимости уже включены в репозиторий (`include/`, `lib/`, `bin/OpenCL.dll`). Достаточно иметь установленный компилятор **GCC (MinGW-w64)** и актуальные драйверы видеокарты.

1. Скомпилируйте проект:
   ```powershell
   gcc src/main.c -o bin/main.exe -Iinclude -Llib -lraylib -lOpenCL -lopengl32 -lgdi32 -lwinmm -O2
   ```
2. Запустите программу:
   ```powershell
   .\bin\main.exe
   ```

---

### Linux (Ubuntu / Debian)
На Linux используются системные библиотеки вместо файлов из папки `lib/`.

1. Установите компилятор и зависимости:
   ```bash
   sudo apt update
   sudo apt install build-essential ocl-icd-opencl-dev libraylib-dev
   ```
2. Скомпилируйте проект:
   ```bash
   gcc src/main.c -o bin/main -Iinclude -lraylib -lOpenCL -lGL -lm -lpthread -ldl -lrt -lX11 -O2
   ```
3. Запустите программу:
   ```bash
   ./bin/main
   ```

---

### macOS
На macOS OpenCL входит в состав системы (как системный фреймворк), а `raylib` устанавливается через Homebrew.

1. Установите `raylib`:
   ```bash
   brew install raylib
   ```
2. Скомпилируйте проект:
   ```bash
   clang src/main.c -o bin/main -Iinclude -I\((brew --prefix raylib)/include -L\)(brew --prefix raylib)/lib -lraylib -framework OpenCL -framework Cocoa -framework IOKit -framework OpenGL -O2
   ```
3. Запустите программу:
   ```bash
   ./bin/main
   ```
