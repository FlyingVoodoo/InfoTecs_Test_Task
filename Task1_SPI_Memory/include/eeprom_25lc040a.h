/**
 * @file eeprom_25lc040a.h
 * @brief Класс для работы с EEPROM 25LC040A (512 байт) через SPI
 */

#ifndef EEPROM_25LC040A_H
#define EEPROM_25LC040A_H

#include "spi_memory_base.h"

/**
 * @brief Константы для EEPROM 25LC040A
 */
namespace Eeprom25LC040A_Const {
    /** @brief Размер памяти в байтах */
    constexpr uint32_t MEMORY_SIZE = 512;
    
    /** @brief Размер страницы в байтах */
    constexpr uint32_t PAGE_SIZE = 16;
    
    /** @brief Количество страниц */
    constexpr uint32_t PAGE_COUNT = MEMORY_SIZE / PAGE_SIZE;
    
    /** @brief Максимальное время записи страницы в мс */
    constexpr uint32_t WRITE_CYCLE_TIME_MS = 5;
    
    /** @brief Маска адреса */
    constexpr uint32_t ADDRESS_MASK = 0x1FF;
    
    /**
     * @brief Коды команд SPI EEPROM
     */
    enum class Command : uint8_t {
        READ   = 0x03,  ///< Чтение данных
        WRITE  = 0x02,  ///< Запись данных
        WRDI   = 0x04,  ///< Запретить запись
        WREN   = 0x06,  ///< Разрешить запись
        RDSR   = 0x05,  ///< Чтение регистра статуса
        WRSR   = 0x01   ///< Запись регистра статуса
    };
    
    /**
     * @brief Биты регистра статуса
     */
    enum class StatusBit : uint8_t {
        WIP  = 0x01,  ///< Write In Progress
        WEL  = 0x02,  ///< Write Enable Latch
        BP0  = 0x04,  ///< Block Protection bit 0
        BP1  = 0x08   ///< Block Protection bit 1
    };
}

/**
 * @brief Класс для работы с EEPROM 25LC040A
 * 
 * Реализует интерфейс SpiMemoryBase для работы с 4 Kbit SPI EEPROM.
 * Особенность: 9-битная адресация, старший бит адреса передаётся
 * в составе команды (бит 3).
 */
class Eeprom25LC040A : public SpiMemoryBase {
public:
    /**
     * @brief Конструктор
     * @param driver Указатель на SPI драйвер
     */
    explicit Eeprom25LC040A(ISpiDriver* driver);

    /**
     * @brief Деструктор
     */
    ~Eeprom25LC040A() override = default;

    /**
     * @brief Инициализация EEPROM
     * @return Статус операции
     */
    MemoryStatus init() override;

    /**
     * @brief Записать один байт
     * @param address Адрес (0-511)
     * @param data Байт для записи
     * @return Статус операции
     */
    MemoryStatus writeByte(uint32_t address, uint8_t data) override;

    /**
     * @brief Прочитать один байт
     * @param address Адрес (0-511)
     * @param data Указатель для сохранения байта
     * @return Статус операции
     */
    MemoryStatus readByte(uint32_t address, uint8_t* data) override;

    /**
     * @brief Записать массив байт
     * @param address Начальный адрес
     * @param data Указатель на данные
     * @param length Количество байт
     * @return Статус операции
     */
    MemoryStatus writeData(uint32_t address, const uint8_t* data, size_t length) override;

    /**
     * @brief Прочитать массив байт
     * @param address Начальный адрес
     * @param data Указатель на буфер
     * @param length Количество байт
     * @return Статус операции
     */
    MemoryStatus readData(uint32_t address, uint8_t* data, size_t length) override;

    /**
     * @brief Получить размер памяти
     * @return 512 байт
     */
    uint32_t getCapacity() const override;

    /**
     * @brief Получить размер страницы
     * @return 16 байт
     */
    uint32_t getPageSize() const override;

    /**
     * @brief Проверить занятость памяти
     * @return true если запись в процессе
     */
    bool isBusy() override;

    /**
     * @brief Прочитать регистр статуса
     * @return Значение регистра статуса
     */
    uint8_t readStatusRegister();

    /**
     * @brief Записать регистр статуса
     * @param value Значение для записи
     * @return Статус операции
     */
    MemoryStatus writeStatusRegister(uint8_t value);

protected:
    /**
     * @brief Ожидание готовности EEPROM
     * @param timeoutMs Таймаут в миллисекундах
     * @return Статус операции
     */
    MemoryStatus waitReady(uint32_t timeoutMs) override;

    /**
     * @brief Разрешить запись
     * @return Статус операции
     */
    MemoryStatus writeEnable() override;

    /**
     * @brief Запретить запись
     * @return Статус операции
     */
    MemoryStatus writeDisable() override;

private:
    /**
     * @brief Записать страницу данных
     * @param address Адрес начала страницы
     * @param data Указатель на данные
     * @param length Количество байт (не более PAGE_SIZE)
     * @return Статус операции
     */
    MemoryStatus writePage(uint32_t address, const uint8_t* data, size_t length);

    /**
     * @brief Сформировать байт команды с учётом старшего бита адреса
     * @param cmd Базовая команда
     * @param address Адрес
     * @return Команда со встроенным битом A8
     */
    uint8_t buildCommand(Eeprom25LC040A_Const::Command cmd, uint32_t address) const;

    /**
     * @brief Проверить валидность адреса
     * @param address Адрес для проверки
     * @return true если адрес валиден
     */
    bool isValidAddress(uint32_t address) const;
};

#endif // EEPROM_25LC040A_H
