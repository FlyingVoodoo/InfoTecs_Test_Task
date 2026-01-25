/**
 * @file spi_memory_base.h
 * @brief Базовый класс для работы с SPI памятью
 */

#ifndef SPI_MEMORY_BASE_H
#define SPI_MEMORY_BASE_H

#include "spi_driver.h"
#include <stdint.h>
#include <stddef.h>

/**
 * @brief Перечисление статусов операций с памятью
 */
enum class MemoryStatus {
    OK = 0,              ///< Операция выполнена успешно
    ERROR_BUSY,          ///< Память занята
    ERROR_WRITE_PROTECT, ///< Память защищена от записи
    ERROR_INVALID_ADDR,  ///< Неверный адрес
    ERROR_TIMEOUT,       ///< Таймаут операции
    ERROR_DRIVER,        ///< Ошибка драйвера
    ERROR_NULLPTR        ///< Передан нулевой указатель
};

/**
 * @brief Абстрактный базовый класс для SPI памяти
 * 
 * Предоставляет общий интерфейс для работы с различными типами SPI памяти
 * (EEPROM, NOR Flash и др.)
 */
class SpiMemoryBase {
public:
    /**
     * @brief Конструктор
     * @param driver Указатель на SPI драйвер
     */
    explicit SpiMemoryBase(ISpiDriver* driver);

    /**
     * @brief Виртуальный деструктор
     */
    virtual ~SpiMemoryBase() = default;

    /**
     * @brief Инициализация памяти
     * @return Статус операции
     */
    virtual MemoryStatus init() = 0;

    /**
     * @brief Записать один бит по адресу
     * @param address Адрес в памяти
     * @param bitPosition Позиция бита (0-7)
     * @param value Значение бита (true = 1, false = 0)
     * @return Статус операции
     */
    virtual MemoryStatus writeBit(uint32_t address, uint8_t bitPosition, bool value);

    /**
     * @brief Прочитать один бит по адресу
     * @param address Адрес в памяти
     * @param bitPosition Позиция бита (0-7)
     * @param value Указатель для сохранения значения бита
     * @return Статус операции
     */
    virtual MemoryStatus readBit(uint32_t address, uint8_t bitPosition, bool* value);

    /**
     * @brief Записать один байт по адресу
     * @param address Адрес в памяти
     * @param data Байт для записи
     * @return Статус операции
     */
    virtual MemoryStatus writeByte(uint32_t address, uint8_t data) = 0;

    /**
     * @brief Прочитать один байт по адресу
     * @param address Адрес в памяти
     * @param data Указатель для сохранения прочитанного байта
     * @return Статус операции
     */
    virtual MemoryStatus readByte(uint32_t address, uint8_t* data) = 0;

    /**
     * @brief Записать массив байт по адресу
     * @param address Начальный адрес в памяти
     * @param data Указатель на буфер с данными
     * @param length Количество байт для записи
     * @return Статус операции
     */
    virtual MemoryStatus writeData(uint32_t address, const uint8_t* data, size_t length) = 0;

    /**
     * @brief Прочитать массив байт по адресу
     * @param address Начальный адрес в памяти
     * @param data Указатель на буфер для сохранения данных
     * @param length Количество байт для чтения
     * @return Статус операции
     */
    virtual MemoryStatus readData(uint32_t address, uint8_t* data, size_t length) = 0;

    /**
     * @brief Получить размер памяти в байтах
     * @return Размер памяти
     */
    virtual uint32_t getCapacity() const = 0;

    /**
     * @brief Получить размер страницы записи
     * @return Размер страницы в байтах
     */
    virtual uint32_t getPageSize() const = 0;

    /**
     * @brief Проверить, занята ли память
     * @return true если память занята
     */
    virtual bool isBusy() = 0;

protected:
    ISpiDriver* m_driver;  ///< Указатель на SPI драйвер

    /**
     * @brief Ожидание завершения операции записи
     * @param timeoutMs Таймаут в миллисекундах
     * @return Статус операции
     */
    virtual MemoryStatus waitReady(uint32_t timeoutMs) = 0;

    /**
     * @brief Разрешить запись в память
     * @return Статус операции
     */
    virtual MemoryStatus writeEnable() = 0;

    /**
     * @brief Запретить запись в память
     * @return Статус операции
     */
    virtual MemoryStatus writeDisable() = 0;
};

#endif // SPI_MEMORY_BASE_H
