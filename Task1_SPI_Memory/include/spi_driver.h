/**
 * @file spi_driver.h
 * @brief Абстрактный интерфейс SPI драйвера
 */

#ifndef SPI_DRIVER_H
#define SPI_DRIVER_H

#include <stdint.h>
#include <stddef.h>

/**
 * @brief Абстрактный класс SPI драйвера
 * 
 * Предоставляет интерфейс для bit-banging управления линиями SPI.
 * Конкретная реализация должна быть предоставлена для целевой платформы.
 */
class ISpiDriver {
public:
    /**
     * @brief Виртуальный деструктор
     */
    virtual ~ISpiDriver() = default;

    /**
     * @brief Инициализация SPI интерфейса
     * @return true в случае успеха, false при ошибке
     */
    virtual bool init() = 0;

    /**
     * @brief Деинициализация SPI интерфейса
     */
    virtual void deinit() = 0;

    /**
     * @brief Установить линию Chip Select в активное состояние (LOW)
     */
    virtual void csLow() = 0;

    /**
     * @brief Установить линию Chip Select в неактивное состояние (HIGH)
     */
    virtual void csHigh() = 0;

    /**
     * @brief Передать и принять один байт по SPI
     * @param txByte Байт для передачи
     * @return Принятый байт
     */
    virtual uint8_t transferByte(uint8_t txByte) = 0;

    /**
     * @brief Передать массив байт по SPI
     * @param txData Указатель на буфер передачи
     * @param length Количество байт для передачи
     */
    virtual void transmit(const uint8_t* txData, size_t length) = 0;

    /**
     * @brief Принять массив байт по SPI
     * @param rxData Указатель на буфер приёма
     * @param length Количество байт для приёма
     */
    virtual void receive(uint8_t* rxData, size_t length) = 0;

    /**
     * @brief Одновременная передача и приём данных
     * @param txData Указатель на буфер передачи
     * @param rxData Указатель на буфер приёма
     * @param length Количество байт
     */
    virtual void transferData(const uint8_t* txData, uint8_t* rxData, size_t length) = 0;
};

#endif // SPI_DRIVER_H
