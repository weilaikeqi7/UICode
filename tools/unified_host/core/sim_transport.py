"""Local Windows simulator process + UIBG TCP bridge client."""

from __future__ import annotations

import json
import os
import re
import select
import shutil
import socket
import struct
import subprocess
import tempfile
import threading
import time
from dataclasses import dataclass

from . import wire_codec as link

LISTEN_RE = r"\[SIM\]\[HOST\] listening on (127\.0\.0\.1):(\d+)"
READY_TIMEOUT = 25.0
REPLY_TIMEOUT = 8.0

_UICODE_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))


class HostUnavailable(RuntimeError):
    """Loopback bind/connect refused or bridge unavailable."""


class SimDied(RuntimeError):
    """Simulator or remote bridge disconnected unexpectedly."""


@dataclass
class SimConfig:
    dll_dirs: tuple = ()
    ready_timeout: float = READY_TIMEOUT
    reply_timeout: float = REPLY_TIMEOUT
    shutdown_timeout: float = 6.0
    terminate_timeout: float = 4.0
    verify_hello: bool = True
    allow_stage_retry: bool = False
    create_no_window: bool = True


def _build_sim_env(base_env=None, headless=False, dll_dirs=()):
    env = dict(os.environ if base_env is None else base_env)
    path_parts = [p for p in env.get("PATH", "").split(os.pathsep) if p]

    runtime_dlls = ("libwinpthread-1.dll", "libstdc++-6.dll", "libgcc_s_seh-1.dll")
    discovered = []
    for part in path_parts:
        if any(os.path.isfile(os.path.join(part, name)) for name in runtime_dlls):
            discovered.append(part)

    prepend = []
    seen = set()
    for part in list(dll_dirs) + discovered + path_parts:
        abs_part = os.path.abspath(os.path.expanduser(str(part)))
        norm = os.path.normcase(abs_part)
        if norm not in seen:
            seen.add(norm)
            prepend.append(abs_part)
    env["PATH"] = os.pathsep.join(prepend)

    if headless:
        env.setdefault("SDL_VIDEODRIVER", "dummy")
        env.setdefault("SDL_RENDER_DRIVER", "software")
    else:
        if env.get("SDL_VIDEODRIVER") == "dummy":
            env.pop("SDL_VIDEODRIVER", None)
        if env.get("SDL_RENDER_DRIVER") == "software":
            env.pop("SDL_RENDER_DRIVER", None)
    return env


