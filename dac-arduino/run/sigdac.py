"""Minimal pyserial driver for DAC-Arduino.

The firmware reads one text command per line on the Arduino Due's native USB
port and replies only when it has something to say: an answer to a query
(`*IDN?`, `VOLT?`, `GETPTMC`), or an error message.

    from sigdac import SigDAC
    with SigDAC("/dev/ttyACM0") as dac:
        print(dac.idn())
        dac.setvolt(1, 1.25)

Every demo accepts --dry, which prints the commands instead of sending them,
so you can read what a demo does without hardware.
"""
import argparse
import time

ERROR_MARKERS = ("Error", "error:", "Command not found")


class DACError(RuntimeError):
    pass


class SigDAC:
    def __init__(self, port, dry_run=False, quiet_time=0.05):
        self.dry_run = dry_run
        self.quiet_time = quiet_time          # a reply is complete after this much silence (s)
        self.ser = None
        if not dry_run:
            import serial                      # pip install pyserial
            # Native USB: the baud rate is ignored, but pyserial needs one.
            self.ser = serial.Serial(port, 250000, timeout=quiet_time)
            time.sleep(0.5)                    # the Due may reset when the port opens
            self.ser.reset_input_buffer()

    # ── low level ────────────────────────────────────────────────────────────
    def write(self, cmd, wait=None):
        """Send one command and return any reply lines. Raises DACError on an error reply."""
        if self.dry_run:
            print(cmd)
            return []
        self.ser.write((cmd + "\n").encode("ascii"))
        lines = self._read_lines(wait)
        for ln in lines:
            if ln.startswith(ERROR_MARKERS) or any(m in ln for m in ERROR_MARKERS[1:]):
                raise DACError(f"{cmd!r} -> {ln}")
        return lines

    def query(self, cmd, timeout=1.0):
        """Send a query and return its first reply line."""
        if self.dry_run:
            print(cmd)
            return "0"
        self.ser.write((cmd + "\n").encode("ascii"))
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            ln = self.ser.readline().decode("ascii", "replace").strip()
            if ln:
                if ln.startswith(ERROR_MARKERS):
                    raise DACError(f"{cmd!r} -> {ln}")
                return ln
        raise DACError(f"{cmd!r}: no reply within {timeout} s")

    def _read_lines(self, wait):
        lines, last = [], time.monotonic()
        end = last + (wait or 0)
        while True:
            ln = self.ser.readline().decode("ascii", "replace").strip()
            now = time.monotonic()
            if ln:
                lines.append(ln)
                last = now
            elif now - last >= self.quiet_time and now >= end:
                return lines

    # ── convenience ──────────────────────────────────────────────────────────
    def idn(self):
        return self.query("*IDN?")

    def setvolt(self, ch, v):
        """Set one channel (1-24) to v volts; it updates immediately."""
        self.write(f"SETVOLT {ch} {v:.6f}")

    def mchan(self, volts):
        """Set several channels at the same instant: volts = {channel: voltage}."""
        args = ",".join(f"{ch},{v:.6f}" for ch, v in volts.items())
        self.write(f"MCHAN {args}")

    def volt(self, ch):
        """Read back the voltage the firmware last set on a channel."""
        self.write(f"CH {ch}")
        return float(self.query("VOLT?"))

    def trigger(self):
        """Software trigger (*TRG): starts the armed waveform, like an edge on the trigger input."""
        self.write("*TRG")

    def close(self):
        if self.ser:
            self.ser.close()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()


def demo_args(description):
    """Common command line for the demos: --port, --dry."""
    ap = argparse.ArgumentParser(description=description)
    ap.add_argument("--port", default="/dev/ttyACM0",
                    help="serial port of the Due's native USB port (default /dev/ttyACM0; COMx on Windows)")
    ap.add_argument("--dry", action="store_true", help="print the commands instead of sending them")
    return ap
