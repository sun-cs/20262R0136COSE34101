# Project 4: File System Extension

## Overview

This project adds doubly-indirect block mapping and reclamation to the
course's x86 xv6 file system. The original direct and singly-indirect
paths are preserved.

## File System Layout

- BSIZE = 512 bytes
- NDIRECT = 11
- NINDIRECT = 128
- NDOUBLEINDIRECT = 16384
- MAXFILE = 16523 blocks (8,459,776 bytes)

An inode has 11 direct addresses, one singly-indirect address, and one
doubly-indirect address. Each index block holds 128 four-byte addresses.

## Implementation

After subtracting the direct and singly-indirect ranges, bmap() uses
bn / NINDIRECT to select a second-level index block and bn % NINDIRECT
to select its data-block address. It allocates the outer index block,
inner index block, and data block only when needed. balloc() zeroes new
blocks. Changed index blocks are passed to log_write(), and every
bread() is paired with brelse().

itrunc() frees the existing direct and singly-indirect ranges, then
walks the doubly-indirect tree. It frees each inner block's data blocks,
releases its buffer, and frees the inner index block. Finally it releases
and frees the outer index block, clears the inode address, resets the
file size, and calls iupdate().

## Testing

The unchanged test_bigfile writes and reads 16,523 sectors and prints
"done; ok". test_fs checks full-block data, file size, EOF, and deletion
for 0, 10, 11, 12, 138, 139, 140, 266, 267, 268, and 16,523 blocks over
three rounds. Writes of one block and one byte beyond MAXFILE return -1
without changing the file size, as required by the existing writei().

These tests passed. External bitmap inspection confirmed full space
reclamation after repeated deletion, including all 16,523 data blocks
and 130 index blocks of the maximum-size file. The unchanged usertests
program completed with "ALL TESTS PASSED", including its concurrent
file-operation tests.

## How to Run

Use a disposable source copy in Linux with 32-bit GCC support, binutils,
Make, Perl, and QEMU. The tested Docker toolchain image is
cose341-proj3-toolchain:20261117. From the repository root:

```sh
cd xv6-proj4
make clean
make
make qemu-nox CPUS=1
```

At the xv6 shell prompt:

```text
test_bigfile
rm big.file
test_fs
```

Exit QEMU with Ctrl-A followed by x. For usertests, rebuild a fresh file
system image in the same disposable copy, then start QEMU again:

```sh
rm -f fs.img
make qemu-nox CPUS=1
```

At the xv6 prompt, run `usertests`. It records its first run in the image,
so recreate fs.img before rerunning it. Expected invalid-access and
out-of-memory diagnostics appear during its negative tests.

## Known Limitations

Sustained SMP stress and power-loss/crash-recovery testing were not run.
Earlier runs requested two QEMU CPUs but only CPU 0 startup was observed;
they establish multi-process test results, not verified SMP coverage.
