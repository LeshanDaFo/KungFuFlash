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

/* changes done by Claus Schlereth 2025/08/16
 * add RAM support to comal80
 * adjust the bank switching according the black Module (original Commodore)
 *
 * the additional RAM banks do not have any influence to the function of the module
*/ 

/*
 * COMAL80 with ROM/RAM banking:
 *  Bit 0..2 = Bank (0..7) ; RAM is linited to 2 banks a 16K
 *  Bit 3    = 0: ROM, 1: RAM
 *  Bit 6    = 1: Cartridge off (CRT_PORT_NONE), 0: Cartridge on (16K)
 *  Other bits: no meaning
 */

static bool comal80_is_ram = false;
static u32  comal80_bank   = 0;   // logical bank 0..7 (RAM: effektiv 0..1)

FORCE_INLINE bool comal80_read_handler(u32 control, u32 addr)
{
    if ((control & (C64_ROML|C64_ROMH)) != (C64_ROML|C64_ROMH))
    {
        if (comal80_is_ram)
        {
            // zwei 16KB-Fenster: (0,1) und (2,3)
            const u32 ram16 = (comal80_bank & 1u) ? 2u : 0u;   // 0→(0,1), 1→(2,3)
            const u32 off   = addr & 0x3fff;
            u8 *p = CRT_RAM_BANK(ram16 + ((off & 0x2000) ? 1u : 0u));
            C64_DATA_WRITE(p[off & 0x1fff]);
        }
        else
        {
            C64_DATA_WRITE(crt_ptr[addr & 0x3fff]);
        }
        return true;
    }
    return false;
}

FORCE_INLINE void comal80_write_handler(u32 control, u32 addr, u32 data)
{
    if (!(control & C64_IO1))
    {
        comal80_bank   = (data & 0x07);
        comal80_is_ram = (data & 0x08) != 0;

        if (!comal80_is_ram)
        {
            crt_ptr = crt_banks[comal80_bank];
        }
        else
        {
            const u32 ram16 = (comal80_bank & 1u) ? 2u : 0u; // Startseite der 16KB
            crt_ptr = CRT_RAM_BANK(ram16);                  // nur als „Convenience“
        }

        if (data & 0x40) C64_CRT_CONTROL(STATUS_LED_OFF|CRT_PORT_NONE);
        else             C64_CRT_CONTROL(STATUS_LED_ON |CRT_PORT_16K);
        return;
    }

    if (comal80_is_ram && (addr >> 14) == 0x02)   // $8000-$BFFF
    {
        const u32 off   = addr & 0x3fff;
        const u32 ram16 = (comal80_bank & 1u) ? 2u : 0u;
        u8 *p = CRT_RAM_BANK(ram16 + ((off & 0x2000) ? 1u : 0u));
        p[off & 0x1fff] = (u8)data;
        return;
    }
}

static void comal80_init(void)
{
    comal80_is_ram = false;
    comal80_bank   = 0;
    C64_CRT_CONTROL(STATUS_LED_ON|CRT_PORT_16K);
}

C64_BUS_HANDLER(comal80)