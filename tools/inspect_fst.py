#!/usr/bin/env python3
"""Read-only first-stage FL Studio automation FST investigation; does not generate FST."""
import argparse, hashlib, pathlib, difflib
p=argparse.ArgumentParser(description=__doc__); p.add_argument('files', nargs='+',type=pathlib.Path); a=p.parse_args(); samples=[]
for path in a.files:
    if path.stat().st_size>2_000_000: p.error(f'{path}: expected small automation preset')
    b=path.read_bytes(); samples.append((path,b)); print(f'{path.name}: {len(b)} bytes SHA256={hashlib.sha256(b).hexdigest()} header={b[:32].hex(" ")}')
base,ref=samples[0]
for path,b in samples[1:]:
    print(f'\n{base.name} -> {path.name}');
    if max(len(ref),len(b))>16000: print('Skipped detailed diff: exceeds 16 KiB'); continue
    for op,i,j,k,l in difflib.SequenceMatcher(None,ref,b,autojunk=False).get_opcodes():
        if op!='equal': print(f'{op} 0x{i:x}..0x{j:x} -> 0x{k:x}..0x{l:x}: {ref[i:j][:32].hex(" ")} => {b[k:l][:32].hex(" ")}')
