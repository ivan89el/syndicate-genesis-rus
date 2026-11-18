"""Run the Sierra C 3.1 DOS/4G tools (COM68, ASM68, LINK68: Watcom LE programs) under unicorn.

usage: emu.py WORKDIR PROGRAM ARGS...   (files are resolved relative to WORKDIR; C:\\SIERRA\\... -> toolchain)
"""
import gc
import os
import struct
import sys

from unicorn import *
from unicorn.x86_const import *

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import le  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TOOLCHAIN = os.path.join(HERE, "toolchain")
BIN = os.path.join(TOOLCHAIN, "SIERRA", "BIN")

GDT, PSP, ENV = 0x800, 0x1000, 0x1200
HEAP = 0x1000000
MEM = 0x4000000

CODE_SEL, DATA_SEL, PSP_SEL, ENV_SEL = 0x08, 0x10, 0x18, 0x20


def desc(base, limit, access, flags=0xC):
    return struct.pack("<HHBBBB", limit & 0xFFFF, base & 0xFFFF, (base >> 16) & 0xFF, access,
                       ((limit >> 16) & 0xF) | (flags << 4), (base >> 24) & 0xFF)


class Dos:
    def __init__(self, workdir, prog, args, hooks=None):
        self.workdir = os.path.abspath(workdir)
        self.uc = uc = Uc(UC_ARCH_X86, UC_MODE_32)
        uc.ctl_set_tcg_buffer_size(64 << 20)  # the default reserves ~1 GB, too much under ulimit -v
        uc.mem_map(0, MEM)
        objs, self.entry, esp = le.load(os.path.join(BIN, prog.upper() + ".EXE"), CODE_SEL, DATA_SEL)
        for base, data in objs:
            uc.mem_write(base, data)
        gdt = (desc(0, 0, 0, 0) + desc(0, 0xFFFFF, 0x9A) + desc(0, 0xFFFFF, 0x92) +
               desc(PSP, 0xFF, 0x92, 0x4) + desc(ENV, 0xFFF, 0x92, 0x4))
        uc.mem_write(GDT, gdt)
        uc.reg_write(UC_X86_REG_GDTR, (0, GDT, len(gdt) - 1, 0))
        uc.reg_write(UC_X86_REG_CR0, uc.reg_read(UC_X86_REG_CR0) | 1)
        uc.reg_write(UC_X86_REG_CS, CODE_SEL)
        for r in (UC_X86_REG_DS, UC_X86_REG_SS, UC_X86_REG_FS, UC_X86_REG_GS):
            uc.reg_write(r, DATA_SEL)
        uc.reg_write(UC_X86_REG_ES, PSP_SEL)
        tail = (" " + " ".join(args)).encode()
        uc.mem_write(PSP, b"\0" * 256)
        uc.mem_write(PSP + 0x2C, struct.pack("<H", ENV_SEL))
        uc.mem_write(PSP + 0x80, bytes([len(tail)]) + tail + b"\r")
        uc.mem_write(ENV, b"PATH=C:\\SIERRA\\BIN\0\0\1\0C:\\SIERRA\\BIN\\" + prog.upper().encode() + b".EXE\0")
        uc.reg_write(UC_X86_REG_ESP, esp)
        self.files = {0: None, 1: None, 2: None, 3: None, 4: None}
        self.brk = HEAP
        self.exit_code = None
        self.stdout = []
        uc.hook_add(UC_HOOK_INTR, self.intr)
        self.hooks = hooks or {}
        for addr, fn in self.hooks.items():
            uc.hook_add(UC_HOOK_CODE, lambda uc, a, s, u, fn=fn: fn(self), begin=addr, end=addr)

    # --- helpers
    def r(self, reg):
        return self.uc.reg_read(reg)

    def w(self, reg, v):
        self.uc.reg_write(reg, v)

    def cstr(self, addr):
        b = bytes(self.uc.mem_read(addr, 260))
        return b[:b.index(0)].decode("latin1")

    def path(self, p):
        p = p.replace("\\", "/")
        if p[1:2] == ":":
            drive, p = p[0].upper(), p[2:]
            base = TOOLCHAIN if drive == "C" else self.workdir
        else:
            base = self.workdir
        p = p.lstrip("/")
        # case-insensitive lookup
        cur = base
        for part in [x for x in p.split("/") if x]:
            names = {n.upper(): n for n in os.listdir(cur)} if os.path.isdir(cur) else {}
            cur = os.path.join(cur, names.get(part.upper(), part))
        return cur

    def carry(self, err=None):
        fl = self.r(UC_X86_REG_EFLAGS)
        if err is None:
            self.w(UC_X86_REG_EFLAGS, fl & ~1)
        else:
            self.w(UC_X86_REG_EFLAGS, fl | 1)
            self.w(UC_X86_REG_EAX, err)

    def newfd(self, f):
        fd = 5
        while fd in self.files:
            fd += 1
        self.files[fd] = f
        return fd

    # --- interrupts
    def intr(self, uc, intno, _):
        eax = self.r(UC_X86_REG_EAX)
        ah, al = (eax >> 8) & 0xFF, eax & 0xFF
        if intno == 0x21:
            self.int21(ah, al, eax)
        elif intno == 0x31:
            self.int31(eax & 0xFFFF)
        elif intno == 0x16 and ah == 1:
            self.w(UC_X86_REG_EFLAGS, self.r(UC_X86_REG_EFLAGS) | 0x40)  # no key
        elif intno == 0x2F and eax & 0xFFFF == 0x1686:
            self.w(UC_X86_REG_EAX, eax & 0xFFFF0000)  # DPMI present
        else:
            raise SystemExit(f"int {intno:#x} eax={eax:#x} at {self.r(UC_X86_REG_EIP):#x}")

    def int21(self, ah, al, eax):
        edx, ebx, ecx = self.r(UC_X86_REG_EDX), self.r(UC_X86_REG_EBX), self.r(UC_X86_REG_ECX)
        set_ax = lambda v: self.w(UC_X86_REG_EAX, (eax & 0xFFFF0000) | (v & 0xFFFF))
        if ah == 0x30:
            self.w(UC_X86_REG_EAX, 0x0005)  # DOS 5.0, not PharLap/X-32
        elif eax & 0xFFFF == 0xFF00:
            set_ax(0xFF01)  # DOS4G present: al != 0
        elif ah == 0x4A or ah == 0x25 or ah == 0x1A:
            self.carry()
        elif ah == 0x35:
            self.w(UC_X86_REG_EBX, 0)
            self.w(UC_X86_REG_ES, DATA_SEL)
        elif ah == 0x2A:
            self.w(UC_X86_REG_ECX, 1994)
            self.w(UC_X86_REG_EDX, 0x0101)
        elif ah == 0x2C:
            self.w(UC_X86_REG_ECX, 0)
            self.w(UC_X86_REG_EDX, 0)
        elif ah == 0x19:
            set_ax((eax & 0xFF00) | 3)  # D:
        elif ah == 0x47:
            self.uc.mem_write(self.r(UC_X86_REG_ESI), b"\0")
            self.carry()
        elif ah == 0x44:
            if al == 0:
                fd = ebx & 0xFFFF
                self.w(UC_X86_REG_EDX, 0x80 | 0x40 if fd < 3 else 0)
                self.carry()
            else:
                self.carry()
        elif ah in (0x3D, 0x3C, 0x5B):
            p = self.path(self.cstr(edx))
            try:
                if ah == 0x3D:
                    mode = ["rb", "r+b", "r+b"][al & 3] if (al & 3) != 1 else "r+b"
                    f = open(p, mode)
                else:
                    f = open(p, "w+b")
            except OSError:
                self.log(f"open fail {p}")
                return self.carry(2)
            self.log(f"open {p} -> fd")
            set_ax(self.newfd(f))
            self.carry()
        elif ah == 0x3E:
            f = self.files.pop(ebx & 0xFFFF, None)
            if f:
                f.close()
            self.carry()
        elif ah == 0x3F:
            f = self.files.get(ebx & 0xFFFF)
            data = f.read(ecx) if f else b""
            self.uc.mem_write(edx, data)
            self.w(UC_X86_REG_EAX, len(data))
            self.carry()
        elif ah == 0x40:
            data = bytes(self.uc.mem_read(edx, ecx))
            fd = ebx & 0xFFFF
            if fd in (1, 2):
                self.stdout.append(data)
            elif ecx == 0:
                self.files[fd].truncate()
            else:
                self.files[fd].write(data)
            self.w(UC_X86_REG_EAX, ecx)
            self.carry()
        elif ah == 0x42:
            f = self.files.get(ebx & 0xFFFF)
            off = ((ecx & 0xFFFF) << 16) | (edx & 0xFFFF)
            if off & 0x80000000:
                off -= 1 << 32
            pos = f.seek(off, al) if f else 0
            self.w(UC_X86_REG_EAX, pos & 0xFFFF)
            self.w(UC_X86_REG_EDX, pos >> 16)
            self.carry()
        elif ah == 0x41:
            try:
                os.unlink(self.path(self.cstr(edx)))
                self.carry()
            except OSError:
                self.carry(2)
        elif ah == 0x43:
            p = self.path(self.cstr(edx))
            if os.path.exists(p):
                self.w(UC_X86_REG_ECX, 0x10 if os.path.isdir(p) else 0x20)
                self.carry()
            else:
                self.carry(2)
        elif ah == 0x48:
            # DOS4G: ebx = paragraphs? Watcom uses bytes in ebx for DOS4G; allocate linear memory
            size = ebx * 16 if ebx < 0x100000 else ebx
            a = self.alloc(size)
            self.w(UC_X86_REG_EAX, a)
            self.carry()
        elif ah == 0x4C:
            self.exit_code = al
            self.uc.emu_stop()
        else:
            raise SystemExit(f"int21 ah={ah:#x} eax={eax:#x} at {self.r(UC_X86_REG_EIP):#x}")

    def alloc(self, size):
        a = self.brk
        self.brk = (self.brk + size + 0xFFF) & ~0xFFF
        assert self.brk < MEM, "out of emulated memory"
        return a

    def int31(self, ax):
        ebx, ecx = self.r(UC_X86_REG_EBX), self.r(UC_X86_REG_ECX)
        if ax == 0x0501:
            size = ((ebx & 0xFFFF) << 16) | (ecx & 0xFFFF)
            a = self.alloc(size)
            self.w(UC_X86_REG_EBX, a >> 16)
            self.w(UC_X86_REG_ECX, a & 0xFFFF)
            self.w(UC_X86_REG_ESI, a >> 16)
            self.w(UC_X86_REG_EDI, a & 0xFFFF)
            self.carry()
        elif ax == 0x0400:
            self.w(UC_X86_REG_EAX, 0x005A)
            self.w(UC_X86_REG_EBX, 5)
            self.w(UC_X86_REG_ECX, 3)
            self.w(UC_X86_REG_EDX, 0x0870)
            self.carry()
        elif ax in (0x0200, 0x0201, 0x0204, 0x0205, 0x0303, 0x0304):
            if ax in (0x0200, 0x0204, 0x0303):
                self.w(UC_X86_REG_ECX, CODE_SEL if ax == 0x0204 else 0)
                self.w(UC_X86_REG_EDX, 0)
            self.carry()
        elif ax in (0x0502, 0x0006, 0x0003, 0x0600, 0x0601, 0x0507, 0x0508, 0x0509):
            if ax == 0x0006:
                self.w(UC_X86_REG_ECX, 0)
                self.w(UC_X86_REG_EDX, 0)
            self.carry()
        else:
            raise SystemExit(f"int31 ax={ax:#x} at {self.r(UC_X86_REG_EIP):#x}")

    def log(self, s):
        if os.environ.get("EMU_DEBUG"):
            print("#", s, file=sys.stderr)

    def run(self):
        self.uc.emu_start(self.entry, 0xFFFFFFFF)
        for f in list(self.files.values()):
            if f:
                f.close()
        return self.exit_code


def run_tools(workdir, cmds):
    """Run [[PROGRAM, ARGS...], ...] in order, stopping at the first failure. Returns their console output."""
    log = []
    for prog, *args in cmds:
        d = Dos(workdir, prog, args)
        code = d.run()
        log.append(b"".join(d.stdout).decode("latin1"))
        del d
        gc.collect()  # hooks make Dos <-> Uc a cycle; free the emulator's memory now
        if code:
            log.append(f"{prog} exit {code}\n")
            break
    return "".join(log)


if __name__ == "__main__":
    d = Dos(sys.argv[1], sys.argv[2], sys.argv[3:])
    code = d.run()
    sys.stdout.write(b"".join(d.stdout).decode("latin1"))
    sys.exit(code)
