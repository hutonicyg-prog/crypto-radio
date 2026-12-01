# Быстрый старт

## Собрать проект

```bash
mkdir build && cd build
cmake .. -G "Visual Studio 17 2022"
cmake --build . --config Release
```

## Запустить

```bash
cd Release
CryptoRadio.exe
```

## Запуск из корня проекта (альтернативный способ)

```bash
cd build
cmake --build . --config Release --target CryptoRadio -- /m
# Исполняемый файл появится в build/Release/CryptoRadio.exe
```

## Добавить новые файлы

Добавьте .cpp файлы в `SOURCES` в CMakeLists.txt.
