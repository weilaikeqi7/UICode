#!/usr/bin/env python3
import os
import subprocess
import sys
import tempfile
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]

def main() -> int:
    cc = os.environ.get("CC", "gcc")
    sources = [
        REPO / "ui/base/log.c",
        REPO / "ui/ipc/codec/validator.c",
        REPO / "ui/ipc/codec/decoder.c",
        REPO / "ui/ipc/client/client.c",
        REPO / "ui/ipc/client/request_validators.c",
        REPO / "ui/ipc/dispatch/dispatcher.c",
        REPO / "ui/ipc/transport/event_queue.c",
        REPO / "ui/ipc/transport/sim_transport.c",
        REPO / "tools/tests/ipc_sdk/ipc_sdk_test.c",
    ]
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / ("ipc_sdk_test.exe" if os.name == "nt" else "ipc_sdk_test")
        cmd = [
            cc,
            "-std=gnu11",
            "-Wall",
            "-Wextra",
            "-Werror",
            f"-I{REPO}",
            *[str(s) for s in sources],
            "-lpthread",
            "-o",
            str(exe),
        ]
        subprocess.run(cmd, check=True)
        subprocess.run([str(exe)], check=True)
    return 0

if __name__ == "__main__":
    sys.exit(main())
