"""Deterministic virtual sensor node for the existing FastAPI endpoint."""
import argparse
import random
import time
from collections import deque
import requests

SCENARIOS = {
    "normal": (4.0, 0.4, 55.0),
    "warm": (8.0, 1.2, 65.0),
    "cold-chain-break": (4.0, 2.2, 75.0),
}

def make_reading(history, scenario, tick, rng):
    baseline, noise, humidity = SCENARIOS[scenario]
    excursion = max(0, tick - 4) * 0.8 if scenario == "cold-chain-break" else 0
    history.append(round(baseline + excursion + rng.uniform(-noise, noise), 2))
    while len(history) < 5:
        history.appendleft(history[0])
    return {
        "variety": "Banana",
        "shelf": "SIM-ESP32-01",
        "ph": round(4.8 + rng.uniform(-0.08, 0.08), 2),
        "moisture": round(max(0.0, min(1.0, humidity / 100 + rng.uniform(-0.03, 0.03))), 3),
        "temperatures": list(history),
    }

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--url", default="http://127.0.0.1:8000")
    parser.add_argument("--scenario", choices=SCENARIOS, default="normal")
    parser.add_argument("--count", type=int, default=30, help="0 means continuous")
    parser.add_argument("--interval", type=float, default=2.0)
    parser.add_argument("--seed", type=int, default=42)
    args = parser.parse_args()
    if args.count < 0 or args.interval <= 0:
        parser.error("--count must be >= 0 and --interval must be > 0")
    history, rng, tick = deque(maxlen=5), random.Random(args.seed), 0
    print(f"Virtual node {args.scenario} -> {args.url}/api/predict")
    try:
        while args.count == 0 or tick < args.count:
            tick += 1
            payload = make_reading(history, args.scenario, tick, rng)
            try:
                response = requests.post(args.url.rstrip("/") + "/api/predict", json=payload, timeout=8)
                response.raise_for_status()
                result = response.json()
                print(f"#{tick:03d} T={payload['temperatures'][-1]:.2f} C "
                      f"RH-proxy={payload['moisture']:.2f} "
                      f"prediction={result.get('predicted_days', 'n/a')} days "
                      f"status={result.get('status', 'unknown')} "
                      f"source={result.get('data_source', 'unknown')}")
            except requests.RequestException as exc:
                print(f"API request failed: {exc}")
                raise SystemExit(1) from exc
            time.sleep(args.interval)
    except KeyboardInterrupt:
        print("\nSimulation stopped.")

if __name__ == "__main__":
    main()
