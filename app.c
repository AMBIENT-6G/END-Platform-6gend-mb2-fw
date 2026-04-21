#include "ti_msp_dl_config.h"
#include "app.h"
#include "lora.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static const uint8_t g_payload[] = "MSPM0 backscatter LoRa demo";

/* Emit one complete packet then return output network to idle state. */
static void backscatter_transmit_packet(const uint8_t *payload, size_t payload_length)
{
    backscatter_preamble();
    backscatter_lora_packet(payload, payload_length);
}

/* Initialize I2C bus and expander before entering transmit loop. */
static void backscatter_init(void)
{
    pi4io_init();
    pi4io_set_outputs(g_impedance_table[0]);
}

int main(void)
{
    /* Initialize clocks, power, and any SysConfig-generated peripherals. */
    SYSCFG_DL_init();

    backscatter_init();

    while (1)
    {
        /* Repeated transmit pattern for continuous lab testing. */
        backscatter_transmit_packet(g_payload, sizeof(g_payload) - 1u);
        delay_cycles(LORA_PACKET_REPEAT_DELAY_CYCLES);
    }
}
