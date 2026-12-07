"""Dynamic product manifest discovery and TOML loader (zero external dependencies)."""

from __future__ import annotations

import json
import re
import tomllib
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .paths import app_root, data_root, internal_root, is_frozen, source_root, vendor_root

_BUILTIN_ORDER = ("bs7535", "rg26c", "zk1756")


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
    manifest: dict[str, Any]

    @property
    def host_dir(self) -> Path:
        return vendor_root() / (self.key + "_host")

    @property
    def shared_host_dir(self) -> Path:
        return vendor_root() / "rg26c_host"

    @property
    def asset_relpath(self) -> str:
        rel = (self.manifest.get("product") or {}).get("asset_relpath") or ("ui/products/" + self.key)
        return str(rel).strip("/")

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
            return app_root() / "assets" / Path(self.asset_relpath)
        return source_root() / Path(self.asset_relpath)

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

    @property
    def capabilities(self) -> tuple[str, ...]:
        return tuple((self.manifest.get("capabilities") or {}).get("enabled") or ())

    @property
    def resolutions(self) -> list[dict[str, Any]]:
        return list(self.manifest.get("resolutions") or [{
            "id": 0, "label": f"{self.canvas_width}x{self.canvas_height}",
            "width": self.canvas_width, "height": self.canvas_height,
            "fb_width": self.canvas_width, "fb_height": self.canvas_height, "framed": False,
        }])

    @property
    def languages(self) -> list[dict[str, Any]]:
        return list(self.manifest.get("languages") or [
            {"id": 0, "code": "zh", "label": "中文", "rtl": False},
            {"id": 1, "code": "en", "label": "English", "rtl": False},
        ])

    def simulator_args(self, port: int | None = None, headless: bool = True) -> list[str]:
        args = list(self.default_launch_args)
        args += ["-f", str(self.fonts_dir), "-i", str(self.images_dir)]
        args += ["--host-port", str(self.default_port if port is None else port)]
        return args


def _manifest_roots() -> list[Path]:
    roots: list[Path] = []
    if is_frozen():
        roots.append(internal_root() / "unified_host" / "products")
        roots.append(app_root() / "config" / "products")
    else:
        roots.append(Path(__file__).resolve().parent / "products")
    roots.append(data_root() / "products")
    return roots


def user_products_dir() -> Path:
    if is_frozen():
        return app_root() / "config" / "products"
    return Path(__file__).resolve().parent / "products"


def load_manifest_file(path: Path) -> Product:
    raw = tomllib.loads(path.read_text(encoding="utf-8"))
    prod = raw.get("product") or {}
    key = str(prod.get("id") or path.parent.name).strip().lower()
    if not key:
        raise ValueError(f"manifest {path} missing product.id")
    res_list = list(raw.get("resolutions") or [])
    first_res = res_list[0] if res_list else {}
    cw = int(first_res.get("width", 1024))
    ch = int(first_res.get("height", 768))
    launch = raw.get("launch") or {}
    launch_args = ["-W", str(cw), "-H", str(ch)]
    if "default_language" in launch:
        launch_args += ["-l", str(int(launch["default_language"]))]
    defaults = raw.get("defaults") or {}
    wc = list(defaults.get("wire_counts") or [0, 0, 0])
    while len(wc) < 3:
        wc.append(0)
    return Product(
        key=key,
        title=str(prod.get("title") or key.upper()),
        simulator_name=str(prod.get("simulator_exe") or f"{key}UiAarch64V01c01Glibc.exe"),
        default_port=int(prod.get("default_port", 29341)),
        canvas_width=cw,
        canvas_height=ch,
        default_launch_args=tuple(launch_args),
        wire_counts=(int(wc[0]), int(wc[1]), int(wc[2])),
        manifest=raw,
    )


def discover_products(extra_dirs: list[Path] | None = None) -> dict[str, Product]:
    discovered: dict[str, Product] = {}
    search_roots = list(_manifest_roots()) + list(extra_dirs or [])
    for root in search_roots:
        if not root.is_dir():
            continue
        for sub in sorted(root.iterdir()):
            manifest = sub / "product.toml"
            if manifest.is_file():
                product = load_manifest_file(manifest)
                discovered[product.key] = product
    return discovered


PRODUCTS: dict[str, Product] = discover_products()


def reload_products(extra_dirs: list[Path] | None = None) -> dict[str, Product]:
    PRODUCTS.clear()
    PRODUCTS.update(discover_products(extra_dirs=extra_dirs))
    return PRODUCTS


def get_product(key: str) -> Product:
    k = str(key).lower()
    if k not in PRODUCTS:
        reload_products()
    if k in PRODUCTS:
        return PRODUCTS[k]
    raise KeyError("unknown product %r (known: %s)" % (key, ", ".join(sorted(PRODUCTS))))


def product_list() -> list[Product]:
    if not PRODUCTS:
        reload_products()
    ordered = [PRODUCTS[k] for k in _BUILTIN_ORDER if k in PRODUCTS]
    others = [PRODUCTS[k] for k in sorted(PRODUCTS) if k not in _BUILTIN_ORDER]
    return ordered + others


