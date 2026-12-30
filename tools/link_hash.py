#!/usr/bin/env python3
"""Show in which order the toolchain places uninitialised variables.

    tools/link_hash.py NAME...

Neither depends on the order of the declarations:

  global   Microsoft's linker (LINK 3.65) places them in c_common, by an 8-bit
           hash of the public name. The library's buffers are among them. For
           equal hashes, the one created last comes first. They are created
           in link order, and within a file by the order of the declarations.
           One with an even size starts at an even address, one with an odd
           size directly after the one before.
  static   MSC 5.1 places them in _BSS of their file, by the sum of the letters
           modulo 256. For equal sums, the one declared last comes first.

Names are given as in the C source. msc_hash.py does the same for locals.
"""
import argparse


def global_hash(name):
    public = '_' + name
    return (len(public) + sum((ord(c) | 0x20) << (i & 3) for i, c in enumerate(public, 1))) & 0xFF


def static_hash(name):
    return sum(ord(c) & 0x5F for c in name) & 0xFF


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('name', nargs='+')
    names = parser.parse_args().name
    print(f'{"global":>6} {"static":>6}  name')
    for name in sorted(names, key=global_hash):
        print(f'{global_hash(name):6} {static_hash(name):6}  {name}')


if __name__ == '__main__':
    main()
