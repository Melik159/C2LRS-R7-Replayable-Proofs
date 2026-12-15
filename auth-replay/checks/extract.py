# SPDX-License-Identifier: Apache-2.0
"""Generate a host-only verification unit from pinned public data. No edits to sources."""
from pathlib import Path
import hashlib, sys, re

PINS = {
 'SecureLRS.h': '88d3bbd613ed00b9cc4b4f3584a6fa9f892081374f11a48406ed05cf1428e539',
 'SecureLRS.cpp': '984c5a53ef3283a7c1cd0f5a10873553b0e8a95393813ad2e7435d1161d292a1',
}

def render(src,control='',binding=False):
    def get(name):
        b = (Path(src) / name).read_bytes()
        if hashlib.sha256(b).hexdigest() != PINS[name]:
            raise ValueError(f'Unrecognised public reference: {name}')
        return b.decode().splitlines(keepends=True)
    hh, cc = get('SecureLRS.h'), get('SecureLRS.cpp')
    tpl = Path(__file__).with_name('template.cpp').read_text()
    constants = ''.join(l for l in hh if re.match(
        r'^constexpr \S+ (PACKET_BYTES|TAG_BYTES|AUTHENTICATED_HEADER_BYTES|PACKET_TYPE_MASK|CONTROL_PACKET_TYPE|COUNTER_RESIDUE_MASK|COUNTER_WINDOW) =',l))
    enums = ''.join(hh[23:33] + hh[69:81])
    methods = ''.join(cc[75:82] + cc[996:1044])
    if len(constants.splitlines()) != 7 or methods.count('Session::') != 3:
        raise ValueError("unexpected snippets")
    if binding:
        prefix = tpl.split("unsigned lookups;")[0].replace('// @HEADER_CONSTANTS@', constants).replace('// @ENUM_DECLS@', enums)
        return (Path(__file__).with_name('binding.cpp').read_text()
                 .replace('// @PRELUDE@', prefix)
                 .replace('// @SOURCE_CONSTANTS@', hh[16]+cc[12]+cc[25])
                 .replace('// @AUX@', ''.join(cc[38:48]))
                 .replace('// @TAG_METHODS@', ''.join(cc[227:232]+cc[1053:1061]+cc[378:396]))
                 .replace('// @CONTROL@',control))
    return (tpl.replace('// @HEADER_CONSTANTS@',constants)
               .replace('// @ENUM_DECLS@',enums)
               .replace('// @METHODS@',methods)
               .replace('// @CONTROL@',control))

if __name__ == '__main__':
    Path(sys.argv[2]).write_text(render(sys.argv[1]))
