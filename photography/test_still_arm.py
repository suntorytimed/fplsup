"""Run the built HDR score object in isolation. Pass path to still.o."""
import math
import struct
import sys
from elftools.elf.elffile import ELFFile
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_LR, UC_ARM_REG_SP,
    UC_ARM_REG_PC, UC_ARM_REG_C1_C0_2, UC_ARM_REG_FPEXC, UC_CPU_ARM_CORTEX_A7)

with open(sys.argv[1], 'rb') as f:
    elf = ELFFile(f)
    assert not elf.get_section_by_name('.rel.text')
    code = elf.get_section_by_name('.text').data()
    entry = elf.get_section_by_name('.symtab').get_symbol_by_name('fpl_still_score')[0]['st_value']
u = Uc(UC_ARCH_ARM, UC_MODE_ARM)
u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A7)
u.mem_map(0x10000, 0x800000)
u.mem_write(0x10000, code)
for reg, value in [(UC_ARM_REG_C1_C0_2, 0xf00000), (UC_ARM_REG_FPEXC, 1<<30),
                   (UC_ARM_REG_R0, 0x20000), (UC_ARM_REG_LR, 0x1f000), (UC_ARM_REG_SP, 0x1e000)]:
    u.reg_write(reg, value)
for y in range(32):
    u.mem_write(0x20000+2*((776+y)*2384+1176), struct.pack('<32H', *([1000,1100]*16)))
u.emu_start(0x10000+entry, 0x1f000, count=100000)
assert u.reg_read(UC_ARM_REG_PC) == 0x1f000
assert u.reg_read(UC_ARM_REG_R0) == round(4096*math.sqrt(5000)/1050)
print('PASS: Cortex-A7 still.o')
