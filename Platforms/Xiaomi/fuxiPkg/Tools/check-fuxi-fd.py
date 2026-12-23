#!/usr/bin/env python3
"""Screen an FD placement against the recorded fuxi b-slot inputs. Never writes to the phone."""
import argparse
import hashlib
from pathlib import Path
import struct
import sys

def integer(value):
    return int(value, 0)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base",type=integer)
    parser.add_argument("size",type=integer)
    parser.add_argument("--inputs",type=Path,default=Path.home()/"unixnu/fuxi-shell-inputs")
    parser.add_argument("--core",type=Path,default=Path.home()/"unixnu/UniXNU")
    parser.add_argument("--dtb",type=Path,help="Original captured /sys/firmware/fdt")
    parser.add_argument("--fd",type=Path,help="Actual built FD, checked against the declared size")
    parser.add_argument("--occupied",action="append",default=[],metavar="NAME:BASE:SIZE",
                        help="Live handoff allocation, may be repeated")
    args=parser.parse_args()
    end=args.base+args.size
    if args.base<0 or args.size<=0 or end>1<<64 or args.base%4096 or args.size%4096:
        parser.error("expected a nonempty page-aligned 64-bit FD interval")
    if args.fd and args.fd.stat().st_size!=args.size:
        parser.error("FD file size differs from FD_SIZE")
    sys.path.insert(0,str(args.core/"scripts"))
    from unixnu.devicetree import read_fdt, registers
    import csv
    raw=(args.dtb or args.inputs/"android-boot.dtb").read_bytes()
    if hashlib.sha256(raw).hexdigest()!="b059dc5483af31b8a2ccb07d2631345ebb4ca9ee51d0dbc77c1c7f45451469e7":
        parser.error("DTB differs from the qualified Android capture")
    root=read_fdt(raw)
    nodes={n.name:n for n in root.children}
    def hits(a,b):
        return args.base<b and a<end
    conflicts=[]
    pos=args.base
    for a,s in sorted(registers(nodes["memory"])):
        if a<=pos<a+s:
            pos=min(end,a+s)
    if pos<end:
        conflicts.append("not fully covered by captured RAM")
    def consider(name,a,s):
        if s and hits(a,a+s):
            conflicts.append(f"{name}: [0x{a:x}, 0x{a+s:x})")
    for child in nodes["reserved-memory"].children:
        if child.enabled():
            for a,s in registers(child):
                consider("Android reservation "+child.name,a,s)
    off=struct.unpack_from(">I",raw,16)[0]
    while True:
        a,s=struct.unpack_from(">QQ",raw,off)
        if (a,s)==(0,0):
            break
        consider("FDT memreserve",a,s)
        off+=16
    chosen=nodes["chosen"].properties
    start,stop=[int.from_bytes(chosen["linux,initrd-"+k],"big") for k in ("start","end")]
    consider("Android boot's initrd",start,stop-start)
    pins={"xbl_config_b.elf":"8492725c1c04b997a0c6c0fc089a3842c073d92af03bc402ec94bb2ddcda6983",
          "uefi_b.elf":"af4f0edca17c3ca52171942d0e254e6ee1dac7791c7709cdad2d63168d674da0"}
    for file,pin in pins.items():
        data=(args.inputs/file).read_bytes()
        if hashlib.sha256(data).hexdigest()!=pin:
            parser.error(f"unexpected capture: {file}")
        table=data.split(b"[MemoryMap]",1)[1].split(b"[ConfigParameters]",1)[0]
        for row in csv.reader(table.decode().splitlines(),skipinitialspace=True):
            if row and row[0].startswith("0x"):
                consider(file+" "+row[2],integer(row[0]),integer(row[1]))
    for spec in args.occupied:
        try:
            label,a,s=spec.rsplit(":",2)
            a,s=integer(a),integer(s)
            if a<0 or s<=0 or a+s>1<<64:
                raise ValueError()
        except ValueError:
            parser.error("invalid --occupied NAME:BASE:SIZE")
        consider(label,a,s)
    print(f"FD [0x{args.base:x}, 0x{end:x})")
    if conflicts:
        print("\n".join(conflicts))
        return 1
    print("No recorded overlap. Ownership and access at actual ABL-to-BootShim entry remain unverified.")
    return 0

if __name__=="__main__":
    sys.exit(main())
