"""Toont een grafiek van temperaturen.csv en ververst die automatisch.

Installeren:   pip install pandas matplotlib
Starten:       python plot_temperaturen.py   (in een tweede terminal, terwijl temp_logger.py loopt)
Stoppen:       sluit het grafiekvenster
"""

import os

import matplotlib.pyplot as plt
import pandas as pd

CSV_FILE = r"C:\vives\python\myNewVirtualEnvironment\temperaturen.csv"
REFRESH_SECONDS = 2
MAX_POINTS = 300       # Aantal laatste metingen dat getoond wordt (None = alles)

plt.ion()
fig, ax = plt.subplots(figsize=(10, 5))

while plt.fignum_exists(fig.number):
    ax.clear()
    ax.grid(True)
    ax.set_xlabel("Tijd")
    ax.set_ylabel("Temperatuur (°C)")

    try:
        if not os.path.exists(CSV_FILE):
            ax.set_title("Bestand niet gevonden - start eerst temp_logger.py")
        else:
            # sep=None: scheidingsteken automatisch herkennen (, of ;). utf-8-sig: negeert een eventuele BOM.
            df = pd.read_csv(CSV_FILE, sep=None, engine="python", encoding="utf-8-sig")
            df.columns = df.columns.str.strip()
            if "tijd" not in df.columns:
                raise ValueError(f"kolommen in {os.path.basename(CSV_FILE)}: {list(df.columns)}")
            df["tijd"] = pd.to_datetime(df["tijd"])
            if df.empty:
                ax.set_title("Nog geen data in het CSV-bestand")
            else:
                if MAX_POINTS:
                    df = df.tail(MAX_POINTS)
                ax.plot(df["tijd"], df["temperatuur_C"], marker="o", markersize=3, label="meting")
                ax.plot(df["tijd"], df["temperatuur_C"].rolling(5, min_periods=1).mean(),
                        label="gemiddelde (5)")
                ax.legend(loc="upper left")
                ax.set_title(f"Laatste meting: {df['temperatuur_C'].iloc[-1]:.2f} °C  ({len(df)} punten)")
                fig.autofmt_xdate()
    except Exception as e:
        # Toon de echte fout, zowel in de console als in de titel van de grafiek.
        print(f"{type(e).__name__}: {e}")
        ax.set_title(f"{type(e).__name__}: {e}", fontsize=9)

    fig.canvas.draw_idle()
    plt.pause(REFRESH_SECONDS)
