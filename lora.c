#include "ti_msp_dl_config.h"
#include "lora.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

uint8_t current_lora_symbol = 0;
bool downchirp = false;

/* CCITT-FALSE CRC used here as a lightweight frame integrity check. */
uint16_t lora_crc16_ccitt(const uint8_t *data, size_t length)
{
    uint16_t crc = 0xFFFFu;

    for (size_t index = 0u; index < length; ++index)
    {
        crc ^= (uint16_t)data[index] << 8u;
        for (uint32_t bit = 0u; bit < 8u; ++bit)
        {
            if ((crc & 0x8000u) != 0u)
            {
                crc = (uint16_t)((crc << 1u) ^ 0x1021u);
            }
            else
            {
                crc <<= 1u;
            }
        }
    }

    return crc;
}

/**
  * Translate a LoRa packet consisting of bytes to LoRa smbols.
  *
  * How many bits are packed into a symbol depends on the spreading factor.
  * In total there are 2^SF symbols translating to SF bits per symbol.
  * The symbols are outputted MSB first. Padding is used for the final incomplete symbol.
  *
  * @param bytes The byte of the LoRa packet to translate to symbols.
  * @param length Length of the LoRa packet.
  * @param symbols Buffer in which to store the symbol translation.
  * @param max_symbols 
  */
size_t translate_lora_symbols(const uint8_t *bytes,
                                size_t length,
                                uint8_t *symbols,
                                size_t max_symbols)
{
    uint16_t bit_buffer = 0u;
    uint8_t bit_count = 0u;
    size_t output_count = 0u;

    for (size_t index = 0u; index < length; ++index)
    {
        bit_buffer = (uint16_t)((bit_buffer << 8u) | bytes[index]);
        bit_count = (uint8_t)(bit_count + 8u);

        /* Drain as many full 7-bit symbols as possible from the bit buffer. */
        while (bit_count >= 7u)
        {
            bit_count = (uint8_t)(bit_count - 7u);

            if (output_count >= max_symbols)
            {
                return output_count;
            }

            symbols[output_count++] = (uint8_t)((bit_buffer >> bit_count) & 0x7Fu);
            bit_buffer &= (uint16_t)((1u << bit_count) - 1u);
        }
    }

    /* Flush remaining bits, left-aligned into one last symbol. */
    if (bit_count != 0u && output_count < max_symbols)
    {
        symbols[output_count++] = (uint8_t)((bit_buffer << (7u - bit_count)) & 0x7Fu);
    }

    return output_count;
}

/**
  * Emits a single chirp symbol using a timer based approach with interrupts.
  * 
  * See `TIMA0_IRQHandler` for more details.
  *
  * @param symbol Which of the 2^SF symbols to transmit.
  * @param down_chirp Set to true to transmit a down chirp symbol.
  */
void backscatter_symbol_chirp(uint8_t symbol, bool down_chirp)
{
    /* Set the global variables so that the interrupt handler can use them. */
    current_lora_symbol = symbol;
    downchirp = down_chirp;

    /* Reset the counter and start the timer to let the magic begin. */
    DL_TimerA_setTimerCount(SYMBOL_TIMER_INST, DL_TimerA_getLoadValue(SYMBOL_TIMER_INST));
    DL_TimerA_startCounter(SYMBOL_TIMER_INST);
}

/**
  * Transmit a series of up-chirps followd by two down-chirps as preamble.
  */
void backscatter_preamble(void)
{
    /* Transmit a train of up-chirps with symbol value 0.*/
    for (uint32_t symbol = 0u; symbol < LORA_PREAMBLE_SYMBOLS; ++symbol)
    {
        backscatter_symbol_chirp(0u, false);
    }

    /* Transmit two down-chirps based on the sync word. */
    backscatter_symbol_chirp(LORA_SYNC_WORD, true);
    backscatter_symbol_chirp((uint8_t)(LORA_SYNC_WORD ^ 0x7Fu), true);
}

/* Build frame bytes, convert to 7-bit symbols, and emit chirps. */
/**
  * Backscatter a full LoRa packet based on the given payload.
  * 
  * The payload is packed with a length byte and a 2-byte CRC before transmission.
  * 
  * @param payload The complete payload to backscatter to the gateway.
  * @param payload_length Length of the payload.
  */
void backscatter_lora_packet(const uint8_t *payload, size_t payload_length)
{
    /* Holds all the bytes transmitted with this packet. Including CRC and length byte. */
    uint8_t packet_bytes[64u];
    uint8_t symbols[80u];
    size_t frame_length = 0u;
    size_t symbol_count = 0u;
    uint16_t crc;

    if (payload_length + 3u > sizeof(packet_bytes))
    {
        /* Frame format: [len][payload...][crc_hi][crc_lo]. */
        return;
    }

    /* The first byte of the packet is the length of the payload. */
    packet_bytes[frame_length++] = (uint8_t)payload_length;

    /* Now add the payload to the packet. */
    for (size_t index = 0u; index < payload_length; ++index)
    {
        packet_bytes[frame_length++] = payload[index];
    }

    /* Add the two CRC bytes at the back. */
    crc = lora_crc16_ccitt(payload, payload_length);
    packet_bytes[frame_length++] = (uint8_t)(crc >> 8u);
    packet_bytes[frame_length++] = (uint8_t)(crc & 0xFFu);

    /* Now convert the bytes in the packet to LoRa symbols. Every symbol is one of the 2^SF values. */
    symbol_count = translate_lora_symbols(packet_bytes, frame_length, symbols, sizeof(symbols));

    /* Now transmit all the symbols. */
    for (size_t index = 0u; index < symbol_count; ++index)
    {
        backscatter_symbol_chirp(symbols[index], false);
    }
}