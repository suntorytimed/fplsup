"""Run freestanding focus functions with the two fpLSup ARM build profiles."""
import math
from pathlib import Path
import struct
import subprocess
import tempfile

from elftools.elf.elffile import ELFFile
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM
from unicorn.arm_const import (UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2,
    UC_ARM_REG_R3, UC_ARM_REG_LR, UC_ARM_REG_SP, UC_ARM_REG_PC,
    UC_ARM_REG_C1_C0_2, UC_ARM_REG_FPEXC, UC_CPU_ARM_CORTEX_A7, UC_CPU_ARM_CORTEX_A9)

BASE, END, DATA, SP = 0x10000, 0x1fff0, 0x20000, 0x3f000


def run(obj, cpu):
    arm = Uc(UC_ARCH_ARM, UC_MODE_ARM)
    arm.ctl_set_cpu_model(cpu)
    arm.mem_map(BASE, 0x30000)
    with obj.open('rb') as stream:
        elf = ELFFile(stream)
        assert not elf.get_section_by_name('.rel.text')
        arm.mem_write(BASE, elf.get_section_by_name('.text').data())
        symbols = elf.get_section_by_name('.symtab')
        entries = {name: BASE + symbols.get_symbol_by_name(name)[0]['st_value']
                   for name in ('focus_step', 'focus_score')}
    arm.reg_write(UC_ARM_REG_C1_C0_2, 0xf00000)
    arm.reg_write(UC_ARM_REG_FPEXC, 1 << 30)

    def call(name, args, stack):
        regs = [UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_R3]
        for reg, value in zip(regs, args):
            arm.reg_write(reg, value)
        arm.reg_write(UC_ARM_REG_LR, END)
        arm.reg_write(UC_ARM_REG_SP, SP)
        arm.mem_write(SP, stack)
        arm.emu_start(entries[name], END, count=100000)
        assert arm.reg_read(UC_ARM_REG_PC) == END
        assert arm.reg_read(UC_ARM_REG_SP) == SP
        return arm.reg_read(regs[0]), arm.reg_read(regs[1])

    # AAPCS softfp aligns the first double argument at r2.
    def step(error, confidence, ms=33):
        words = struct.unpack('<II', struct.pack('<d', error))
        return call('focus_step', (DATA, 0, *words), struct.pack('<dI', confidence, ms))[0]

    track, hold, search = 0, 1, 2
    assert step(0, .9) == hold
    for i in range(30):
        assert step(2 if i%2 else -2, .6) == hold
    assert step(0, .9) == hold
    assert [step(1.6, .6) for _ in range(5)] == [hold]*4+[track]
    assert step(math.nan, .8, 180) == search
    assert step(4, .1, 200) == hold
    assert step(-3, .9) == track
    arm.mem_write(DATA+256, struct.pack('<4d', 30, 70, 30, 70))
    result = call('focus_score', (DATA+128, DATA+256, 2, 2), struct.pack('<d', 0))
    score = struct.unpack('<d', struct.pack('<II', *result))[0]
    assert math.isclose(score, math.sqrt(800)/50)
    assert score == struct.unpack('<d', arm.mem_read(DATA+128, 8))[0]


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as work:
        for target, fpu, cpu in [('cortex-a9', 'vfpv3-d16', UC_CPU_ARM_CORTEX_A9),
                                 ('cortex-a7', 'neon-vfpv4', UC_CPU_ARM_CORTEX_A7)]:
            obj = Path(work) / (target + '.o')
            subprocess.run(['clang', '--target=armv7-none-eabi', '-mcpu='+target,
                            '-mfpu='+fpu, '-mfloat-abi=softfp', '-marm', '-ffreestanding',
                            '-fno-math-errno', '-O2', '-c', Path(__file__).with_name('focus.c'),
                            '-o', obj], check=True)
            run(obj, cpu)
            print('PASS:', target, 'focus decisions and sharpness')
