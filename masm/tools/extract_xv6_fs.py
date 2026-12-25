#!/usr/bin/env python3
"""从 xv6 文件系统镜像（fs.img）离线提取指定文件，用于宿主与 xv6 产物逐字节对拍。

无需 root 挂载权限，只依赖 Python 3 标准库。
磁盘布局严格对应 MIT xv6-riscv 的 kernel/fs.h 与 kernel/param.h：
  - 块大小 BSIZE = 1024 字节；块 0 为引导块，块 1（字节偏移 1024）为 struct superblock；
  - superblock 为 8 个小端 uint（首字段是 magic = 0x10203040，第 7 个字段是 inodestart）；
  - struct dinode 固定 64 字节：4 个 short（偏移 0）+ uint size（偏移 8）+ uint addrs[13]（偏移 12）；
    每块容纳 IPB = 1024/64 = 16 个 inode，inode i 位于块 i//16 + inodestart；
  - 根目录 inode 固定为 ROOTINO = 1；目录内容为 struct dirent 数组，
    每项 16 字节（ushort inum + char name[14]，DIRSIZ = 14）。

用法：
  python3 extract_xv6_fs.py <fs.img路径> <xv6根目录中的文件名> <提取后保存路径>
"""

import struct
import sys

BS = 1024
FSMAGIC = 0x10203040
ROOTINO = 1
INODE_SIZE = 64
INODES_PER_BLOCK = BS // INODE_SIZE
DIRENT_SIZE = 16
DIRSIZ = 14
NDIRECT = 12


def load_inode_table_info(data):
    magic, _size, _nblocks, _ninodes, _nlog, _logstart, inodestart, _bmapstart = struct.unpack_from("<8I", data, BS)
    if magic != FSMAGIC:
        raise ValueError(f"bad FSMAGIC: {hex(magic)}, expected {hex(FSMAGIC)}")
    return inodestart


def read_inode(data, inodestart, inum):
    off = (inum // INODES_PER_BLOCK + inodestart) * BS + (inum % INODES_PER_BLOCK) * INODE_SIZE
    _typ = struct.unpack_from("<h", data, off)[0]
    fsize = struct.unpack_from("<I", data, off + 8)[0]
    addrs = struct.unpack_from("<13I", data, off + 12)
    out = bytearray()
    for b in addrs[:NDIRECT]:
        if len(out) >= fsize:
            break
        out.extend(data[b * BS:(b + 1) * BS] if b else b"\0" * BS)
    if len(out) < fsize and addrs[NDIRECT]:
        indirect = struct.unpack_from("<256I", data, addrs[NDIRECT] * BS)
        for b in indirect:
            if len(out) >= fsize or b == 0:
                break
            out.extend(data[b * BS:(b + 1) * BS])
    return bytes(out[:fsize])


def find_in_root(data, inodestart, target_name):
    rdir = read_inode(data, inodestart, ROOTINO)
    for off in range(0, len(rdir), DIRENT_SIZE):
        inum = struct.unpack_from("<H", rdir, off)[0]
        if inum == 0:
            continue
        name_bytes = rdir[off + 2:off + 2 + DIRSIZ]
        name = name_bytes.split(b"\0")[0].decode("utf-8", "replace")
        if name == target_name:
            return inum
    return None


def main(argv):
    if len(argv) != 4:
        print("usage: python3 extract_xv6_fs.py <fs.img> <name_in_xv6_root> <out_path>", file=sys.stderr)
        return 2
    img_path, target_name, out_path = argv[1], argv[2], argv[3]
    with open(img_path, "rb") as f:
        data = f.read()
    inodestart = load_inode_table_info(data)
    inum = find_in_root(data, inodestart, target_name)
    if inum is None:
        print(f"error: '{target_name}' not found in xv6 root directory of {img_path}", file=sys.stderr)
        return 1
    content = read_inode(data, inodestart, inum)
    with open(out_path, "wb") as f:
        f.write(content)
    print(f"extracted {target_name} (inum={inum}, {len(content)} bytes) -> {out_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))