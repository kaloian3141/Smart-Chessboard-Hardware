# Smart-Chessboard-Hardware

A smart chessboard that detects piece positions with 3D Hall-effect sensors (ALS31300) under each square and streams the board state to a host application over WiFi.

## Repository structure
```
Smart-Chessboard-Hardware/
├── platformio.ini                      PlatformIO build configuration
├── src/
│   ├── addr_programmer/
│   │   └── main.cpp                    Programs unique I²C addresses into sensor EEPROMs
│   ├── field_tester/
│   │   └── main.cpp                    Reads X/Y/Z magnetic field on button press
│   └── board/
│       └── main.cpp                    Final chessboard
├── lib/
│   └── ALS31300/                       Custom I²C driver for the ALS31300 sensor
│       ├── library.json
│       └── src/
│           ├── ALS31300.h
│           └── ALS31300.cpp
├── include/                            Shared project-wide headers
└── test/                               Unit tests (PlatformIO native test runner)
```


## Hardware overview


## Software

The software for this project (Java application) is in a separate repository,
[Smart-Chessboard-Software](https://github.com/kaloian3141/Smart-Chessboard-Software),
and is licensed under AGPL-3.0.

## Licence
Hardware designs in this repository are licensed under the
[CERN Open Hardware Licence Version 2 - Strongly Reciprocal](LICENSE)
(CERN-OHL-S-2.0).

Copyright (c) 2026 [Kaloyan Vlahov]