class _UibgTcpClient:
    """Shared TCP UIBG framing & IPC send/receive mixin."""

    def __init__(self):
        self.port = None
        self.host = "127.0.0.1"
        self.sock = None
        self.reader = None
        self.frames = []
        self._seq = 1000
        self.supports_geo = True
        self.supports_video = True

    def connect(self, timeout=6.0, host=None):
        target_host = host or self.host or "127.0.0.1"
        self.host = target_host
        deadline = time.time() + timeout
        last = None
        while time.time() < deadline:
            try:
                self.sock = socket.create_connection((target_host, self.port), timeout=2.0)
                break
            except OSError as exc:
                last = exc
                time.sleep(0.05)
        if self.sock is None:
            raise HostUnavailable("cannot connect to %s:%d (%s)" % (target_host, self.port, last))
        self.sock.settimeout(REPLY_TIMEOUT)
        self.reader = link.Reader()
        return self

    def next_seq(self):
        self._seq += 1
        return self._seq

    def send_frame(self, frame):
        if self.sock is None:
            raise HostUnavailable("socket not connected")
        self.sock.sendall(frame)

    def _pump_once(self, timeout=REPLY_TIMEOUT):
        if self.sock is None:
            raise HostUnavailable("socket not connected")
        self.sock.settimeout(timeout)
        data = self.sock.recv(65536)
        if not data:
            raise SimDied("bridge closed the connection")
        self.frames.extend(self.reader.feed(data))

    def _take(self, kind, op=None, seq=None):
        for i, frame in enumerate(self.frames):
            if frame.kind != kind:
                continue
            if op is not None and (frame.op & ~link.OP_REPLY_BIT) != (op & ~link.OP_REPLY_BIT):
                continue
            if seq is not None and frame.seq != seq:
                continue
            del self.frames[i]
            return frame
        return None

    def _take_of_kind(self, kind):
        for i, frame in enumerate(self.frames):
            if frame.kind == kind:
                del self.frames[i]
                return frame
        return None

    def _wait(self, probe, timeout, what):
        deadline = time.time() + timeout
        while time.time() < deadline:
            found = probe()
            if found is not None:
                return found
            remaining = max(0.02, deadline - time.time())
            try:
                self._pump_once(min(0.2, remaining))
            except (socket.timeout, TimeoutError):
                continue
        raise TimeoutError("timeout waiting for %s (%.1fs)" % (what, timeout))

    def request(self, op, payload=b"", seq=None, timeout=REPLY_TIMEOUT):
        seq = self.next_seq() if seq is None else seq
        self.send_frame(link.envelope(link.KIND_CONTROL, op, seq, payload))
        frame = self._wait(lambda: self._take(link.KIND_CONTROL, op, seq), timeout, "control op %d" % op)
        return frame.payload

    def hello(self):
        return json.loads(self.request(link.OP_HELLO).decode("utf-8"))

    def geo(self, timeout=20.0):
        return json.loads(self.request(link.OP_GEO_DUMP, timeout=timeout).decode("utf-8"))

    def state(self, timeout=REPLY_TIMEOUT):
        raw = self.request(link.OP_STATE_DUMP, timeout=timeout).decode("utf-8")
        try:
            return json.loads(raw)
        except ValueError:
            return {"raw": raw}

    def frame(self, width=0, height=0, timeout=3.0):
        payload = struct.pack("<HH", int(width), int(height)) if (width > 0 and height > 0) else b""
        return self.request(link.OP_FRAME_DUMP, payload=payload, timeout=timeout)

    def ping(self):
        return self.request(link.OP_PING)

    def quit(self, timeout=6.0):
        try:
            self.request(link.OP_QUIT, timeout=timeout)
        except Exception:
            pass

    def _send_rx_and_wait_ack(self, bridge_payload, timeout=REPLY_TIMEOUT):
        for attempt in range(5):
            seq = self.next_seq()
            self.send_frame(link.envelope(link.KIND_RX_IPC, 0, seq, bridge_payload))
            frame = self._wait(
                lambda: self._take(link.KIND_CONTROL, link.OP_RX_IPC, seq),
                timeout,
                "rx ack %d" % seq,
            )
            if frame.payload == b"\x01":
                return True, ""
            raw = frame.payload.decode("utf-8", "replace")
            reason = raw
            try:
                parsed = json.loads(raw)
                reason = parsed.get("reason", raw)
            except Exception:
                pass
            if reason == "push budget exhausted" and attempt < 4:
                time.sleep(0.025)
                continue
            return False, reason
        return False, "push budget exhausted"

    def push_ipc(self, msg_type, payload=b"", strings=(), timeout=REPLY_TIMEOUT):
        body = link.ipc_message(msg_type, payload, strings)
        return self._send_rx_and_wait_ack(body, timeout=timeout)

    def push_raw_frame(self, msg_type, mtext, timeout=REPLY_TIMEOUT):
        body = link.ipc_message_from_raw(msg_type, mtext)
        return self._send_rx_and_wait_ack(body, timeout=timeout)

    def push_struct(self, name, values=None, msg_type=None, strict=True, clamp_bounds=False):
        if msg_type is None:
            msg_type = link.req_struct_map().get(name)
            if msg_type is None:
                raise KeyError("no msg type for struct %s" % name)
        body = link.pack_struct(name, values, header=True, strict=strict, clamp_bounds=clamp_bounds)
        if len(body) < link.IPC_HEADER_BYTES:
            raise ValueError("pack_struct(%s) shorter than the 18B header" % name)
        return self.push_ipc(msg_type, body[link.IPC_HEADER_BYTES:])

    def drain_tx(self, settle=0.4, timeout=8.0):
        out = []
        deadline = time.time() + timeout
        idle_until = time.time() + settle
        while time.time() < deadline:
            frame = self._take_of_kind(link.KIND_TX_IPC)
            if frame is not None:
                out.append(_split_tx(frame.payload))
                idle_until = time.time() + settle
                continue
            if time.time() >= idle_until:
                break
            try:
                self._pump_once(0.1)
            except (socket.timeout, TimeoutError):
                pass
        return out

    def poll_tx_nonblocking(self):
        if self.sock is None:
            return []
        while True:
            try:
                ready, _, _ = select.select([self.sock], [], [], 0.0)
            except Exception:
                break
            if not ready:
                break
            try:
                self.sock.settimeout(0.0)
                data = self.sock.recv(65536)
            except BlockingIOError:
                break
            except OSError as exc:
                if getattr(exc, "winerror", None) in (10035,):
                    break
                raise SimDied("socket error: %s" % exc)
            finally:
                try:
                    self.sock.settimeout(REPLY_TIMEOUT)
                except Exception:
                    pass
            if not data:
                raise SimDied("bridge closed the connection")
            self.frames.extend(self.reader.feed(data))

        out = []
        while True:
            frame = self._take_of_kind(link.KIND_TX_IPC)
            if frame is None:
                break
            out.append(_split_tx(frame.payload))
        return out

    def close(self):
        try:
            if self.sock is not None:
                self.sock.close()
        except Exception:
            pass
        self.sock = None


