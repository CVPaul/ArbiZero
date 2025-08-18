#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Triangular Arbitrage Scanner (Binance Spot, Depth-Aware)

- Start/End currency: USDC (assumes 0 taker fee on USDC pairs; configurable)
- Cycle 1: USDC -> A via AUSDC (buy A) -> USDT via AUSDT (sell A) -> USDC via USDTUSDC or USDCUSDT
- Cycle 2: USDC -> USDT via USDCUSDT or USDTUSDC -> A via AUSDT (buy A) -> USDC via AUSDC (sell A)
- Uses full order book consumption to estimate *executable* PnL for a given notional.

DISCLAIMER:
This is a research/education script. Use at your own risk. Obey exchange ToS and rate limits.
"""

import time
import math
import threading
from concurrent.futures import ThreadPoolExecutor, as_completed
from typing import Dict, List, Tuple, Optional

import requests

BASE_URL = "https://api.binance.com"

# ------------------ Config ------------------
START_USDC = 1_000.0        # Starting notional per test cycle
MIN_PROFIT_USD = 1.0        # Minimum absolute profit in USDC to print
MIN_PROFIT_PCT = 0.0005     # 0.05% minimum edge
DEPTH_LIMIT = 100           # depth levels to fetch
SCAN_INTERVAL_SEC = 2.0     # loop sleep
MAX_WORKERS = 16            # HTTP concurrency
MAX_CANDIDATES = 80         # limit how many bases to scan per iteration (best by volume)
TAKER_FEE = 0.001           # default taker fee (0.1%); overridden by zero-fee rules below
ZERO_FEE_USDC = True        # set taker fee = 0 when the *symbol* has USDC in base or quote
TIMEOUT = (3.0, 5.0)        # (connect, read) timeouts

# If you know Binance promo symbols explicitly, list here to force 0 fee.
EXPLICIT_ZERO_FEE_SYMBOLS = set()

# --------------------------------------------

session = requests.Session()
session.headers.update({"User-Agent": "tri-arb-depth-scanner/1.0"})

def http_get(path: str, params: Dict = None) -> dict:
    url = f"{BASE_URL}{path}"
    r = session.get(url, params=params, timeout=TIMEOUT)
    r.raise_for_status()
    return r.json()

def get_exchange_info():
    data = http_get("/api/v3/exchangeInfo")
    symbols = []
    for s in data["symbols"]:
        if s["status"] != "TRADING":
            continue
        base = s["baseAsset"]
        quote = s["quoteAsset"]
        sym = s["symbol"]
        symbols.append((sym, base, quote))
    return symbols

def get_24h_all() -> List[dict]:
    return http_get("/api/v3/ticker/24hr")

def depth(symbol: str, limit: int = DEPTH_LIMIT) -> dict:
    return http_get("/api/v3/depth", params={"symbol": symbol, "limit": limit})

def fee_for_symbol(symbol: str) -> float:
    if symbol in EXPLICIT_ZERO_FEE_SYMBOLS:
        return 0.0
    if ZERO_FEE_USDC and ("USDC" in symbol):
        return 0.0
    return TAKER_FEE

# -------- Orderbook consumption helpers --------
def consume_asks_buy_base_with_quote(quote_amount: float, asks: List[List[str]], fee_rate: float) -> float:
    """
    Market BUY base using quote.
    asks: [[price, qty], ...] where you pay price*qty quote to receive qty base.
    Returns base_received after taker fee (charged on received base).
    """
    remaining_quote = quote_amount
    base_received = 0.0
    for px_str, qty_str in asks:
        px = float(px_str); qty = float(qty_str)
        level_quote = px * qty
        if level_quote <= remaining_quote + 1e-18:
            # take full level
            base_received += qty
            remaining_quote -= level_quote
        else:
            # partial at this level
            take_base = remaining_quote / px
            base_received += take_base
            remaining_quote = 0.0
            break
        if remaining_quote <= 1e-18:
            break
    if remaining_quote > 1e-9:
        # not enough liquidity
        return 0.0
    # fee on the filled amount (taker fee charged on the received asset for BUY on Binance)
    base_after_fee = base_received * (1.0 - fee_rate)
    return base_after_fee

def consume_bids_sell_base_for_quote(base_amount: float, bids: List[List[str]], fee_rate: float) -> float:
    """
    Market SELL base into quote.
    bids: [[price, qty], ...] where you receive price*qty quote for selling qty base.
    Fee charged on the received quote for SELL.
    Returns quote_received after fee.
    """
    remaining_base = base_amount
    quote_received = 0.0
    for px_str, qty_str in bids:
        px = float(px_str); qty = float(qty_str)
        if qty <= remaining_base + 1e-18:
            quote_received += px * qty
            remaining_base -= qty
        else:
            quote_received += px * remaining_base
            remaining_base = 0.0
            break
        if remaining_base <= 1e-18:
            break
    if remaining_base > 1e-9:
        # not enough liquidity
        return 0.0
    quote_after_fee = quote_received * (1.0 - fee_rate)
    return quote_after_fee

# -------- Core simulation per base asset --------
def simulate_cycle1(base_asset: str, books: Dict[str, dict], start_usdc: float) -> Tuple[float, List[str]]:
    """
    Cycle 1: USDC -> A via AUSDC (asks), A -> USDT via AUSDT (bids), USDT -> USDC via {USDTUSDC | USDCUSDT}
    Returns (final_usdc, steps)
    """
    sym_usdc = f"{base_asset}USDC"
    sym_usdt = f"{base_asset}USDT"
    # step 1: buy A with USDC using asks of AUSDC
    fee1 = fee_for_symbol(sym_usdc)
    ob1 = books.get(sym_usdc)
    if not ob1: return (0.0, [])
    a_amount = consume_asks_buy_base_with_quote(start_usdc, ob1["asks"], fee1)
    if a_amount <= 0.0: return (0.0, [])

    # step 2: sell A for USDT using bids of AUSDT
    fee2 = fee_for_symbol(sym_usdt)
    ob2 = books.get(sym_usdt)
    if not ob2: return (0.0, [])
    usdt_amount = consume_bids_sell_base_for_quote(a_amount, ob2["bids"], fee2)
    if usdt_amount <= 0.0: return (0.0, [])

    # step 3: convert USDT -> USDC via bids of USDTUSDC or USDCUSDT
    # Prefer the one with available book
    sym3 = None
    ob3 = books.get("USDTUSDC")
    if ob3 is not None:
        fee3 = fee_for_symbol("USDTUSDC")
        final_usdc = consume_bids_sell_base_for_quote(usdt_amount, ob3["bids"], fee3)
        sym3 = "USDTUSDC"
    else:
        ob3 = books.get("USDCUSDT")
        if ob3 is None:
            return (0.0, [])
        # When selling USDT for USDC on USDCUSDT, we're *buying* USDC with USDT (we are selling quote).
        # Easier: invert by using asks of USDCUSDT to spend USDT and receive USDC.
        fee3 = fee_for_symbol("USDCUSDT")
        # convert: market BUY USDC with USDT on USDCUSDT => consume asks
        final_usdc = consume_asks_buy_base_with_quote(usdt_amount, ob3["asks"], fee3)
        sym3 = "USDCUSDT"

    return (final_usdc, [f"BUY {base_asset} on {sym_usdc}", f"SELL {base_asset} on {sym_usdt}", f"USDT->USDC via {sym3}"])

def simulate_cycle2(base_asset: str, books: Dict[str, dict], start_usdc: float) -> Tuple[float, List[str]]:
    """
    Cycle 2: USDC -> USDT via {USDCUSDT | USDTUSDC}, USDT -> A via AUSDT (asks), A -> USDC via AUSDC (bids)
    """
    # step 1: USDC -> USDT
    sym1 = None
    ob1 = books.get("USDCUSDT")
    if ob1 is not None:
        fee1 = fee_for_symbol("USDCUSDT")
        # SELL USDC for USDT on USDCUSDT => consume bids to receive USDT (quote)
        usdt_amount = consume_bids_sell_base_for_quote(start_usdc, ob1["bids"], fee1)
        sym1 = "USDCUSDT"
    else:
        ob1 = books.get("USDTUSDC")
        if ob1 is None:
            return (0.0, [])
        fee1 = fee_for_symbol("USDTUSDC")
        # BUY USDT with USDC on USDTUSDC => consume asks with quote=USDC to receive base=USDT
        # But our helper consumes quote to get base already, so this fits.
        usdt_amount = consume_asks_buy_base_with_quote(start_usdc, ob1["asks"], fee1)
        sym1 = "USDTUSDC"

    if usdt_amount <= 0.0: return (0.0, [])

    # step 2: BUY A with USDT (asks of AUSDT)
    sym_usdt = f"{base_asset}USDT"
    ob2 = books.get(sym_usdt)
    if not ob2: return (0.0, [])
    fee2 = fee_for_symbol(sym_usdt)
    a_amount = consume_asks_buy_base_with_quote(usdt_amount, ob2["asks"], fee2)
    if a_amount <= 0.0: return (0.0, [])

    # step 3: SELL A for USDC (bids of AUSDC)
    sym_usdc = f"{base_asset}USDC"
    ob3 = books.get(sym_usdc)
    if not ob3: return (0.0, [])
    fee3 = fee_for_symbol(sym_usdc)
    final_usdc = consume_bids_sell_base_for_quote(a_amount, ob3["bids"], fee3)
    if final_usdc <= 0.0: return (0.0, [])

    return (final_usdc, [f"USDC->USDT via {sym1}", f"BUY {base_asset} on {sym_usdt}", f"SELL {base_asset} on {sym_usdc}"])

# -------- Candidate building --------
def build_candidates(exchange_symbols: List[Tuple[str, str, str]]) -> Tuple[List[str], Dict[str, Tuple[str,str]]]:
    """
    Returns:
      bases: list of base assets that have both AUSDC and AUSDT markets.
      map_sym: mapping symbol -> (base, quote)
    """
    map_sym = {}
    usdc_set = set()
    usdt_set = set()
    for sym, base, quote in exchange_symbols:
        map_sym[sym] = (base, quote)
        if quote == "USDC":
            usdc_set.add(base)
        if quote == "USDT":
            usdt_set.add(base)
    bases = sorted(list(usdc_set & usdt_set))
    return bases, map_sym

def rank_bases_by_volume(bases: List[str]) -> List[str]:
    # Use 24h tickers to estimate which bases are active (sum of AUSDC and AUSDT quote volumes)
    tickers = get_24h_all()
    price_by_sym = {}
    quote_vol_by_sym = {}
    for t in tickers:
        sym = t.get("symbol")
        qv = float(t.get("quoteVolume", "0"))
        quote_vol_by_sym[sym] = qv
    scored = []
    for base in bases:
        v = quote_vol_by_sym.get(f"{base}USDC", 0.0) + quote_vol_by_sym.get(f"{base}USDT", 0.0)
        scored.append((v, base))
    scored.sort(reverse=True)
    return [b for _, b in scored]

# -------- Depth fetch orchestration --------
def fetch_books_for_base(base: str) -> Dict[str, dict]:
    needed = [f"{base}USDC", f"{base}USDT", "USDTUSDC", "USDCUSDT"]
    books = {}
    for sym in needed:
        try:
            books[sym] = depth(sym, DEPTH_LIMIT)
        except requests.HTTPError as e:
            # symbol may not exist (e.g., only one of USDCUSDT/USDTUSDC exists)
            books[sym] = None
        except Exception:
            books[sym] = None
    return books

def scan_once(bases: List[str]) -> List[dict]:
    results = []
    # parallel fetch depth for each base
    with ThreadPoolExecutor(max_workers=MAX_WORKERS) as ex:
        fut_to_base = {ex.submit(fetch_books_for_base, b): b for b in bases}
        for fut in as_completed(fut_to_base):
            base = fut_to_base[fut]
            try:
                books = fut.result()
            except Exception as e:
                continue

            # skip if missing core books
            if not books.get(f"{base}USDC") or not books.get(f"{base}USDT"):
                continue
            if (books.get("USDTUSDC") is None) and (books.get("USDCUSDT") is None):
                continue

            # simulate both cycles
            final1, steps1 = simulate_cycle1(base, books, START_USDC)
            final2, steps2 = simulate_cycle2(base, books, START_USDC)

            for final, steps, cycle_name in [(final1, steps1, "C1"), (final2, steps2, "C2")]:
                if final <= 0.0:
                    continue
                profit = final - START_USDC
                pct = profit / START_USDC
                if profit >= MIN_PROFIT_USD and pct >= MIN_PROFIT_PCT:
                    best_px = {
                        "base": base,
                        "cycle": cycle_name,
                        "profit_usd": round(profit, 7),
                        "profit_pct": round(pct * 100, 4),
                        "final_usdc": round(final, 6),
                        "steps": steps,
                        "start_usdc": START_USDC,
                    }
                    results.append(best_px)
    results.sort(key=lambda x: (-x["profit_usd"], -x["profit_pct"]))
    return results

def main():
    print("Fetching exchange info...")
    exch = get_exchange_info()
    bases, _ = build_candidates(exch)
    if not bases:
        print("No bases with both USDC/USDT markets found.")
        return
    print(f"Found {len(bases)} base assets with AUSDC and AUSDT markets.")

    ranked = rank_bases_by_volume(bases)
    print(f"Scanning top {min(len(ranked), MAX_CANDIDATES)} by 24h quote volume...")

    while True:
        scan_bases = ranked[:MAX_CANDIDATES]
        t0 = time.time()
        results = scan_once(scan_bases)
        dt = time.time() - t0

        if results:
            print(f"\n=== Opportunities (dt={dt:.2f}s, start={START_USDC} USDC) ===")
            for r in results[:10]:
                steps_str = " -> ".join(r["steps"])
                print(f"[{r['cycle']}] {r['base']}: +{r['profit_usd']:.4f} USDC ({r['profit_pct']:.3f}%), "
                      f"final={r['final_usdc']:.6f} | {steps_str}")
        else:
            print(f"No edge >= {MIN_PROFIT_USD} USDC & {MIN_PROFIT_PCT*100:.3f}% | scanned={len(scan_bases)} | dt={dt:.2f}s")

        time.sleep(SCAN_INTERVAL_SEC)

if __name__ == "__main__":
    main()
