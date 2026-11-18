"""Load the LE program bound into a DOS/4G executable: objects with fixups applied (flat, selectors -> given values)."""
import struct


def find_le(d):
    pos = 0
    while True:
        pos = d.find(b"MZ", pos + 1)
        if pos < 0:
            raise ValueError("no bound LE program")
        lfa = struct.unpack("<I", d[pos + 0x3c:pos + 0x40])[0]
        if d[pos + lfa:pos + lfa + 2] == b"LE":
            return pos, pos + lfa


def load(path, code_sel, data_sel):
    """Returns (objects [(base, bytes)], eip, esp)."""
    d = open(path, "rb").read()
    mz, le = find_le(d)
    h = lambda off, fmt="<I": struct.unpack_from(fmt, d, le + off)[0]
    pagesize, npages = h(0x28), h(0x14)
    objtab, nobj = h(0x40), h(0x44)
    fpt, frt = le + h(0x68), le + h(0x6c)
    datapages = mz + h(0x80)
    objs = []
    for i in range(nobj):
        vsize, base, flags, pidx, pcnt, _ = struct.unpack_from("<6I", d, le + objtab + 24 * i)
        objs.append([base, bytearray(max(vsize, pcnt * pagesize)), pidx, pcnt, flags])
    for o in objs:
        for k in range(o[3]):
            page = o[2] + k
            src = d[datapages + (page - 1) * pagesize:datapages + page * pagesize]
            o[1][k * pagesize:k * pagesize + len(src)] = src
    sel = [code_sel if o[4] & 4 else data_sel for o in objs]
    # fixups, per page
    for o in objs:
        for k in range(o[3]):
            page = o[2] + k
            p, end = struct.unpack_from("<II", d, fpt + 4 * (page - 1))
            p, end = frt + p, frt + end
            while p < end:
                src, flags = d[p], d[p + 1]
                p += 2
                if src & 0x20:
                    cnt = d[p]
                    p += 1
                else:
                    offs = [struct.unpack_from("<h", d, p)[0]]
                    p += 2
                if flags & 3 != 0:
                    raise ValueError(f"unsupported fixup target type {flags:#x}")
                if flags & 0x40:
                    tobj = struct.unpack_from("<H", d, p)[0]
                    p += 2
                else:
                    tobj = d[p]
                    p += 1
                toff = 0
                if src & 0xf != 2:
                    if flags & 0x10:
                        toff = struct.unpack_from("<I", d, p)[0]
                        p += 4
                    else:
                        toff = struct.unpack_from("<H", d, p)[0]
                        p += 2
                if src & 0x20:
                    offs = list(struct.unpack_from(f"<{cnt}h", d, p))
                    p += 2 * cnt
                target = objs[tobj - 1][0] + toff
                for so in offs:
                    at = k * pagesize + so
                    t = src & 0xf
                    if t == 7:
                        val, n = target, 4
                    elif t == 2:
                        val, n = sel[tobj - 1], 2
                    elif t == 5:
                        val, n = target & 0xffff, 2
                    elif t == 6:
                        val, n = target | (sel[tobj - 1] << 32), 6
                    elif t == 8:
                        val, n = (target - (o[0] + at + 4)) & 0xffffffff, 4
                    else:
                        raise ValueError(f"unsupported fixup source type {src:#x}")
                    if 0 <= at <= len(o[1]) - n:  # fixups crossing pages are listed in both pages
                        o[1][at:at + n] = val.to_bytes(8, "little")[:n]
    eip = objs[h(0x18) - 1][0] + h(0x1c)
    esp = objs[h(0x20) - 1][0] + h(0x24)
    return [(o[0], bytes(o[1])) for o in objs], eip, esp
