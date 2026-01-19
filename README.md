# tetris

## Overview
This project targets the STM32F401RE and is intended to be built and run from **STM32CubeIDE**.

## Prerequisites
- STM32CubeIDE installed.
- An STM32F401RE-based board connected via ST-LINK (or equivalent) for flashing/debugging.

## Build and Run (STM32CubeIDE only)
1. Open **STM32CubeIDE**.
2. Select **File > Open Projects from File System...**.
3. Choose the repository root folder (`/workspace/tetris`) and finish the import.
4. Wait for the IDE to index and generate any required project files.
5. Build the project:
   - Click the **Build** button (hammer icon), or
   - Use **Project > Build Project**.
6. Connect your STM32 board via ST-LINK.
7. Run/flash the project:
   - Click the **Run** button (green play), or
   - Use **Run > Run** (or **Debug > Debug** if you want to debug).

The resulting firmware will be compiled and flashed to the connected STM32F401RE board using STM32CubeIDE.
