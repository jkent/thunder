#!/usr/bin/env python3

count = 0
quad = 0
bitmap = bytearray()
with open('image.data', 'rb') as f:
    while color := f.read(1):
        quad |= color[0] << (8-(count * 2)-2)
        count += 1
        if count == 4:
            bitmap.append(quad)
            count = 0
            quad = 0

rle = bytearray()
run = bytearray()
last_same = True
for byte in bitmap:
    if len(run) > 0:
        same = (byte == run[-1])
        if same != last_same or len(run) == 128:
            op = len(run) - 1
            if last_same:
                rle.extend((op + 128).to_bytes() + run[-1].to_bytes())
            else:
                rle.extend(op.to_bytes() + run)
            run = bytearray()
        last_same = same
    run.append(byte)

if run:
    op = len(run) - 1
    if last_same:
        rle.extend((op + 128).to_bytes() + run[-1].to_bytes())
    else:
        rle.extend(op.to_bytes() + run)

with open('image.rle', 'wb') as f:
    f.write(rle)
