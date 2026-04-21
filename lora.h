#ifndef _LORA_H_
    #define _LORA_H_

    #define LORA_SPREADING_FACTOR (7u)
    #define LORA_BANDWIDTH_HZ (125000u)
    #define LORA_PREAMBLE_SYMBOLS (8u)
    #define LORA_SYNC_WORD (0x34u)
    #define LORA_MICROSTEPS_PER_SYMBOL (8u)

    /*
    * 32-bit phase accumulator configuration.
    *
    * - Symbol values are SF bits wide.
    * - They are mapped to 32-bit phase space by shifting left with:
    *     LORA_SYMBOL_PHASE_SHIFT = 32 - SF.
    * - Impedance state selection uses the top LORA_IMPEDANCE_STATE_BITS bits.
    */
    #define LORA_PHASE_ACCUMULATOR_BITS (32u)
    #define LORA_IMPEDANCE_STATE_BITS (3u)
    #define LORA_SYMBOL_PHASE_SHIFT \
        (LORA_PHASE_ACCUMULATOR_BITS - LORA_SPREADING_FACTOR)
    #define LORA_PHASE_INDEX_SHIFT \
        (LORA_PHASE_ACCUMULATOR_BITS - LORA_IMPEDANCE_STATE_BITS)
    #define LORA_PHASE_STEP ((uint32_t)(1u << LORA_PHASE_INDEX_SHIFT))

    /*
    * Hardware-specific truth table.
    * Replace these 6-bit values with the exact PI4IO -> ADG904 wiring map
    * for your impedance states.
    */
    static const uint8_t g_impedance_table[8] = {
        0x00u,
        0x01u,
        0x03u,
        0x02u,
        0x06u,
        0x07u,
        0x05u,
        0x04u,
    };

    uint16_t lora_crc16_ccitt(const uint8_t *data, size_t length);
    size_t translate_lora_symbols(const uint8_t *bytes,
                                    size_t length,
                                    uint8_t *symbols,
                                    size_t max_symbols);
    void backscatter_preamble(void);
    void backscatter_symbol_chirp(uint8_t symbol, bool down_chirp);
    void backscatter_lora_packet(const uint8_t *payload, size_t payload_length);
#endif // _LORA_H_