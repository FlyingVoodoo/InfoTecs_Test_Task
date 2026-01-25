/**
 * @file eeprom_25lc040a.cpp
 * @brief Реализация класса EEPROM 25LC040A
 */

#include "../include/eeprom_25lc040a.h"

using namespace Eeprom25LC040A_Const;

Eeprom25LC040A::Eeprom25LC040A(ISpiDriver* driver)
    : SpiMemoryBase(driver)
{
}

MemoryStatus Eeprom25LC040A::init()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    if (!m_driver->init()) {
        return MemoryStatus::ERROR_DRIVER;
    }

    // Убедимся, что память не занята
    return waitReady(WRITE_CYCLE_TIME_MS * 2);
}

MemoryStatus Eeprom25LC040A::writeByte(uint32_t address, uint8_t data)
{
    if (!isValidAddress(address)) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    // Ждём готовности
    MemoryStatus status = waitReady(WRITE_CYCLE_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Разрешаем запись
    status = writeEnable();
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Формируем команду с учётом старшего бита адреса
    uint8_t cmd = buildCommand(Command::WRITE, address);

    m_driver->csLow();
    m_driver->transferByte(cmd);
    m_driver->transferByte(static_cast<uint8_t>(address & 0xFF));
    m_driver->transferByte(data);
    m_driver->csHigh();

    // Ждём завершения записи
    return waitReady(WRITE_CYCLE_TIME_MS * 2);
}

MemoryStatus Eeprom25LC040A::readByte(uint32_t address, uint8_t* data)
{
    if (data == nullptr) {
        return MemoryStatus::ERROR_NULLPTR;
    }

    if (!isValidAddress(address)) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    // Ждём готовности
    MemoryStatus status = waitReady(WRITE_CYCLE_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Формируем команду с учётом старшего бита адреса
    uint8_t cmd = buildCommand(Command::READ, address);

    m_driver->csLow();
    m_driver->transferByte(cmd);
    m_driver->transferByte(static_cast<uint8_t>(address & 0xFF));
    *data = m_driver->transferByte(0xFF);
    m_driver->csHigh();

    return MemoryStatus::OK;
}

MemoryStatus Eeprom25LC040A::writeData(uint32_t address, const uint8_t* data, size_t length)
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
        MemoryStatus status = writePage(address + bytesWritten, 
                                        data + bytesWritten, 
                                        bytesToWrite);
        if (status != MemoryStatus::OK) {
            return status;
        }

        bytesWritten += bytesToWrite;
    }

    return MemoryStatus::OK;
}

MemoryStatus Eeprom25LC040A::readData(uint32_t address, uint8_t* data, size_t length)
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
    MemoryStatus status = waitReady(WRITE_CYCLE_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Формируем команду с учётом старшего бита адреса
    uint8_t cmd = buildCommand(Command::READ, address);

    m_driver->csLow();
    m_driver->transferByte(cmd);
    m_driver->transferByte(static_cast<uint8_t>(address & 0xFF));
    m_driver->receive(data, length);
    m_driver->csHigh();

    return MemoryStatus::OK;
}

uint32_t Eeprom25LC040A::getCapacity() const
{
    return MEMORY_SIZE;
}

uint32_t Eeprom25LC040A::getPageSize() const
{
    return PAGE_SIZE;
}

bool Eeprom25LC040A::isBusy()
{
    return (readStatusRegister() & static_cast<uint8_t>(StatusBit::WIP)) != 0;
}

uint8_t Eeprom25LC040A::readStatusRegister()
{
    if (m_driver == nullptr) {
        return 0xFF;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::RDSR));
    uint8_t status = m_driver->transferByte(0xFF);
    m_driver->csHigh();

    return status;
}

MemoryStatus Eeprom25LC040A::writeStatusRegister(uint8_t value)
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    MemoryStatus status = writeEnable();
    if (status != MemoryStatus::OK) {
        return status;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::WRSR));
    m_driver->transferByte(value);
    m_driver->csHigh();

    return waitReady(WRITE_CYCLE_TIME_MS * 2);
}

MemoryStatus Eeprom25LC040A::waitReady(uint32_t timeoutMs)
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

MemoryStatus Eeprom25LC040A::writeEnable()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::WREN));
    m_driver->csHigh();

    // Проверяем, что флаг WEL установлен
    uint8_t sr = readStatusRegister();
    if ((sr & static_cast<uint8_t>(StatusBit::WEL)) == 0) {
        return MemoryStatus::ERROR_WRITE_PROTECT;
    }

    return MemoryStatus::OK;
}

MemoryStatus Eeprom25LC040A::writeDisable()
{
    if (m_driver == nullptr) {
        return MemoryStatus::ERROR_DRIVER;
    }

    m_driver->csLow();
    m_driver->transferByte(static_cast<uint8_t>(Command::WRDI));
    m_driver->csHigh();

    return MemoryStatus::OK;
}

MemoryStatus Eeprom25LC040A::writePage(uint32_t address, const uint8_t* data, size_t length)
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
    MemoryStatus status = waitReady(WRITE_CYCLE_TIME_MS * 2);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Разрешаем запись
    status = writeEnable();
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Формируем команду с учётом старшего бита адреса
    uint8_t cmd = buildCommand(Command::WRITE, address);

    m_driver->csLow();
    m_driver->transferByte(cmd);
    m_driver->transferByte(static_cast<uint8_t>(address & 0xFF));
    m_driver->transmit(data, length);
    m_driver->csHigh();

    // Ждём завершения записи
    return waitReady(WRITE_CYCLE_TIME_MS * 2);
}

uint8_t Eeprom25LC040A::buildCommand(Command cmd, uint32_t address) const
{
    uint8_t command = static_cast<uint8_t>(cmd);
    
    // Для 25LC040A старший бит адреса (A8) встраивается в команду
    // Бит A8 помещается в бит 3 команды
    if (address & 0x100) {
        command |= 0x08;
    }
    
    return command;
}

bool Eeprom25LC040A::isValidAddress(uint32_t address) const
{
    return address < MEMORY_SIZE;
}
