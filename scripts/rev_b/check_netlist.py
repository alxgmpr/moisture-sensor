"""Check revision-specific connectivity in a freshly exported KiCad XML netlist.

Read-only. This does not prove firmware sequencing, leakage, or hardware behavior.
Usage: python3 scripts/rev_b/check_netlist.py path/to/export.xml
"""
import sys
import xml.etree.ElementTree as ET

root = ET.parse(sys.argv[1]).getroot()
nets = {n.attrib['name']: {(p.attrib['ref'], p.attrib['pin']) for p in n.findall('node')}
        for n in root.findall('./nets/net')}
components = {c.attrib['ref']: c for c in root.findall('./components/comp')}
pin_net = {pin: net for net, pins in nets.items() for pin in pins}

def expect(ref, pin, net):
    actual = pin_net.get((ref, str(pin)))
    assert actual == net, (ref, pin, actual, net)

assert nets['/VBAT_CELL'] == {('BT1', '1'), ('R38', '1'), ('TP18', '1')}
expect('R38', 2, '/VBAT_RAW')
expect('D1', 1, '/VBAT_RAW')
expect('Q1', 3, '/VBAT_RAW')
for pin, net in enumerate(['+3V3', '/SWDIO_EXT', '/RESET_EXT', '/SWDCLK_EXT', 'GND', '/SWO_EXT'], 1):
    expect('J4', pin, net)
for ref, rail, bus in [('R22', '+3V3', '/SDA'), ('R23', '+3V3', '/SCL'),
                       ('R36', '+3V3_FDC_SW', '/FDC_SDA'), ('R37', '+3V3_FDC_SW', '/FDC_SCL')]:
    assert components[ref].findtext('value').startswith('4.7k')
    assert {pin_net[(ref, '1')], pin_net[(ref, '2')]} == {rail, bus}
for ch, resistor, diode in [(1, 'R30', 'D8'), (2, 'R31', 'D9'), (3, 'R42', 'D12'), (4, 'R43', 'D13')]:
    expect('U3', ch + 1, f'/CIN{ch}_PROTECTED')
    expect(resistor, 1, f'/SENSE{ch}')
    expect(resistor, 2, f'/CIN{ch}_PROTECTED')
    expect(diode, 1, f'/CIN{ch}_PROTECTED')
    expect(diode, 2, 'GND')
expect('U3', 1, '/SHLD')
assert pin_net.get(('U3', '6'), '').startswith('unconnected-')
for pin, net in enumerate(['/SCL', '+3V3', 'GND', '/SDA'], 1):
    expect('U5', pin, net)
expect('U1', 30, '/STATUS_LED')
expect('R40', 1, '/STATUS_LED')
expect('R40', 2, 'GND')
expect('U1', 29, '/USER_BUTTON')
expect('SW1', 1, '/USER_BUTTON')
expect('SW1', 2, 'GND')
assert components['U4'].findtext("./fields/field[@name='MPN']") == 'SHT40-AD1B-R2'
print('PASS: current-link cut, SWD pinout, four protected channels, shield mode, pull-up domains, lux, LED and button')
