# Задание 1: C++ классы для работы с SPI памятью

## Описание

Реализация C++ классов для работы с SPI EEPROM (25LC040A) и NOR Flash (W25Q128) памятью через bit-banging драйвер.

## Структура проекта

```
Task1_SPI_Memory/
├── include/
│   ├── spi_driver.h          # Абстрактный интерфейс SPI драйвера
│   ├── spi_memory_base.h     # Базовый класс для SPI памяти
│   ├── eeprom_25lc040a.h     # Класс для EEPROM 25LC040A
│   └── nor_flash_w25q128.h   # Класс для NOR Flash W25Q128
├── src/
│   ├── spi_memory_base.cpp   # Реализация базового класса
│   ├── eeprom_25lc040a.cpp   # Реализация для EEPROM
│   └── nor_flash_w25q128.cpp # Реализация для NOR Flash
└── README.md
```

## Архитектура

### Иерархия классов

```
ISpiDriver (абстрактный интерфейс)
    ↑
    │ (использует)
    │
SpiMemoryBase (абстрактный базовый класс)
    ↑
    ├── Eeprom25LC040A (EEPROM 25LC040A)
    └── NorFlashW25Q128 (NOR Flash W25Q128)
```

### ISpiDriver

Абстрактный интерфейс для SPI bit-banging драйвера.

**Методы:**
- `init()` - инициализация интерфейса
- `deinit()` - деинициализация
- `csLow()` / `csHigh()` - управление линией Chip Select
- `transferByte()` - передача/приём одного байта
- `transmit()` / `receive()` - передача/приём массива байт

### SpiMemoryBase

Базовый класс с общим интерфейсом для работы с SPI памятью.

**Методы записи/чтения:**
- `writeBit()` / `readBit()` - работа с отдельным битом
- `writeByte()` / `readByte()` - работа с байтом
- `writeData()` / `readData()` - работа с массивом байт

### Eeprom25LC040A

Класс для работы с 4 Kbit SPI EEPROM 25LC040A.

**Характеристики:**
- Размер: 512 байт
- Размер страницы: 16 байт
- Адресация: 9-битная (A8 встроен в команду)

### NorFlashW25Q128

Класс для работы с 128 Mbit SPI NOR Flash W25Q128.

**Характеристики:**
- Размер: 16 MB
- Размер страницы: 256 байт
- Размер сектора: 4 KB
- Размер блока: 64 KB
- Адресация: 24-битная

**Особенности NOR Flash:**
- Перед записью необходимо выполнить стирание сектора/блока
- Запись возможна только из 1 в 0
- Дополнительные методы: `eraseSector()`, `eraseBlock()`, `eraseChip()`

## Различия между EEPROM и NOR Flash

| Параметр | EEPROM 25LC040A | NOR Flash W25Q128 |
|----------|-----------------|-------------------|
| Ёмкость | 512 байт | 16 MB |
| Размер страницы | 16 байт | 256 байт |
| Минимальная единица стирания | 1 байт | 4 KB (сектор) |
| Стирание перед записью | Не требуется | Обязательно |
| Время записи страницы | 5 мс | 3 мс |
| Адресация | 9-битная | 24-битная |
| Число циклов перезаписи | ~1 000 000 | ~100 000 |

## Пример использования

```cpp
#include "eeprom_25lc040a.h"
#include "nor_flash_w25q128.h"

// Реализация конкретного SPI драйвера
class MySpiDriver : public ISpiDriver {
    // ... реализация методов ...
};

int main() {
    MySpiDriver spiDriver;
    
    // Работа с EEPROM
    Eeprom25LC040A eeprom(&spiDriver);
    eeprom.init();
    
    uint8_t data = 0x55;
    eeprom.writeByte(0x00, data);
    
    uint8_t readData;
    eeprom.readByte(0x00, &readData);
    
    // Работа с NOR Flash
    NorFlashW25Q128 flash(&spiDriver);
    flash.init();
    
    // Для NOR Flash сначала нужно стереть сектор
    flash.eraseSector(0);
    
    uint8_t buffer[256];
    // ... заполнение буфера ...
    flash.writeData(0x00, buffer, sizeof(buffer));
    
    return 0;
}
```

## Сборка

Для компиляции необходим C++11 совместимый компилятор.

```bash
g++ -std=c++11 -I include src/*.cpp -o spi_memory_demo
```

## Документация

Код документирован в формате Doxygen.
