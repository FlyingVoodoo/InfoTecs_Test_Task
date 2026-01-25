/**
 * @file spi_memory_base.cpp
 * @brief Реализация базового класса SpiMemoryBase
 */

#include "../include/spi_memory_base.h"

SpiMemoryBase::SpiMemoryBase(ISpiDriver* driver)
    : m_driver(driver)
{
}

MemoryStatus SpiMemoryBase::writeBit(uint32_t address, uint8_t bitPosition, bool value)
{
    if (bitPosition > 7) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    // Читаем текущее значение байта
    uint8_t currentByte = 0;
    MemoryStatus status = readByte(address, &currentByte);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Модифицируем нужный бит
    if (value) {
        currentByte |= (1U << bitPosition);
    } else {
        currentByte &= ~(1U << bitPosition);
    }

    // Записываем изменённый байт
    return writeByte(address, currentByte);
}

MemoryStatus SpiMemoryBase::readBit(uint32_t address, uint8_t bitPosition, bool* value)
{
    if (value == nullptr) {
        return MemoryStatus::ERROR_NULLPTR;
    }

    if (bitPosition > 7) {
        return MemoryStatus::ERROR_INVALID_ADDR;
    }

    // Читаем байт
    uint8_t currentByte = 0;
    MemoryStatus status = readByte(address, &currentByte);
    if (status != MemoryStatus::OK) {
        return status;
    }

    // Извлекаем нужный бит
    *value = (currentByte & (1U << bitPosition)) != 0;
    return MemoryStatus::OK;
}
