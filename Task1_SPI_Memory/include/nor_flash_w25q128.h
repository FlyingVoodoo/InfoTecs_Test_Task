/**
 * @file nor_flash_w25q128.h
 * @brief Класс для работы с NOR Flash W25Q128 (16 MB) через SPI
 */

#ifndef NOR_FLASH_W25Q128_H
#define NOR_FLASH_W25Q128_H

#include "spi_memory_base.h"

/**
 * @brief Константы для NOR Flash W25Q128
 */
namespace NorFlashW25Q128_Const {
    /** @brief Размер памяти в байтах (16 MB) */
    constexpr uint32_t MEMORY_SIZE = 16UL * 1024UL * 1024UL;
    
    /** @brief Размер страницы в байтах */
    constexpr uint32_t PAGE_SIZE = 256;
    
    /** @brief Размер сектора в байтах (4 KB) */
    constexpr uint32_t SECTOR_SIZE = 4096;
    
    /** @brief Размер блока в байтах (64 KB) */
    constexpr uint32_t BLOCK_SIZE = 65536;
    
    /** @brief Количество секторов */
    constexpr uint32_t SECTOR_COUNT = MEMORY_SIZE / SECTOR_SIZE;
    
    /** @brief Количество блоков */
    constexpr uint32_t BLOCK_COUNT = MEMORY_SIZE / BLOCK_SIZE;
    
    /** @brief Максимальное время записи страницы в мс */
    constexpr uint32_t PAGE_PROGRAM_TIME_MS = 3;
    
    /** @brief Максимальное время стирания сектора в мс */
    constexpr uint32_t SECTOR_ERASE_TIME_MS = 400;
    
    /** @brief Максимальное время стирания блока в мс */
    constexpr uint32_t BLOCK_ERASE_TIME_MS = 2000;
    
    /** @brief Максимальное время полного стирания чипа в мс */
    constexpr uint32_t CHIP_ERASE_TIME_MS = 200000;
    
    /** @brief Маска адреса */
    constexpr uint32_t ADDRESS_MASK = 0x00FFFFFF;
    
    /**
     * @brief Коды команд SPI NOR Flash
     */
    enum class Command : uint8_t {
        // Команды чтения
        READ              = 0x03,  ///< Чтение данных
        FAST_READ         = 0x0B,  ///< Быстрое чтение
        
        // Команды идентификации
        READ_JEDEC_ID     = 0x9F,  ///< Чтение JEDEC ID
        READ_UNIQUE_ID    = 0x4B,  ///< Чтение уникального ID
        
        // Команды записи
        PAGE_PROGRAM      = 0x02,  ///< Запись страницы
        
        // Команды стирания
        SECTOR_ERASE      = 0x20,  ///< Стирание сектора (4 KB)
        BLOCK_ERASE_32K   = 0x52,  ///< Стирание блока (32 KB)
        BLOCK_ERASE_64K   = 0xD8,  ///< Стирание блока (64 KB)
        CHIP_ERASE        = 0xC7,  ///< Полное стирание чипа
        
        // Команды управления записью
        WRITE_ENABLE      = 0x06,  ///< Разрешить запись
        WRITE_DISABLE     = 0x04,  ///< Запретить запись
        
        // Команды регистров статуса
        READ_SR1          = 0x05,  ///< Чтение регистра статуса 1
        READ_SR2          = 0x35,  ///< Чтение регистра статуса 2
        READ_SR3          = 0x15,  ///< Чтение регистра статуса 3
        WRITE_SR1         = 0x01,  ///< Запись регистра статуса 1
        WRITE_SR2         = 0x31,  ///< Запись регистра статуса 2
        WRITE_SR3         = 0x11,  ///< Запись регистра статуса 3
        
        // Команды управления питанием
        POWER_DOWN        = 0xB9,  ///< Режим пониженного энергопотребления
        RELEASE_POWER_DOWN = 0xAB  ///< Выход из режима пониженного энергопотребления
    };
    
    /**
     * @brief Биты регистра статуса 1
     */
    enum class StatusReg1 : uint8_t {
        BUSY = 0x01,  ///< Busy (Write In Progress)
        WEL  = 0x02,  ///< Write Enable Latch
        BP0  = 0x04,  ///< Block Protect bit 0
        BP1  = 0x08,  ///< Block Protect bit 1
        BP2  = 0x10,  ///< Block Protect bit 2
        TB   = 0x20,  ///< Top/Bottom Protect
        SEC  = 0x40,  ///< Sector Protect
        SRP0 = 0x80   ///< Status Register Protect 0
    };
    
