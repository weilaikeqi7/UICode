from __future__ import annotations

import argparse
import sys

from .products import product_list


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description="BS7535/RG26C/ZK1756 unified Windows host")
    parser.add_argument("--worker", action="store_true", help=argparse.SUPPRESS)
    parser.add_argument("--product", choices=[product.key for product in product_list()])
    parser.add_argument("--selftest", action="store_true", help="run offline checks without opening Qt")
    parser.add_argument("--suite", action="store_true", help="run simulator-backed suites without opening Qt")
    parser.add_argument("--all", action="store_true", help="with --selftest/--suite, run every product")
    args = parser.parse_args(argv)

    if args.worker:
        if not args.product:
            parser.error("--worker requires --product")
        from .worker import worker_main
        return worker_main(args.product)

    if args.selftest or args.suite:
        from .worker import headless_selftest
        products = [product.key for product in product_list()] if args.all else [args.product or "bs7535"]
        return headless_selftest(products, with_simulator=args.suite)

    from .app import gui_main
    return gui_main(args.product)


if __name__ == "__main__":
    sys.exit(main())
