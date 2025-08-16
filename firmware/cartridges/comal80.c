/*
 * Copyright (c) 2019-2021 Kim Jørgensen
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

/*
 * COMAL80 with ROM/RAM banking:
 *  Bit 0..2 = Bank (0..7)
 *  Bit 3    = 0: ROM, 1: RAM
 *  Bit 6    = 1: Cartridge off (CRT_PORT_NONE), 0: Cartridge on (16K)
 *  Other bits: no meaning
 */

FORCE_INLINE void comal80_write_handler(u32 control, u32 addr, u32 data)
{
    // Register is located at IO1 ($DE00–$DEFF)
    if (!(control & C64_IO1))
    {
        const u32 bank = (data & 0x07);
        const bool use_ram = (data & 0x08) != 0;

        // Set bank pointer: ROM via crt_banks[], RAM via CRT_RAM_BANK()
        if (use_ram)
        {
            crt_ptr = CRT_RAM_BANK(bank);
        }
        else
        {
            crt_ptr = crt_banks[bank];
        }

        // Cartridge on/off (Bit 6)
        if (data & 0x40)
        {
            C64_CRT_CONTROL(STATUS_LED_OFF | CRT_PORT_NONE);
        }
        else
        {
            C64_CRT_CONTROL(STATUS_LED_ON | CRT_PORT_16K);
        }
        return;
    }

    // Allow RAM writes in $8000–$BFFF,
    // but only if a RAM bank is currently mapped.
    if ( (addr >> 14) == 0x02 &&   // $8000–$BFFF
         (((u32)crt_ptr >> 15) == ((u32)CRT_RAM_BANK(0) >> 15)) )
    {
        crt_ptr[addr & 0x3fff] = (u8)data;
        return;
    }
}

static void comal80_init(void)
{
    // Cartridge active, enable 16K port
    C64_CRT_CONTROL(STATUS_LED_ON | CRT_PORT_16K);
}

// Read handled by the generic handler that uses crt_ptr
C64_BUS_HANDLER_READ(comal80, crt_read_handler)