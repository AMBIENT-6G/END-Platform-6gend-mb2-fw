#include "ti_msp_dl_config.h"
#include "pi4ioe.h"
#include "lora.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

extern uint8_t current_lora_symbol;
extern bool downchirp;

/*
 * Emit one symbol as an upchirp/downchirp over coarse phase slices using a
 * 32-bit phase accumulator.
 *
 * Implementation model:
 * - Full turn phase domain is [0, 2^32[.
 * - For SF=N, symbol s in [0, 2^N[ is mapped to phase start:
 *     phase0 = s << (32 - N)
 * - On each microstep, the phase is advanced (upchirp) or decremented
 *   (downchirp) by LORA_PHASE_STEP.
 * - The top 3 phase bits select one of 8 impedance states:
 *     state = (phase >> (32 - 3)) & 0x7
 *
 * This keeps symbol mapping and chirp stepping explicit in a standard NCO-like
 * representation while still driving a discrete 8-state impedance network.
 */
void TIMA0_IRQHandler(void)
{
    static uint8_t lora_step = 0;
    static uint32_t phase = 0;
    
    /* The timer counted to zero and will be reloaded. */
    if (DL_TimerA_getEnabledInterruptStatus(SYMBOL_TIMER_INST, DL_TIMER_INTERRUPT_ZERO_EVENT))
    {
        if (lora_step == 0)
        {
            /* Symbol value seeds initial phase offset within the chirp ramp. */
            phase = ((uint32_t)current_lora_symbol << LORA_SYMBOL_PHASE_SHIFT);
        }

        /* Top 3 phase bits choose one of 8 impedance states. */
        uint8_t state_index = (uint8_t)((phase >> LORA_PHASE_INDEX_SHIFT) & 0x07u);
        pi4io_set_outputs(g_impedance_table[state_index]);

        if (downchirp)
        {
            phase -= LORA_PHASE_STEP;
        }
        else
        {
            phase += LORA_PHASE_STEP;
        }

        /* The symbol has been transmitted. Stop the timer. */
        if (lora_step++ >= LORA_MICROSTEPS_PER_SYMBOL)
        {
            lora_step = 0;
            DL_TimerA_stopCounter(SYMBOL_TIMER_INST);
            pi4io_set_outputs(g_impedance_table[0]);
        }

        DL_TimerA_clearInterruptStatus(SYMBOL_TIMER_INST, DL_TIMER_INTERRUPT_ZERO_EVENT);
    }
}