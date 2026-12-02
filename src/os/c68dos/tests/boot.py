#!/usr/bin/env python3
"""Boot a C68FS disk with the real ROM and execute the file probe and Z68."""

import contextlib
from pathlib import Path
import signal
import socket
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from c68fs import Image


MARKER = b"C68FS: seek/read past 64 KiB OK\r\n"


class Console:
    def __init__(self, proc, port):
        self.data = bytearray()
        deadline = time.monotonic() + 5
        while True:
            if proc.poll() is not None:
                raise AssertionError("emulator stopped before connection")
            try:
                self.conn = socket.create_connection(("127.0.0.1", port), timeout=1)
                return
            except ConnectionRefusedError:
                if time.monotonic() >= deadline:
                    raise
                time.sleep(0.02)

    def expect(self, marker):
        deadline = time.monotonic() + 15
        while True:
            index = self.data.find(marker)
            if index >= 0:
                end = index + len(marker)
                received = bytes(self.data[:end])
                del self.data[:end]
                return received
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise AssertionError((marker, bytes(self.data[-4000:])))
            self.conn.settimeout(remaining)
            try:
                data = self.conn.recv(4096)
            except socket.timeout as error:
                raise AssertionError((marker, bytes(self.data[-4000:]))) from error
            if not data:
                raise AssertionError(("console disconnected", bytes(self.data)))
            self.data.extend(data)

    def send(self, command):
        self.conn.sendall(command + b"\r")


def test(emulator, rom, image, probe):
    disk = Image(image.read_bytes())
    disk.put("/bin/probe", probe.read_bytes())
    # Start the marker four bytes before the end of a double-indirect sector.
    disk.put("/games/probe.bin", bytes(0x14BFC) + MARKER + b"\xff")
    disk.check()
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        session = root / "test.img"
        session.write_bytes(disk.data)
        with socket.socket() as reservation:
            reservation.bind(("127.0.0.1", 0))
            port = reservation.getsockname()[1]
        command = [
            str(emulator), "--load", f"{rom}@E000", "--sram-image", str(session),
            "--tcp-console", str(port),
        ]
        with subprocess.Popen(command, cwd=root, stdout=subprocess.DEVNULL) as proc:
            try:
                console = Console(proc, port)
                with contextlib.closing(console.conn):
                    console.expect(b"c68> ")
                    console.send(b"missing")
                    assert b"Cannot load program" in console.expect(b"c68> ")
                    console.send(b"probe")
                    assert MARKER in console.expect(b"c68> ")
                    console.send(b"/bin/probe")
                    assert MARKER in console.expect(b"c68> ")
                    console.send(b"z68 /games/zork1.z3")
                    console.expect(b"West of House")
                    console.expect(b">")
                    console.send(b"look")
                    console.expect(b"West of House")
                    console.expect(b">")
                    console.send(b"quit")
                    console.expect(b"(Y is affirmative): >")
                    console.send(b"y")
                    console.expect(b"c68> ")
                    console.send(b"probe")
                    assert MARKER in console.expect(b"c68> ")
                    console.send(b"exit")
                    console.expect(b"\r\n:")
                    console.send(b"C")
                    console.expect(b"c68> ")
                    proc.send_signal(signal.SIGTERM)
                    assert proc.wait(timeout=5) == 0
            finally:
                if proc.poll() is None:
                    proc.kill()
    print("C68 DOS: boot, launch, 32-bit seek across sectors, Z68, and monitor return passed.")


if __name__ == "__main__":
    test(*(Path(arg).resolve() for arg in sys.argv[1:]))
