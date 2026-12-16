"""Leest de temperatuur van de Nucleo (USART2, 9600 baud) en schrijft ze naar een CSV-bestand.

Installeren:   pip install pyserial pandas
Starten:       python temp_logger.py
Stoppen:       Ctrl+C
"""

import os
import re
import datetime

import pandas as pd
import serial

PORT = "COM3"          # Pas aan: Apparaatbeheer -> Poorten (COM & LPT) -> STLink Virtual COM Port
BAUD = 9600
CSV_FILE = r"C:\vives\python\myNewVirtualEnvironment\temperaturen.csv"

PATTERN = re.compile(r"(-?\d+(?:\.\d+)?)\s*C")

ser = serial.Serial(PORT, BAUD, timeout=2)
ser.reset_input_buffer()
print(f"Verbonden met {PORT}. Logt naar {CSV_FILE}. Stop met Ctrl+C.")

try:
    while True:
        raw = ser.readline().decode(errors="ignore").strip()
        match = PATTERN.search(raw)

        if not match:
            if raw:
                print(f"Overgeslagen: {raw}")
            continue

        value = float(match.group(1))
        now = datetime.datetime.now().isoformat(timespec="seconds")

        # Eén rij toevoegen aan het CSV-bestand (header enkel als het bestand nog niet bestaat).
        pd.DataFrame({"tijd": [now], "temperatuur_C": [value]}).to_csv(
            CSV_FILE, mode="a", header=not os.path.exists(CSV_FILE), index=False
        )
        print(f"{now}  {value:.2f} C")

except KeyboardInterrupt:
    print("Gestopt.")
finally:
    ser.close()