/**
 * @file nor_flash_w25q128.cpp
 * @brief Реализация класса NOR Flash W25Q128
 */

#include "../include/nor_flash_w25q128.h"

using namespace NorFlashW25Q128_Const;

NorFlashW25Q128::NorFlashW25Q128(ISpiDriver* driver)
    : SpiMemoryBase(driver)
{
}

MemoryStatus NorFlashW25Q128::init()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    if (!m_driver->init()) {
        return MemoryStatus::ERROR_DRIVER;
    }

    // Выходим из режима пониженного энергопотребления, если был активен
    releasePowerDown();

    // Проверяем JEDEC ID
    if (!verifyJedecId()) {
        return MemoryStatus::ERROR_DRIVER;
    }

    // Убедимся, что память не занята
    return waitReady(PAGE_PROGRAM_TIME_MS * 2);
}

MemoryStatus NorFlashW25Q128::writeByte(uint32_t address, uint8_t data)
{
    return writeData(address, &data, 1);
}

MemoryStatus NorFlashW25Q128::readByte(uint32_t address, uint8_t* data)
{
    return readData(address, data, 1);
}

MemoryStatus NorFlashW25Q128::writeData(uint32_t address, const uint8_t* data, size_t length)
{
    if (data == nullptr) {
        return MemoryStatus::ERROR_NULLPTR;
    }

    if (length == 0) {
        return MemoryStatus::OK;
    }

    if (!isValidAddress(address) || !isValidAddress(address + length - 1)) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    size_t bytesWritten = 0;
    
    while (bytesWritten < length) {
        // Вычисляем смещение внутри страницы
        uint32_t pageOffset = (address + bytesWritten) % PAGE_SIZE;
        
        // Вычисляем сколько байт можно записать до конца страницы
        size_t bytesToPageEnd = PAGE_SIZE - pageOffset;
        
        // Определяем количество байт для записи в этой итерации
        size_t bytesToWrite = length - bytesWritten;
        if (bytesToWrite > bytesToPageEnd) {
            bytesToWrite = bytesToPageEnd;
        }

        // Записываем страницу (или её часть)
        MemoryStatus status = programPage(address + bytesWritten, 
                                          data + bytesWritten, 
                                          bytesToWrite);
        if (status != MemoryStatus::OK) {
            return status;
        }

        bytesWritten += bytesToWrite;
    }

    return MemoryStatus::OK;
}

MemoryStatus NorFlashW25Q128::readData(uint32_t address, uint8_t* data, size_t length)
{
    if (data == nullptr) {
        return MemoryStatus::ERROR_NULLPTR;
    }

    if (length == 0) {
        return MemoryStatus::OK;
    }

    if (!isValidAddress(address) || !isValidAddress(address + length - 1)) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    // Ждём готовности
    MemoryStatus status = waitReady(PAGE_PROGRAM_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::READ));
    sendAddress(address);
    m_driver->receive(data, length);
    m_driver->csHigh();

    return MemoryStatus::OK;
}

uint32_t NorFlashW25Q128::getCapacity() const
{
    return MEMORY_SIZE;
}

uint32_t NorFlashW25Q128::getPageSize() const
{
    return PAGE_SIZE;
}

bool NorFlashW25Q128::isBusy()
{
    return (readStatusRegister1() & static_cast<uint8_t>(StatusReg1::BUSY)) != 0;
}

MemoryStatus NorFlashW25Q128::eraseSector(uint32_t sectorNumber)
{
    if (sectorNumber >= SECTOR_COUNT) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    uint32_t address = sectorNumber * SECTOR_SIZE;

    // Ждём готовности
    MemoryStatus status = waitReady(PAGE_PROGRAM_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Разрешаем запись
    status = writeEnable();
    if (status != MemoryStatus::OK) {
        return status;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::SECTOR_ERASE));
    sendAddress(address);
    m_driver->csHigh();

    // Ждём завершения стирания
    return waitReady(SECTOR_ERASE_TIME_MS);
}

MemoryStatus NorFlashW25Q128::eraseBlock(uint32_t blockNumber)
{
    if (blockNumber >= BLOCK_COUNT) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    uint32_t address = blockNumber * BLOCK_SIZE;

    // Ждём готовности
    MemoryStatus status = waitReady(PAGE_PROGRAM_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Разрешаем запись
    status = writeEnable();
    if (status != MemoryStatus::OK) {
        return status;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::BLOCK_ERASE_64K));
    sendAddress(address);
    m_driver->csHigh();

    // Ждём завершения стирания
    return waitReady(BLOCK_ERASE_TIME_MS);
}

MemoryStatus NorFlashW25Q128::eraseChip()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    // Ждём готовности
    MemoryStatus status = waitReady(PAGE_PROGRAM_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Разрешаем запись
    status = writeEnable();
    if (status != MemoryStatus::OK) {
        return status;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::CHIP_ERASE));
    m_driver->csHigh();

    // Ждём завершения стирания
    return waitReady(CHIP_ERASE_TIME_MS);
}

