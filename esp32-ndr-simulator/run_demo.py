#!/usr/bin/env python3
"""Print the sketch's software-only hypothetical VI waveform demo."""

import math
import sys


def main() -> int:
    if len(sys.argv) > 2:
        print(f"Usage: {sys.argv[0]} [sample-count]", file=sys.stderr)
        return 2

    try:
        sample_count = int(sys.argv[1]) if len(sys.argv) == 2 else 16
    except ValueError:
        print("sample-count must be an integer from 4 to 100", file=sys.stderr)
        return 2

    if not 4 <= sample_count <= 100:
        print("sample-count must be from 4 to 100", file=sys.stderr)
        return 2

    print("SIMULATION ONLY: hypothetical values; no hardware outputs")
    print("sample,time_ms,voltage_V,current_A,dR_ohm,NDR")
    previous = None

    for index in range(sample_count):
        phase = (2.0 * math.pi * index) / sample_count
        voltage = 1.2 + 0.4 * math.sin(phase)
        current = 0.002 - 0.0008 * math.sin(phase)

        resistance = 0.0
        if previous is not None:
            delta_current = current - previous[1]
            if abs(delta_current) >= 1.0e-12:
                resistance = (voltage - previous[0]) / delta_current

        ndr = "YES" if resistance < -1.0e-6 else "NO"
        print(
            f"{index},{index * 20},{voltage:.6f},{current:.9f},"
            f"{resistance:.3f},{ndr}"
        )
        previous = (voltage, current)

    print("END SIMULATION")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
