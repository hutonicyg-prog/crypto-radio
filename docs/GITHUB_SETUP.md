# Инструкция по отправке на GitHub

## 1. Инициализация репозитория

```bash
cd C:\Users\IcyGH\Desktop\Proecti\433MG\crypto_project

# Инициализируем git
git init

# Создаём .gitignore (уже создан)
# .gitignore уже существует в проекте
```

## 2. Добавление файлов

```bash
# Добавить все файлы
git add .

# Проверить что будет добавлено
git status
```

## 3. Первый коммит

```bash
git commit -m "Initial commit: Crypto Radio Channel Module

- Double encryption: ChaCha20 + GOST Knizhnik
- LZ77 compression
- Radio channel emulation
- Packet retransmission mechanism"
```

## 4. Создание репозитория на GitHub

1. Перейдите на https://github.com/new
2. Введите имя репозитория, например `crypto-radio`
3. Сделайте **Public** или **Private**
4. Нажмите **Create repository**

## 5. Отправка на GitHub

Скопируйте команды из GitHub и выполните их в терминале:

```bash
# Свяжите локальный репозиторий с удалённым
git remote add origin https://github.com/ВАШ_НИК/crypto-radio.git

# Переименуйте ветку в main (если нужно)
git branch -M main

# Отправьте код
git push -u origin main
```

## 6. Проверка

Откройте https://github.com/ВАШ_НИК/crypto-radio — должен быть виден весь проект.

## Игнорируемые файлы

`.gitignore` уже настроен и игнорирует:
- `build/` — директория сборки
- `*.exe` — бинарные файлы
- `output/` — временные файлы
- `obtaining/` — сохранённые файлы
- IDE файлы (.vs/, .suo и т.д.)
