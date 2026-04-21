# MSPM0 Backscatter LoRa Demo

This firmware targets the MSPM0C1104 and demonstrates LoRa-style backscatter transmission by driving an 8-state impedance network through a PI4IOE I2C GPIO expander.

The packet pipeline is implemented across these files:
- `app.c`: startup and continuous transmit loop
- `lora.c`: packet framing, CRC, byte-to-symbol translation, and symbol kick-off
- `interrupts.c`: timer ISR that advances chirp phase and updates impedance state
- `pi4ioe.c`: PI4IO register writes and output/configuration helper functions

## Runtime Flow

1. `main()` calls `SYSCFG_DL_init()`.
2. `backscatter_init()` configures PI4IO and applies idle output state.
3. Main loop repeatedly transmits one packet:
	- `backscatter_preamble()` sends upchirp preamble and two downchirps.
	- `backscatter_lora_packet()` builds frame bytes and emits payload symbols.
4. `delay_cycles(LORA_PACKET_REPEAT_DELAY_CYCLES)` sets the packet repeat interval.

Default payload:
- `"MSPM0 backscatter LoRa demo"`

## LoRa Framing in `lora.c`

Frame format emitted by `backscatter_lora_packet()`:
- `[length][payload bytes...][crc_hi][crc_lo]`

Details:
- CRC: `lora_crc16_ccitt()` with CCITT-FALSE settings (`init=0xFFFF`, polynomial `0x1021`)
- Symbol packing: `translate_lora_symbols()` packs bytes into 7-bit symbols (MSB-first)
- Final partial symbol is padded (left-aligned) when needed

## Chirp Generation Model

Symbol transmission is timer-driven:
- `backscatter_symbol_chirp()` stores symbol/direction in globals and starts `SYMBOL_TIMER_INST`
- `TIMA0_IRQHandler()` performs one chirp microstep per timer zero event

In the ISR (`interrupts.c`):
- A 32-bit phase accumulator is seeded from symbol value
- Phase increments for upchirp and decrements for downchirp
- Top 3 phase bits select one of 8 impedance states
- Selected state maps through `g_impedance_table[8]`
- After `LORA_MICROSTEPS_PER_SYMBOL`, timer stops and output returns to idle state

## Configuration Macros (`lora.h` / `app.h`)

Current build-time settings:
- `LORA_SPREADING_FACTOR`: `7`
- `LORA_BANDWIDTH_HZ`: `125000`
- `LORA_PREAMBLE_SYMBOLS`: `8`
- `LORA_SYNC_WORD`: `0x34`
- `LORA_MICROSTEPS_PER_SYMBOL`: `8`
- `LORA_PACKET_REPEAT_DELAY_CYCLES`: `(CPUCLK_FREQ * 2u)`

Phase-domain macros:
- `LORA_PHASE_ACCUMULATOR_BITS = 32`
- `LORA_IMPEDANCE_STATE_BITS = 3`
- `LORA_SYMBOL_PHASE_SHIFT = 32 - SF`
- `LORA_PHASE_INDEX_SHIFT = 32 - 3`
- `LORA_PHASE_STEP = 1 << LORA_PHASE_INDEX_SHIFT`

## PI4IO Control (`pi4ioe.c` / `pi4ioe.h`)

I2C target:
- Device address: `0x38` (`PI4IO_I2C_ADDRESS`)

Register map used:
- `0x00`: input port
- `0x01`: output port
- `0x02`: polarity invert
- `0x03`: configuration

Initialization behavior (`pi4io_init()`):
- All pins configured as outputs
- Polarity inversion cleared
- Outputs driven low

Output updates:
- `pi4io_set_outputs()` uses a shadow register and only writes on change

## Hardware/Peripheral Mapping

From SysConfig-generated definitions:
- Symbol timer instance: `TIMA0` (`SYMBOL_TIMER_INST`)
- I2C instance: `I2C0` (`I2C_0_INST`)
- I2C SDA: `GPIOA.0`
- I2C SCL: `GPIOA.1`

Impedance lookup table (`g_impedance_table` in `lora.h`):
- `{0x00, 0x01, 0x03, 0x02, 0x06, 0x07, 0x05, 0x04}`

Update this table to match your board-specific PI4IO-to-RF-switch wiring.

## Build and Flash

1. Open project in CCS / CCS Theia.
2. Ensure TI MSPM0 SDK and SysConfig versions match project expectations.
3. Build `Debug` configuration.
4. Flash to MSPM0C1104 target.

## Bring-Up Checklist

1. Verify SDA/SCL electrical levels and pull-ups.
2. Confirm PI4IO acknowledges at `0x38`.
3. Confirm PI4IO output register changes during chirp emission.
4. Verify impedance control pins follow expected state sequence.
5. Check packet cadence and timer-driven chirp stepping on a scope/logic analyzer.
