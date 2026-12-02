"""Сравнить завершённые круги штатного цикла по результатам контроля и ценам."""
from decimal import Decimal
from pathlib import Path
import re
import sys


def metrics(directory):
    scores = {}
    for stem in ("fighter", "team"):
        if (directory / (stem + ".done")).is_file():
            best = (directory / (stem + ".bin.best")).read_text().split()[0]
            scores[stem] = Decimal(best) * 100
    lines = (directory / "builder.log").read_text().splitlines()
    control = next(line for line in reversed(lines) if "контроль (3000 сборок)" in line)
    for side in ("A", "B"):
        match = re.search(side + r": против случайного ([\d.]+)%", control)
        scores[side] = Decimal(match[1])
    if "fighter" not in scores or any(not 0 <= v <= 100 for v in scores.values()):
        raise ValueError(f"Некорректный контроль в {directory}")
    prices = {}
    for line in (directory / "prices.tsv").read_text().splitlines():
        value, name = line.split("\t", 1)
        if name in prices:
            raise ValueError(f"Повтор атома {name}")
        prices[name] = Decimal(value)
    if not prices or any(not v.is_finite() or v <= 0 for v in prices.values()):
        raise ValueError(f"Некорректные цены в {directory}")
    return scores, prices


def check(run, last):
    previous = None
    streak = 0
    detail = "исходный контроль"
    for number in range(max(1, last - 3), last + 1):
        directory = run / f"round-{number}"
        # Перенесённый первый круг содержит готовые веса и цены, без контрольных журналов.
        if number == 1 and not (directory / "fighter.log").exists():
            continue
        scores, prices = metrics(directory)
        if previous:
            old_scores, old_prices = previous
            if prices.keys() != old_prices.keys():
                raise ValueError("Разный состав таблиц цен")
            stable = sum(abs(v - old_prices[k]) <= old_prices[k] * Decimal("0.05")
                         for k, v in prices.items())
            deltas = {k: abs(v - old_scores[k]) for k, v in scores.items() if k in old_scores}
            quiet = (scores.keys() == old_scores.keys() and max(deltas.values()) <= Decimal("0.5")
                     and stable * 10 >= len(prices) * 9)
            streak = streak + 1 if quiet else 0
            detail = ", ".join(f"{k} {v:.2f} п.п." for k, v in deltas.items())
            detail += f", цен в пределах 5%: {stable}/{len(prices)}"
        previous = scores, prices
    print(f"{streak}/3 — {detail}")
    return streak


if __name__ == "__main__":
    check(Path(sys.argv[1]), int(sys.argv[2]))