MemoryStatus NorFlashW25Q128::readJedecId(uint8_t* manufacturerId, 
                                           uint8_t* memoryType, 
                                           uint8_t* capacity)
{
    if (manufacturerId == nullptr || memoryType == nullptr || capacity == nullptr) {
        return MemoryStatus::ERROR_NULLPTR;
    }

    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::READ_JEDEC_ID));
    *manufacturerId = m_driver->transferByte(0xFF);
    *memoryType = m_driver->transferByte(0xFF);
    *capacity = m_driver->transferByte(0xFF);
    m_driver->csHigh();

    return MemoryStatus::OK;
}

uint8_t NorFlashW25Q128::readStatusRegister1()
{
    if (m_driver == nullptr) {
        return 0xFF;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::READ_SR1));
    uint8_t status = m_driver->transferByte(0xFF);
    m_driver->csHigh();

    return status;
}

uint8_t NorFlashW25Q128::readStatusRegister2()
{
    if (m_driver == nullptr) {
        return 0xFF;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::READ_SR2));
    uint8_t status = m_driver->transferByte(0xFF);
    m_driver->csHigh();

    return status;
}

MemoryStatus NorFlashW25Q128::powerDown()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::POWER_DOWN));
    m_driver->csHigh();

    return MemoryStatus::OK;
}

MemoryStatus NorFlashW25Q128::releasePowerDown()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::RELEASE_POWER_DOWN));
    m_driver->csHigh();

    // Небольшая задержка после выхода из режима сна
    // В реальной реализации здесь должна быть аппаратная задержка
    return MemoryStatus::OK;
}

uint32_t NorFlashW25Q128::getSectorSize() const
{
    return SECTOR_SIZE;
}

uint32_t NorFlashW25Q128::getBlockSize() const
{
    return BLOCK_SIZE;
}

MemoryStatus NorFlashW25Q128::waitReady(uint32_t timeoutMs)
{
    // Примечание: в реальной реализации здесь должен быть таймер
    // Для демонстрации используется простой счётчик
    (void)timeoutMs;
    
    uint32_t attempts = timeoutMs * 1000; // Примерное количество попыток
    
    while (attempts > 0) {
        if (!isBusy()) {
            return MemoryStatus::OK;
        }
        --attempts;
    }

    return MemoryStatus::ERROR_TIMEOUT;
}

MemoryStatus NorFlashW25Q128::writeEnable()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::WRITE_ENABLE));
    m_driver->csHigh();

    // Проверяем, что флаг WEL установлен
    uint8_t sr = readStatusRegister1();
    if ((sr & static_cast<uint8_t>(StatusReg1::WEL)) == 0) {
        return MemoryStatus::ERROR_WRITE_PROTECT;
    }

    return MemoryStatus::OK;
}

MemoryStatus NorFlashW25Q128::writeDisable()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::WRITE_DISABLE));
    m_driver->csHigh();

    return MemoryStatus::OK;
}

MemoryStatus NorFlashW25Q128::programPage(uint32_t address, const uint8_t* data, size_t length)
{
    if (data == nullptr) {
        return MemoryStatus::ERROR_NULLPTR;
    }

    if (length == 0 || length > PAGE_SIZE) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    // Ждём готовности
    MemoryStatus status = waitReady(PAGE_PROGRAM_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Разрешаем запись
    status = writeEnable();
    if (status != MemoryStatus::OK) {
        return status;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::PAGE_PROGRAM));
    sendAddress(address);
    m_driver->transmit(data, length);
    m_driver->csHigh();

    // Ждём завершения записи
    return waitReady(PAGE_PROGRAM_TIME_MS * 2);
}

void NorFlashW25Q128::sendAddress(uint32_t address)
{
    // 24-битный адрес: старший байт первым
    m_driver->transferByte(static_cast<uint8_t>((address >> 16) & 0xFF));
    m_driver->transferByte(static_cast<uint8_t>((address >> 8) & 0xFF));
    m_driver->transferByte(static_cast<uint8_t>(address & 0xFF));
}

bool NorFlashW25Q128::isValidAddress(uint32_t address) const
{
    return address < MEMORY_SIZE;
}

bool NorFlashW25Q128::verifyJedecId()
{
    uint8_t manufacturerId = 0;
    uint8_t memoryType = 0;
    uint8_t capacity = 0;

    if (readJedecId(&manufacturerId, &memoryType, &capacity) != MemoryStatus::OK) {
        return false;
    }

    return (manufacturerId == MANUFACTURER_ID) &&
           (memoryType == MEMORY_TYPE) &&
           (capacity == CAPACITY_ID);
}