    /**
     * @brief Ожидаемые значения JEDEC ID для W25Q128
     */
    constexpr uint8_t MANUFACTURER_ID = 0xEF;  ///< Winbond
    constexpr uint8_t MEMORY_TYPE = 0x40;      ///< SPI
    constexpr uint8_t CAPACITY_ID = 0x18;      ///< 128 Mbit
}

/**
 * @brief Класс для работы с NOR Flash W25Q128
 * 
 * Реализует интерфейс SpiMemoryBase для работы с 128 Mbit SPI NOR Flash.
 * Особенности NOR Flash:
 * - Перед записью необходимо выполнить стирание
 * - Стирание возможно только секторами (4 KB), блоками (64 KB) или всего чипа
 * - Запись выполняется страницами (256 байт)
 * - В отличие от EEPROM, нельзя изменить бит с 0 на 1 без стирания
 */
class NorFlashW25Q128 : public SpiMemoryBase {
public:
    /**
     * @brief Конструктор
     * @param driver Указатель на SPI драйвер
     */
    explicit NorFlashW25Q128(ISpiDriver* driver);

    /**
     * @brief Деструктор
     */
    ~NorFlashW25Q128() override = default;

    /**
     * @brief Инициализация NOR Flash
     * @return Статус операции
     */
    MemoryStatus init() override;

    /**
     * @brief Записать один байт
     * @param address Адрес
     * @param data Байт для записи
     * @return Статус операции
     * @note Перед записью байта необходимо стереть сектор!
     */
    MemoryStatus writeByte(uint32_t address, uint8_t data) override;

    /**
     * @brief Прочитать один байт
     * @param address Адрес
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
     * @note Перед записью необходимо стереть соответствующие секторы!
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
     * @return 16 MB
     */
    uint32_t getCapacity() const override;

    /**
     * @brief Получить размер страницы
     * @return 256 байт
     */
    uint32_t getPageSize() const override;

    /**
     * @brief Проверить занятость памяти
     * @return true если операция в процессе
     */
    bool isBusy() override;

    // ========================
    // Специфичные методы для NOR Flash
    // ========================

    /**
     * @brief Стереть сектор (4 KB)
     * @param sectorNumber Номер сектора (0-4095)
     * @return Статус операции
     */
    MemoryStatus eraseSector(uint32_t sectorNumber);

    /**
     * @brief Стереть блок (64 KB)
     * @param blockNumber Номер блока (0-255)
     * @return Статус операции
     */
    MemoryStatus eraseBlock(uint32_t blockNumber);

    /**
     * @brief Стереть весь чип
     * @return Статус операции
     * @warning Операция занимает длительное время (до 200 секунд)
     */
    MemoryStatus eraseChip();

    /**
     * @brief Прочитать JEDEC ID
     * @param manufacturerId Указатель для ID производителя
     * @param memoryType Указатель для типа памяти
     * @param capacity Указатель для ёмкости
     * @return Статус операции
     */
    MemoryStatus readJedecId(uint8_t* manufacturerId, uint8_t* memoryType, uint8_t* capacity);

    /**
     * @brief Прочитать регистр статуса 1
     * @return Значение регистра
     */
    uint8_t readStatusRegister1();

    /**
     * @brief Прочитать регистр статуса 2
     * @return Значение регистра
     */
    uint8_t readStatusRegister2();

    /**
     * @brief Войти в режим пониженного энергопотребления
     * @return Статус операции
     */
    MemoryStatus powerDown();

    /**
     * @brief Выйти из режима пониженного энергопотребления
     * @return Статус операции
     */
    MemoryStatus releasePowerDown();

    /**
     * @brief Получить размер сектора
     * @return 4096 байт
     */
    uint32_t getSectorSize() const;

    /**
     * @brief Получить размер блока
     * @return 65536 байт
     */
    uint32_t getBlockSize() const;

protected:
    /**
     * @brief Ожидание готовности Flash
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
    MemoryStatus programPage(uint32_t address, const uint8_t* data, size_t length);

    /**
     * @brief Отправить 24-битный адрес
     * @param address Адрес
     */
    void sendAddress(uint32_t address);

    /**
     * @brief Проверить валидность адреса
     * @param address Адрес для проверки
     * @return true если адрес валиден
     */
    bool isValidAddress(uint32_t address) const;

    /**
     * @brief Проверить, что JEDEC ID соответствует W25Q128
     * @return true если ID корректен
     */
    bool verifyJedecId();
};

#endif // NOR_FLASH_W25Q128_H
