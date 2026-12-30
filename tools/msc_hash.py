#!/usr/bin/env python3
"""
MSC 5.1 local variable name hash tool.

MSC 5.1 uses a 16-bucket hash table for local variable symbols.
  hash(name) = sum(ord(c.upper()) for c in name) % 16

The hash table uses chaining (not open addressing). Variables are
appended to their bucket's chain in declaration order. During stack
allocation, buckets are iterated 0..15 and each chain is walked in
LIFO order (last declared variable in that bucket gets allocated first).

This means:
- Variables hashing to different buckets are ordered by bucket number.
- Variables hashing to the same bucket are ordered in reverse declaration
  order (last declared → lowest BP offset).
- A register variable gets a slot too, although the code never uses it.
- Locals of nested blocks come after those of the function.

tools/msc_slots.py applies this to the functions in the sources.

Usage:
  python3 msc_hash.py <name>              compute hash for a single name
  python3 msc_hash.py <name1> <name2> ... show allocation order for given names
"""

import sys

TABLE_SIZE = 16

def msc_hash(name):
    """Compute MSC 5.1 local variable name hash."""
    return sum(ord(c.upper()) for c in name) % TABLE_SIZE

def allocate_vars(names, sizes=None):
    """Simulate MSC 5.1 hash table insertion and return allocation order.

    Args:
        names: list of variable names in declaration order
        sizes: optional list of sizes in bytes (default: 2 for each)

    Returns list of (name, bp_offset, size) tuples in allocation order.
    """
    if sizes is None:
        sizes = [2] * len(names)

    # Insert into chained hash buckets (append = declaration order)
    buckets = [[] for _ in range(TABLE_SIZE)]
    for i, name in enumerate(names):
        h = msc_hash(name)
        buckets[h].append((name, sizes[i]))

    # Allocate: iterate buckets 0..15, each chain in LIFO order
    result = []
    bp_offset = 2
    for bucket_idx in range(TABLE_SIZE):
        for name, size in reversed(buckets[bucket_idx]):
            result.append((name, bp_offset, size))
            bp_offset += size

    return result

def show_allocation(names, sizes=None):
    """Display the allocation for a set of variable names."""
    alloc = allocate_vars(names, sizes)
    print(f"{'Name':<20} {'Hash':>4} {'Bucket':>6}  {'BP offset':>10}")
    print("-" * 46)
    for name, offset, size in alloc:
        h = msc_hash(name)
        print(f"{name:<20} {h:>4} {h:>6}  bp-0x{offset:02x}")

if __name__ == '__main__':
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)

    if len(sys.argv) == 2:
        name = sys.argv[1]
        h = msc_hash(name)
        print(f"hash('{name}') = {h} (bucket {h} of 16)")
    else:
        names = sys.argv[1:]
        show_allocation(names)
