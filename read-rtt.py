# SPDX-License-Identifier: Apache-2.0
"""Read fresh printf lines from the STM32 demo over OpenOCD RTT."""

import socket
from typing import Iterable


def request(connection: socket.socket, stream: Iterable[bytes], tag: bytes) -> str:
    connection.sendall(tag)
    for line in stream:
        if line.startswith(tag):
            return line[1:].decode("utf-8", errors="replace").rstrip("\n")
    raise ConnectionError("OpenOCD closed the RTT connection")


def main() -> None:
    try:
        with socket.create_connection(("127.0.0.1", 9090), timeout=5) as connection, connection.makefile("rb") as stream:
            # Drain any last reply left by a previous reader before printing.
            request(connection, stream, b"A")
            while True:
                print(request(connection, stream, b"B"), flush=True)
    except KeyboardInterrupt:
        return
    except OSError as error:
        raise SystemExit(f"RTT: {error}") from None


if __name__ == "__main__":
    main()
