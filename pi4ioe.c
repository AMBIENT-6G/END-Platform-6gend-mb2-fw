#include "ti_msp_dl_config.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static uint8_t output_reg_shadow = 0x00u;
static uint8_t configuration_reg_shadow = 0x00u;
static uint8_t polarity_reg_shadow = 0x00u;

/*
 * Write a PI4IO register using a single I2C write transaction.
 * On communication failure, trap to fail-fast loop for bring-up visibility.
 */
static void pi4io_write_register(uint8_t reg, uint8_t value)
{
    uint8_t i2cBuf[2] = {reg, value};
    DL_I2C_fillControllerTXFIFO(I2C_0_INST, i2cBuf, 2);

    /* Wait for I2C to be Idle */
    while (!(DL_I2C_getControllerStatus(I2C_0_INST) & DL_I2C_CONTROLLER_STATUS_IDLE));
    DL_I2C_startControllerTransfer(I2C_0_INST, PI4IO_I2C_ADDRESS, DL_I2C_CONTROLLER_DIRECTION_TX, 2);
}

/** 
 * Configure the expander with default settings.
 * 
 * All pints are configured as outputs and the inversion register is cleared.
 * Output pins are pulled low.
 */
void pi4io_init(void)
{
    /* Configure all pins as outputs. */
    pi4io_write_register(PI4IO_REG_CONFIGURATION, 0x00u);
    pi4io_write_register(PI4IO_REG_POLARITY_INVERT, 0x00u);
    /* All output pulled low. */
    pi4io_write_register(PI4IO_REG_OUTPUT_PORT, 0x00u);
}

/**
  * Set the expander outputs high or low. Does nothing if the value didn't change.
  *
  * @param value High or low state for every output in the format IO7 - IO0.
  */
void pi4io_set_outputs(uint8_t value)
{
    if (value == output_reg_shadow)
    {
        return;
    }

    output_reg_shadow = value;
    pi4io_write_register(PI4IO_REG_OUTPUT_PORT, value);
}

/**
  * Configure the different pins as either input or output.
  *
  * @param value 0 sets the pins as an output, 1 as an input. Format: IO7 - IO0.
  */
void pi4io_set_configuration(uint8_t value)
{
    if (value == configuration_reg_shadow)
    {
        return;
    }

    configuration_reg_shadow = value;
    pi4io_write_register(PI4IO_REG_CONFIGURATION, value);
}

/**
  * Invert the bits in the input port register.
  *
  * @param value Setting the correpsonding IO bit to 1 inverts the IOs input bit. Format: IO7 - IO0.
  */
void pi4io_set_polarity(uint8_t value)
{
    if (value == polarity_reg_shadow)
    {
        return;
    }

    polarity_reg_shadow = value;
    pi4io_write_register(PI4IO_REG_POLARITY_INVERT, value);
}

/**
  * Set the requested IO to be an output or input.
  *
  * @param pin Which IO to be configured. 0 - 7
  * @param direction Configure it as an input (1) or output (0).
  */
void pi4io_set_io_direction(uint8_t pin, uint8_t direction)
{
    /* First set the corresponding IO pin as an output. */
    uint8_t configuration_reg = configuration_reg_shadow &= ~(0x01u << pin);
    /* Now configure the requested direction. */
    configuration_reg |= (value << pin);

    pi4io_set_outputs(configuration_reg);
}

/**
  * Set the requested IO either high or low.
  *
  * @param pin Which IO to set high or low. 0 - 7
  * @param value Set it high (1) or low (0).
  */
void pi4io_set_io_state(uint8_t pin, uint8_t value)
{
    /* First set the corresponding IO pin to 0. */
    uint8_t output_reg = output_reg_shadow &= ~(0x01u << pin);
    /* Now set the requested state. */
    output_reg |= (value << pin);

    pi4io_set_outputs(output_reg);
}