#ifndef _PI4IOE_H_
    #define _PI4IOE_H_

    /* Device address for the A-variant. */
    #define PI4IO_I2C_ADDRESS (0x38)

    /* Command byte to select the proper register. */
    #define PI4IO_REG_INPUT_PORT (0x00)
    #define PI4IO_REG_OUTPUT_PORT (0x01)
    #define PI4IO_REG_POLARITY_INVERT (0x02)
    #define PI4IO_REG_CONFIGURATION (0x03)

    void pi4io_init(void);
    void pi4io_set_outputs(uint8_t value);
    void pi4io_set_configuration(uint8_t value);
    void pi4io_set_polarity(uint8_t value);
    void pi4io_set_io_direction(uint8_t pin, uint8_t direction);
    void pi4io_set_io_state(uint8_t pin, uint8_t value);
#endif // _PI4IOE_H_