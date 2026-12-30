"""Independent reconstruction of the Hits and Multi columns from seed-17 paths."""
import csv
from itertools import pairwise
from pathlib import Path
from run import maps, case


def audit(m):
    name = case(m, 17)
    with open(f'raw/{name}_d_0.csv') as f:
        counters = list(csv.DictReader(f))
    paths, expected = {}, {}
    hits = multi = 0
    with open(f'traces/{name}_d.txt') as trace, open(f'cases/{name}.ref') as ref:
        assert next(ref).split()[:3] == [m, '512', '100']
        endpoints = [tuple(map(int, next(ref).split())) for _ in range(512)]
        for z in range(101):
            deleted = {tuple(map(int, next(ref).split())) for _ in range(int(next(ref)))}
            for _ in range(int(next(ref))):
                q, size, *v = map(int, next(ref).split())
                assert len(v) == 2 * size
                expected[q] = list(zip(v[::2], v[1::2]))
            mark, step, count = next(trace).split()
            assert mark == '#' and int(step) == z and count == counters[z]['dirty']
            affected = set()
            for q, witnesses in paths.items():
                failed = [not deleted.isdisjoint(p) for p in witnesses]
                if any(failed):
                    affected.add(q)
                    runs = sum(b and not a for a, b in zip([False] + failed, failed))
                    multi += runs > 1
            hits += len(affected)
            updated = set()
            for _ in range(int(count)):
                i, *records = next(trace).split()
                q = int(i)
                assert q not in updated
                updated.add(q)
                paths[q] = []
                costs = []
                for record in records:
                    weight, *vertices = record.split(',')
                    costs.append(tuple(map(int, weight.split(':'))))
                    vertices = list(map(int, vertices))
                    assert (vertices[0], vertices[-1]) == endpoints[q]
                    edges = set(pairwise(vertices))
                    assert edges.isdisjoint(deleted)
                    paths[q].append(edges)
                assert costs == expected[q]
            assert updated == (affected if z else set(range(512)))
        assert not ref.read().strip() and not trace.read().strip()
    return m, hits, multi


with open('tables/witnesses.csv', 'w', newline='') as f:
    writer = csv.writer(f)
    writer.writerow(['map', 'hits', 'multi'])
    for network in maps:
        record = audit(network)
        writer.writerow(record)
        print('Witness check:', *record, flush=True)
