#!/usr/bin/env python3

with open('image.rle', 'rb') as f:
    data = f.read()

bitmap = bytearray()
i = 0
while i < len(data):
    op = data[i]
    i += 1
    if op & 0x80:
        op &= 0x7F
        while op >= 0:
            bitmap.append(data[i])
            op -= 1
        i += 1
    else:
        while op >= 0:
            bitmap.append(data[i])
            op -= 1
            i += 1

with open('imagedecode.data', 'wb') as f:
    f.write(bitmap)
