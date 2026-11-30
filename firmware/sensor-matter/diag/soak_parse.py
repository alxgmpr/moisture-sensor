import struct, sys
r = open(sys.argv[1], 'rb').read()
o = r.find(struct.pack('<I', 0x4b414f53))
assert o >= 0, 'soak log not found'
count = struct.unpack_from('<I', r, o + 4)[0]
n = min(count, 1024)
rows = [struct.unpack_from('<BBHHH', r, o + 8 + 8 * (i % 1024)) for i in range(count - n, count)]
ok = fail = 0
for i, (tries, valid, took, ready, batt) in enumerate(rows):
    if tries == 0xfe:
        print(f'{i:4} BOOTINFO stage={valid:#x} retained={took:#x} pmic_reset={ready:#x} batt={batt}'); continue
    if tries == 0xff:
        print(f'{i:4} BOOT'); continue
    good = ready != 0xffff
    ok += good; fail += not good
    if not good or tries > 1 or i < 3 or i >= n - 3:
        print(f'{i:4} tries={tries} valid={valid:#x} first_took={took}us ready={"-" if not good else ready/10}ms batt={batt}')
print(f'entries={count} ok={ok} fail={fail}')
