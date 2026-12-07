# P02 - Image Tool
Samuel Nuncio - CMPS 2143

Loads and saves images and applies grayscale. Other filter options are parsed for P03.

## Build
```powershell
cmake -S . -B build -G Ninja
cmake --build build --target imgtool
```

## Example commands
Grayscale:
```powershell
.\build\imgtool.exe images/Hulda.jpg build/gray.png -g
```
Save as BMP:
```powershell
.\build\imgtool.exe images/Hulda.png build/copy.bmp
```
Parse operations in order (only grayscale applies in P02):
```powershell
.\build\imgtool.exe images/Hulda.jpg build/out.png -b 20 -g -r 90
```
Error: brightness outside the allowed range:
```powershell
.\build\imgtool.exe images/Hulda.jpg build/out.png -b 300
```
Error: missing input file:
```powershell
.\build\imgtool.exe images/missing.png build/out.png -g
```

Starter files and images: [rugbyprof P02](https://github.com/rugbyprof/2143-Object-Oriented-Programming/tree/master/Assignments/P02). Completed with AI assistance.