class SimProc(_UibgTcpClient):
    """Simulator process manager + UIBG bridge client."""

    def __init__(self, exe, args, cwd=None, env=None, headless=False, config=None):
        super().__init__()
        self.exe = exe
        self.args = list(args)
        self.config = config or SimConfig()
        self.cwd = cwd or _UICODE_ROOT
        self.env = env
        self.headless = headless
        self.proc = None
        self._lines = []
        self._stderr = []
        self._lock = threading.Lock()
        self._stage_dir = None

    def _spawn(self, exe_path, env):
        self.port = None
        with self._lock:
            self._lines = []
        self._stderr = []
        kwargs = {}
        if os.name == "nt" and self.config.create_no_window:
            kwargs["creationflags"] = getattr(subprocess, "CREATE_NO_WINDOW", 0)
        self.proc = subprocess.Popen(
            [exe_path] + self.args,
            cwd=self.cwd, env=env,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            bufsize=1, universal_newlines=True, errors="replace",
            **kwargs,
        )
        for target in (self._drain, self._drain_err):
            thread = threading.Thread(target=target, name="simproc-io", daemon=True)
            thread.start()

    def _stage_exe_copy(self):
        stage_dir = tempfile.mkdtemp(prefix="bs_host_sim_stage_")
        self._stage_dir = stage_dir
        staged = os.path.join(stage_dir, os.path.basename(self.exe))
        shutil.copy2(self.exe, staged)
        source_dirs = [os.path.dirname(os.path.abspath(self.exe))] + list(self.config.dll_dirs)
        copied = set()
        for source_dir in source_dirs:
            if not source_dir or not os.path.isdir(source_dir):
                continue
            for name in os.listdir(source_dir):
                if not name.lower().endswith(".dll") or name in copied:
                    continue
                shutil.copy2(os.path.join(source_dir, name), os.path.join(stage_dir, name))
                copied.add(name)
        return staged

    def start(self, timeout=None):
        listen_pat = re.compile(LISTEN_RE)
        timeout = self.config.ready_timeout if timeout is None else float(timeout)
        dll_dirs = tuple(self.config.dll_dirs) + ((os.path.dirname(os.path.abspath(self.exe)),)
                                                  if self.exe else ())
        env = _build_sim_env(self.env, headless=self.headless, dll_dirs=dll_dirs)
        retried_stage = False
        self._spawn(self.exe, env)

        deadline = time.time() + timeout
        while time.time() < deadline:
            if self.proc.poll() is not None:
                rc = self.proc.returncode
                if (self.config.allow_stage_retry and not retried_stage
                        and rc in (3221225794, -1073741502)):
                    retried_stage = True
                    staged = self._stage_exe_copy()
                    stage_env = _build_sim_env(env, headless=self.headless,
                                               dll_dirs=(self._stage_dir,))
                    self._spawn(staged, stage_env)
                    continue
                detail = "simulator exited rc=%s before listen:\n%s" % (
                    rc, "\n".join((self.log_lines() + self.stderr_lines())[-20:]))
                if rc in (3221225794, -1073741502):
                    detail += ("\n0xC0000142 usually means a missing/incompatible DLL or a "
                               "blocked low-integrity image; package SDL2 and the complete "
                               "MinGW runtime beside the simulator.")
                raise SimDied(detail)
            with self._lock:
                for line in self._lines:
                    match = listen_pat.search(line)
                    if match:
                        self.port = int(match.group(2))
                        break
            if self.port:
                return self.port
            time.sleep(0.05)
        tail = "\n".join((self.log_lines() + self.stderr_lines())[-25:])
        if "cannot listen" in tail:
            raise HostUnavailable("bridge cannot listen on loopback (bind denied):\n" + tail)
        raise HostUnavailable("no listen line within %.1fs:\n%s" % (timeout, tail))

    def _drain(self):
        for line in self.proc.stdout:
            with self._lock:
                self._lines.append(line.rstrip("\r\n"))

    def _drain_err(self):
        for line in self.proc.stderr:
            with self._lock:
                self._stderr.append(line.rstrip("\r\n"))

    def start_and_connect(self):
        self.start()
        self.connect()
        if self.config.verify_hello:
            self.hello()
        return self

    @classmethod
    def connect_existing(cls, port, host="127.0.0.1", timeout=4.0):
        obj = cls(exe="", args=[])
        obj.port = int(port)
        obj.host = host
        return obj.connect(timeout=timeout, host=host)

    def log_lines(self, start=0):
        with self._lock:
            return list(self._lines[start:])

    def log_count(self):
        with self._lock:
            return len(self._lines)

    def stderr_lines(self, start=0):
        with self._lock:
            return list(self._stderr[start:])

    def wait_log(self, needle, timeout=5.0, start=0):
        deadline = time.time() + timeout
        while time.time() < deadline:
            for line in self.log_lines(start):
                if needle in line:
                    return line
            time.sleep(0.02)
        return None

    def errors(self):
        return [line for line in self.log_lines() + self.stderr_lines() if "[Error]" in line]

    def _terminate_process_tree(self):
        if self.proc is None or self.proc.poll() is not None:
            return
        if os.name == "nt":
            try:
                subprocess.run(
                    ["taskkill", "/PID", str(self.proc.pid), "/T", "/F"],
                    stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                    timeout=5.0, check=False,
                )
                return
            except Exception:
                pass
        try:
            self.proc.terminate()
        except Exception:
            pass

    def stop(self, graceful=True):
        if graceful and self.sock is not None:
            self.quit()
        self.close()
        if self.proc is not None and self.proc.poll() is None:
            try:
                self.proc.wait(timeout=self.config.shutdown_timeout)
            except Exception:
                self._terminate_process_tree()
                try:
                    self.proc.wait(timeout=self.config.terminate_timeout)
                except Exception:
                    try:
                        self.proc.kill()
                    except Exception:
                        pass
        if self._stage_dir:
            shutil.rmtree(self._stage_dir, ignore_errors=True)
            self._stage_dir = None

    def kill(self):
        self.close()
        self._terminate_process_tree()
        if self.proc is not None:
            try:
                self.proc.wait(timeout=self.config.terminate_timeout)
            except Exception:
                try:
                    self.proc.kill()
                except Exception:
                    pass
        if self._stage_dir:
            shutil.rmtree(self._stage_dir, ignore_errors=True)
            self._stage_dir = None


def _split_tx(payload):
    msg_type, _data_len, mtext = link.split_ipc_message(payload)
    return msg_type, mtext
