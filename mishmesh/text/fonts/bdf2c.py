#!/usr/bin/env python3
import sys

def append_new_glyphs(c_path, bdf_path, new_names):
    """Append only the new glyphs to existing Icons16.c."""
    with open(c_path) as f:
        content = f.read()
    
    # Parse only the new glyphs from BDF
    with open(bdf_path) as f:
        lines = f.readlines()
    glyphs = {}
    i = 0
    while i < len(lines):
        if lines[i].startswith('STARTCHAR'):
            name = lines[i].split()[1]
            i += 1
            while not lines[i].startswith('BITMAP'):
                i += 1
            i += 1
            rows = []
            while not lines[i].startswith('ENDCHAR'):
                rows.append(int(lines[i].strip(), 16))
                i += 1
            glyphs[name] = rows
        i += 1
    
    # Build bytes for new glyphs only
    new_bytes = []
    for name in new_names:
        if name not in glyphs:
            print(f'WARNING: {name} not found in BDF', file=sys.stderr)
            continue
        for row in glyphs[name]:
            new_bytes.append(row & 0xFF)
            new_bytes.append((row >> 8) & 0xFF)
    
    # Find the closing '};' of the data array
    marker = '};'
    idx = content.find(marker)
    if idx == -1:
        print('ERROR: could not find data array end', file=sys.stderr)
        return
    
    # Insert new bytes before '};'
    hex_lines = []
    for i in range(0, len(new_bytes), 16):
        chunk = new_bytes[i:i+16]
        hexstr = ', '.join(f'0x{b:02x}' for b in chunk)
        hex_lines.append(f'    {hexstr},')
    
    insert = '\n'.join(hex_lines) + '\n'
    content = content[:idx] + insert + content[idx:]
    
    # Update char count (42 -> 45)
    added = len(new_names)
    import re
    content = re.sub(r'(\d+), /\* char count \*/', lambda m: str(int(m.group(1)) + added) + ', /* char count */', content)
    
    # Update array size
    content = re.sub(r'glyph_data_0\[\d+\]', lambda m: f'glyph_data_0[{1008 + len(new_bytes)}]', content)
    
    with open(c_path, 'w') as f:
        f.write(content)
    print(f'appended {len(new_bytes)} bytes ({len(new_names)} glyphs) to {c_path}')

if __name__ == '__main__' and '--append' in sys.argv:
    append_new_glyphs('Icons16.c', 'Icons16.bdf', ['Pin', 'Wrench', 'Gamepad'])