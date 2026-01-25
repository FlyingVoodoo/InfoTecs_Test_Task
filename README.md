# InfoTecs Test Task

Решение тестового задания InfoTecs.

## Структура проекта

```
InfoTecs_Test_Task/
├── Task1_SPI_Memory/         # Задание 1: C++ классы для SPI памяти
│   ├── include/
│   │   ├── spi_driver.h
│   │   ├── spi_memory_base.h
│   │   ├── eeprom_25lc040a.h
│   │   └── nor_flash_w25q128.h
│   ├── src/
│   │   ├── spi_memory_base.cpp
│   │   ├── eeprom_25lc040a.cpp
│   │   └── nor_flash_w25q128.cpp
│   └── README.md
│
├── Task2_CustomAllocator/    # Задание 2: Кастомный аллокатор на C
│   ├── include/
│   │   └── custom_allocator.h
│   ├── src/
│   │   ├── custom_allocator.c
│   │   └── main.c
│   └── README.md
│
└── README.md
```

## Задание 1: C++ классы для работы с SPI памятью

Реализация набора C++ классов для работы с микросхемами SPI памяти:
- **EEPROM 25LC040A** - 4 Kbit (512 байт)
- **NOR Flash W25Q128** - 128 Mbit (16 MB)

Подробное описание в [Task1_SPI_Memory/README.md](Task1_SPI_Memory/README.md)

## Задание 2: Кастомный аллокатор памяти

Реализация кастомного аллокатора на языке C с поддержкой двух размеров блоков:
- **15 байт** - малые блоки
- **180 байт** - большие блоки

Подробное описание в [Task2_CustomAllocator/README.md](Task2_CustomAllocator/README.md)
