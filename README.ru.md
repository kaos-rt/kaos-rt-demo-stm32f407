# Демо КАОС для STM32F407

[English](README.md) · **Русский**

Проект рассчитан на плату STM32F407ZET6 Black Board и использует STM32CubeMX,
STM32 HAL и CMake. Автомат КАОС раз в секунду выводит uptime через RTT,
используя ST-Link и штатное подключение SWD.

## Сборка

Склонируйте репозиторий вместе с подмодулем КАОС:

```sh
git clone --recurse-submodules https://github.com/kaos-rt/kaos-rt-demo-stm32f407.git
cd kaos-rt-demo-stm32f407
```

Если репозиторий уже склонирован, выполните `git submodule update --init`.

Откройте корень проекта в VS Code и выберите пресет конфигурации CMake `Debug`.
Для сборки из терминала добавьте CMake, Ninja и `arm-none-eabi-gcc` в `PATH` и
выполните:

```sh
cmake --preset Debug
cmake --build --preset Debug
```

Сборка проверена с GNU Tools for STM32 (GCC 15.3.1). Образ находится в
`build/Debug/kaos-rt-demo-stm32f407.elf`. Для оптимизированной сборки используйте
пресет `Release`.

## Настройка платы

Чтобы изменить конфигурацию, откройте [файл .ioc](kaos-rt-demo-stm32f407.ioc) в
STM32CubeMX. Проект использует HSE 8 МГц и системную частоту 168 МГц. TIM2
настроен на шаг 1 мкс, его глобальное прерывание включено. Время HAL
отсчитывает SysTick. КАОС использует TIM2 для uptime с шагом 1 мкс и
логических тиков по 8 мкс (125 кГц).

## Прошивка из VS Code

1. Откройте корень проекта в VS Code с расширением STM32CubeIDE.
   Выберите пресет CMake `Debug` и подключите ST-Link к плате по SWD.
2. В панели **Run and Debug** выберите **STM32F407: Flash and Debug (ST-Link)**
   и нажмите **F5**. [Конфигурация запуска](.vscode/launch.json) собирает
   активный пресет, прошивает его ELF и проверяет запись.
3. Отладчик остановится на `main()`. Нажмите **Continue**, чтобы запустить прошивку.

### Загрузка и запуск без отладчика

Установите OpenOCD 0.12 или новее и остановите предыдущий сеанс OpenOCD,
если он занимает ST-Link для RTT. В панели **Run and Debug** выберите
**STM32F407: Flash and Run (ST-Link)** и нажмите **F5**. VS Code соберёт
пресет `Debug`, запишет и проверит ELF, запустит прошивку через сброс
МК и освободит ST-Link. После успешной записи окно запуска закроется.

## Просмотр RTT в VS Code

1. После **Flash and Debug** завершите сеанс отладки и нажмите **RESET** на плате.
   После **Flash and Run** прошивка уже работает.
2. Установите OpenOCD 0.12 или новее (`brew install open-ocd` на macOS).
   Откройте **Terminal → New Terminal** в VS Code и из корня проекта запустите:

   ```sh
   openocd -f openocd-rtt.cfg
   ```

3. Откройте второй терминал в VS Code и запустите читатель на Python 3:

   ```sh
   python3 read-rtt.py
   ```

В терминале появятся строки вида `uptime: 1 s`. RTT работает через SWDIO
и SWCLK. Настраивать скорость в терминале не нужно.

В [main.c](Core/Src/main.c) один периодический таймер КАОС ставит
`Sys_Timeout` автомату `FSM_Uptime`. Автомат вызывает `printf()`, а `_write()`
передаёт строку в кольцевой буфер RTT на 64 байта по запросу читателя.
Пока читатель закрыт, строки не накапливаются. При подключении читатель
сначала синхронизируется и затем показывает только свежие ответы. Запускайте
один читатель за раз, для выхода нажмите **Ctrl+C**. Подробнее в [документации OpenOCD по RTT](https://openocd.org/doc-release/html/General-Commands.html).

## Лицензия

Собственный код и документация демо распространяются по
[Apache License 2.0](LICENSE). Файлы, сгенерированные STM32CubeMX, STM32 HAL
и CMSIS сохраняют указанные в них авторские уведомления и условия лицензий.
См. [лицензию STM32 HAL](Drivers/STM32F4xx_HAL_Driver/LICENSE.txt) и
[лицензию CMSIS](Drivers/CMSIS/LICENSE.txt).
