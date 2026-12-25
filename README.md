# LSB Image Steganography

## Overview
LSB (Least Significant Bit) Image Steganography is a C programming project that hides secret text messages inside BMP images using the Least Significant Bit technique. It also allows the hidden message to be extracted from the encoded image.

## Features
- Encode secret text into a BMP image.
- Decode and retrieve hidden messages from an encoded image.
- Preserve the visual appearance of the original image.
- Validate input files and encoding capacity.

## Technologies Used
- Programming Language: C
- Concepts: Bitwise Operations, File Handling, Pointers, Structures, Command-Line Arguments

## How It Works
The project uses the Least Significant Bit of image pixel data to store secret message bits. Since changing the least significant bit causes minimal visual changes, the hidden message is difficult to notice.

## Compilation

```bash
gcc *.c
```

## Execution

**Encoding:**
```bash
./a.out -e beautiful.bmp secret.txt default.bmp
```

**Decoding:**
```bash
./a.out -d default.bmp
```

## Learning Outcomes
- Practical understanding of bitwise operations.
- Experience with BMP image file handling.
- Improved knowledge of pointers and file operations.
- Implementation of data encoding and decoding techniques.

## Author
Shweta Benawadi