def render_product_toml(
    product_id: str,
    title: str,
    simulator_exe: str,
    default_port: int,
    resolutions: list[dict[str, Any]],
    key_scheme: str,
    languages: list[dict[str, Any]],
    capabilities: list[str],
    geo_profile: str = "generic",
) -> str:
    pid = re.sub(r"[^a-z0-9_-]", "_", product_id.strip().lower())
    caps = list(capabilities or ["power_sd", "system_ui", "selftest_dialogs"])
    invert = key_scheme == "four_key_inverted"
    has_esc = key_scheme != "three_key"

    lines = [
        "[product]",
        f'id = "{pid}"',
        f'title = "{title}"',
        f'simulator_exe = "{simulator_exe}"',
        f"default_port = {int(default_port)}",
        f'asset_relpath = "ui/products/{pid}"',
        'description = "自定义 9341 协议产品清单"',
        "",
    ]
    for idx, res in enumerate(resolutions):
        lines += [
            "[[resolutions]]",
            f"id = {idx}",
            f'label = "{res["label"]}"',
            f'width = {int(res["width"])}',
            f'height = {int(res["height"])}',
            f'fb_width = {int(res.get("fb_width", res["width"]))}',
            f'fb_height = {int(res.get("fb_height", res["height"]))}',
            f'framed = {"true" if res.get("framed") else "false"}',
            "",
        ]
    lines += [
        "[launch]",
        "default_language = 0",
        "default_first_screen = 0",
        "supports_playback_view = true",
        "default_playback_view = 1",
        "startup_snapshot = true",
        f'startup_reticle_overall = {"true" if "reticle" in caps else "false"}',
        'in_menu_widget = "check"',
        "",
        "[input]",
        f'scheme = "{key_scheme}"',
        f'has_esc = {"true" if has_esc else "false"}',
        f'has_close_all = {"true" if has_esc else "false"}',
        f'invert_up_down = {"true" if invert else "false"}',
        'up_label = "▲ UP(下移/+1)"' if invert else 'up_label = "▲ UP"',
        'down_label = "▼ DOWN(上移/-1)"' if invert else 'down_label = "▼ DOWN"',
        'enter_label = "⏎ ENTER"',
        'esc_id = "remote_escape"' if has_esc else 'esc_id = "remote_close_menu"',
        'esc_label = "ESC 退回"' if has_esc else 'esc_label = "关菜单"',
        'close_all_id = "remote_close_all"' if has_esc else 'close_all_id = ""',
        'close_all_label = "关全部菜单"' if has_esc else 'close_all_label = ""',
        "up_code = 0",
        "down_code = 1",
        "enter_code = 4",
        "key_event = 1",
        "",
    ]
    for idx, lang in enumerate(languages):
        lines += [
            "[[languages]]",
            f"id = {idx}",
            f'code = "{lang["code"]}"',
            f'label = "{lang["label"]}"',
            f'rtl = {"true" if lang.get("rtl") else "false"}',
            "",
        ]
    lines += [
        "[capabilities]",
        "enabled = [",
        *[f'  "{cap}",' for cap in caps],
        "]",
        "",
        "[defaults]",
        f'version_str = "{pid.upper()}_V1.0.0"',
        f'wifi_ssid = "{pid.upper()}_AP"',
        'wifi_password = "12345678"',
        'wifi_url = "rtsp://192.168.1.1/live"',
        "zoom_step = 1.0",
        "zoom_max = 8.0",
        "pseudo_color_count = 8",
        "selftest_count = 7",
        f'reticle_guns = {10 if "reticle" in caps else 0}',
        "wire_counts = [26, 48, 19]",
        "",
        "[defaults.device_ability]",
        f'wifiCount = {1 if "wireless" in caps else 0}',
        f'compassCount = {1 if "compass" in caps else 0}',
        f'gnssCount = {1 if "gnss" in caps else 0}',
        f'rangeFinderCount = {1 if "lrf" in caps else 0}',
        f'panTiltCount = {1 if "ptz" in caps else 0}',
        "",
        "[defaults.state]",
        "battery_percent = 85",
        "battery_display_mode = 1",
        "sd_percent = 45",
        "sd_avail_gb = 32.0",
        "ext_power = 0",
        "",
        "[geo]",
        f'profile = "{geo_profile}"',
        "",
        "[coverage]",
        'notifications = ["MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO", "MSG_4_NOTIFY_RESOURCE_PATH_INFO", "MSG_4_NOTIFY_KEY_EVENT_INFO", "MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO", "MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO"]',
        'requests = ["MSG_4_REQ_RES_GET_VERSION_INFO", "MSG_4_REQ_RES_GET_WIFI_INFO", "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]',
        'responses = ["MSG_4_REQ_RES_GET_VERSION_INFO", "MSG_4_REQ_RES_GET_WIFI_INFO", "MSG_4_REQ_RES_GET_MEDIA_FILE_LIST"]',
        "",
    ]
    return "\n".join(lines)


def write_product_manifest(product_id: str, toml_text: str, target_root: Path | None = None) -> Path:
    pid = re.sub(r"[^a-z0-9_-]", "_", product_id.strip().lower())
    root = target_root or user_products_dir()
    out_path = root / pid / "product.toml"
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(toml_text, encoding="utf-8")
    reload_products([root] if target_root else None)
    return out_path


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
