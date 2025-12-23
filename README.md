# The_Game_Of_Dev

Тестовое задание, реализация по уровням (Levels).

## Статус
На данный момент реализованы уровни:
- Level 1 — CMake + hello world
- Level 2 — Docker окружение для сборки
- Level 3 — VS Code Dev Containers

## Структура по веткам
Каждый уровень зафиксирован отдельной веткой:
- `level_1` — Level 1: hello world
- `level_2` — Level 2: Docker build environment
- `level_3` — Level 3: VS Code devcontainer
- `main` — актуальная “финальная” ветка (сейчас соответствует Level 3)

## Сборка и запуск (локально)
Требования:
- CMake 3.16+
- C++ компилятор (MSVC или MinGW/clang)

Команды:
```bash
cmake -S . -B build
cmake --build build
./build/The_Game_Of_Dev
```

> На Windows бинарник может быть `.\build\Debug\The_Game_Of_Dev.exe` (если генератор Visual Studio).

## Сборка и запуск (Docker)
Требования:
- Docker Desktop (docker CLI должен работать)

Сборка образа:
```bash
docker build -t game-dev .
```

Запуск контейнера и сборка проекта внутри:
```bash
docker run --rm -it -v "${PWD}:/work" -w /work game-dev bash
rm -rf build
cmake -S . -B build -G Ninja
cmake --build build
./build/The_Game_Of_Dev
```

## VS Code Dev Container
Требования:
- VS Code
- расширение **Dev Containers**

Открытие:
- `Ctrl+Shift+P` → **Dev Containers: Reopen in Container**

Сборка внутри контейнера (терминал VS Code):
```bash
rm -rf build
cmake -S . -B build -G Ninja
cmake --build build
./build/The_Game_Of_Dev
```

## Примечание про build/
Папка `build/` не хранится в репозитории (в `.gitignore`), потому что кэш CMake зависит от пути
(Windows путь vs `/work` в контейнере) и вызывает конфликты.
