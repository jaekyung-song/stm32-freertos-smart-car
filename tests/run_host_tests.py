"""Compile only portable service logic using GCC/Clang; no MCU/HAL/RTOS emulation."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
service = root / "Core" / "Src" / "service"
with tempfile.TemporaryDirectory() as temp:
    exe = Path(temp) / ("drive_test.exe" if os.name == "nt" else "drive_test")
    command = [os.environ.get("CC", "gcc"), "-std=c11", "-Wall", "-Wextra", "-Werror",
               "-I", str(service), str(root / "tests" / "test_drive_logic.c"),
               str(service / "auto" / "auto.c"), str(service / "manual" / "manual.c"),
               "-o", str(exe)]
    subprocess.run(command, check=True)
    subprocess.run([str(exe)], check=True)
