"""Product metadata and relocatable resource locations."""

from __future__ import annotations

import json
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .paths import app_root, internal_root, is_frozen, source_root, vendor_root


@dataclass(frozen=True)
class Product:
    key: str
    title: str
    simulator_name: str
    default_port: int
    canvas_width: int
    canvas_height: int
    default_launch_args: tuple[str, ...]
    wire_counts: tuple[int, int, int]

    @property
    def host_dir(self) -> Path:
        return vendor_root() / (self.key + "_host")

    @property
    def shared_host_dir(self) -> Path:
        return vendor_root() / "rg26c_host"

    @property
    def simulator_exe(self) -> Path:
        if is_frozen():
            return app_root() / "simulators" / self.key / "bin" / self.simulator_name
        return source_root() / "cmake-build" / "sim" / self.key / "Release" / "bin" / self.simulator_name

    @property
    def simulator_dir(self) -> Path:
        return self.simulator_exe.parent

    @property
    def asset_dir(self) -> Path:
        if is_frozen():
            # The simulator's default language path is
            # ui/products/<product>/lang relative to its working directory.
            # Keep that layout so IPC can still hot-reload language packs.
            return app_root() / "assets" / "ui" / "products" / self.key
        return source_root() / "ui" / "products" / self.key

    @property
    def fonts_dir(self) -> Path:
        return self.asset_dir / "fonts"

    @property
    def images_dir(self) -> Path:
        return self.asset_dir / "images"

    @property
    def lang_dir(self) -> Path:
        return self.asset_dir / "lang"

    @property
    def mock_thumbs_dir(self) -> Path:
        return self.asset_dir / "mock_thumbs"

    @property
    def baseline_dir(self) -> Path:
        if is_frozen():
            return app_root() / "baselines" / self.key
        return self.host_dir / "baseline"

    def simulator_args(self, port: int | None = None, headless: bool = True) -> list[str]:
        args = list(self.default_launch_args)
        args += ["-f", str(self.fonts_dir), "-i", str(self.images_dir)]
        # Do not pass -L: the simulator treats it as an explicit, immutable
        # language directory and would ignore later IPC hot-reload requests.
        args += ["--host-port", str(self.default_port if port is None else port)]
        return args


PRODUCTS: dict[str, Product] = {
    "bs7535": Product(
        key="bs7535",
        title="BS7535",
        simulator_name="bs7535UiAarch64V01c01Glibc.exe",
        default_port=29342,
        canvas_width=1280,
        canvas_height=1024,
        default_launch_args=("-W", "1280", "-H", "1024", "-l", "0"),
        wire_counts=(28, 72, 23),
    ),
    "rg26c": Product(
        key="rg26c",
        title="RG26C",
        simulator_name="rg26cUiAarch64V01c01Glibc.exe",
        default_port=29341,
        canvas_width=1024,
        canvas_height=768,
        default_launch_args=("-W", "1024", "-H", "768"),
        wire_counts=(26, 45, 9),
    ),
    "zk1756": Product(
        key="zk1756",
        title="ZK1756",
        simulator_name="zk1756lcUiAarch64V01c01Glibc.exe",
        default_port=29351,
        canvas_width=1024,
        canvas_height=768,
        default_launch_args=("-W", "1024", "-H", "768"),
        wire_counts=(23, 48, 19),
    ),
}


def get_product(key: str) -> Product:
    try:
        return PRODUCTS[key.lower()]
    except KeyError as exc:
        raise KeyError("unknown product %r (expected bs7535, rg26c, zk1756)" % key) from exc


def product_list() -> list[Product]:
    return [PRODUCTS[key] for key in ("bs7535", "rg26c", "zk1756")]


def load_config() -> dict[str, Any]:
    path = app_root() / "config" / "products.json"
    if not path.is_file():
        return {"version": 1, "products": {}}
    with path.open("r", encoding="utf-8") as stream:
        value = json.load(stream)
    if not isinstance(value, dict):
        raise ValueError("products.json must contain an object")
    return value


def config_for(product: Product) -> dict[str, Any]:
    return load_config().get("products", {}).get(product.key, {})
