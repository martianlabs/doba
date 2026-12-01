<a name="benchmarks"></a>

# Benchmarks


[Back to doba](../../../README.md#okay-how-fast)

**The Scaleway run, in full.** The README shows the highlights. Here are the
ranking, every measured workload, and the context behind the numbers.

[Overall](#overall) / [Baseline](#baseline) / [Pipelined](#pipelined) /
[Limited connections](#limited-conn) / [Latency 10k](#latency-10k) /
[Latency 1m](#latency-1m) / [Latency 500k, 8 CPUs](#latency-500k-8cpu) /
[Async](#async) / [JSON compression](#json-comp) / [JSON TLS](#json-tls) /
[8 Gbit](#8gbit) / [Static TLS](#static-tls) / [RAM](#memory)

Big throughput numbers are fun. Waiting for a response isn't. Let's look at both.

Measured on **Scaleway, 2026-11-10**, using the official HttpArena suite:
native **gcannon** and **wrk**, with **zrk** and servers in Docker, following
upstream CPU affinity and host tuning. **RUNS=3**. Results are selected by
upstream from its repetitions, not averaged across runs.
The campaign's reference-model verification is **incomplete**; these are
local results, not the published HttpArena leaderboard.

Every chart shows the **same top 15 from the overall ranking**, ordered by each
test's metric. Scores retain normalization across all **21 measured servers**.
The total includes eight scored profiles and the upstream completeness factor;
**pipelined**, **latency-500k-8cpu** and **static-tls** are reference-only profiles.
Failed and skipped measurements are shown explicitly; they are not measured zeroes.

The test machine uses an **AMD EPYC 8534P at 2.30 GHz**
(**64 cores / 128 threads**), **576 GiB of DDR5 RAM** and
**2 x 3.84 TB NVMe** storage. It provides a **25 Gbps private network**
and a **1 Gbps public connection**, upgradable to **25 Gbps**.

<a name="overall"></a>

![HttpArena overall top 15: total points including completeness; higher is better.](../../../resources/benchmarks/benchmark-overall-dark.svg)





<a name="baseline"></a>

![HttpArena baseline: selected requests per second; higher is better.](../../../resources/benchmarks/benchmark-baseline-dark.svg)





<a name="pipelined"></a>

![HttpArena pipelined: selected requests per second; higher is better.](../../../resources/benchmarks/benchmark-pipelined-dark.svg)





<a name="limited-conn"></a>

![HttpArena limited-conn: selected requests per second; higher is better.](../../../resources/benchmarks/benchmark-limited-conn-dark.svg)





<a name="latency-10k"></a>

![HttpArena latency-10k: upstream fixed-rate score, p99 latency, achieved rate and status.](../../../resources/benchmarks/benchmark-latency-10k-dark.svg)





<a name="latency-1m"></a>

![HttpArena latency-1m: upstream fixed-rate score, p99 latency, achieved rate and status.](../../../resources/benchmarks/benchmark-latency-1m-dark.svg)





<a name="latency-500k-8cpu"></a>

![HttpArena latency-500k-8cpu: upstream fixed-rate score, p99 latency, achieved rate and status.](../../../resources/benchmarks/benchmark-latency-500k-8cpu-dark.svg)





<a name="async"></a>

![HttpArena async: selected requests per second; higher is better.](../../../resources/benchmarks/benchmark-async-dark.svg)





<a name="json-comp"></a>

![HttpArena json-comp: compression-adjusted requests per second; higher is better.](../../../resources/benchmarks/benchmark-json-comp-dark.svg)





<a name="json-tls"></a>

![HttpArena json-tls: selected requests per second; higher is better.](../../../resources/benchmarks/benchmark-json-tls-dark.svg)





<a name="8gbit"></a>

![HttpArena 8gbit: upstream fixed-rate score, p99 latency, achieved rate and status.](../../../resources/benchmarks/benchmark-8gbit-dark.svg)





<a name="static-tls"></a>

![HttpArena static-tls: selected requests per second; higher is better.](../../../resources/benchmarks/benchmark-static-tls-dark.svg)





<a name="memory"></a>

**What about RAM?** These charts show the **sampled peak of container memory**
from each upstream-selected repetition. They use the same overall top 15,
with **solid horizontal bars on a linear scale from zero** and the original
values and units. Each workload uses its own axis range.
Lower is better; memory alone does not measure throughput efficiency.

Rows run from lowest to highest RAM. JSON compression has separate panels
for **4,096 and 16,384 connections**, both ordered by the 4,096-connection
measurement. Both panels share the same scale; their memory values are not
averaged.

The original selected-result JSON also records RAM for the latency and
8 Gbit tests, although their console tables omit it. Those charts include
**achieved rate and status**: rate-penalized runs handled less traffic.
All source values are preserved in the complete parsed data linked below.

[Baseline](#memory-baseline) / [Pipelined](#memory-pipelined) / [Limited connections](#memory-limited-conn) / [Latency 10k](#memory-latency-10k) / [Latency 1m](#memory-latency-1m) / [Latency 500k, 8 CPUs](#memory-latency-500k-8cpu) / [Async](#memory-async) / [JSON compression](#memory-json-comp) / [JSON TLS](#memory-json-tls) / [8 Gbit](#memory-8gbit) / [Static TLS](#memory-static-tls)

<a name="memory-baseline"></a>

![HttpArena baseline: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels.](../../../resources/benchmarks/benchmark-memory-baseline-dark.svg)





<a name="memory-pipelined"></a>

![HttpArena pipelined: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels.](../../../resources/benchmarks/benchmark-memory-pipelined-dark.svg)





<a name="memory-limited-conn"></a>

![HttpArena limited-conn: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels.](../../../resources/benchmarks/benchmark-memory-limited-conn-dark.svg)





<a name="memory-latency-10k"></a>

![HttpArena latency-10k: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels. Achieved rate and measurement status are shown alongside RAM.](../../../resources/benchmarks/benchmark-memory-latency-10k-dark.svg)





<a name="memory-latency-1m"></a>

![HttpArena latency-1m: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels. Achieved rate and measurement status are shown alongside RAM.](../../../resources/benchmarks/benchmark-memory-latency-1m-dark.svg)





<a name="memory-latency-500k-8cpu"></a>

![HttpArena latency-500k-8cpu: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels. Achieved rate and measurement status are shown alongside RAM.](../../../resources/benchmarks/benchmark-memory-latency-500k-8cpu-dark.svg)





<a name="memory-async"></a>

![HttpArena async: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels.](../../../resources/benchmarks/benchmark-memory-async-dark.svg)





<a name="memory-json-comp"></a>

![HttpArena json-comp: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels. Separate 4,096 and 16,384 connection panels, ordered by RAM at 4,096 connections.](../../../resources/benchmarks/benchmark-memory-json-comp-dark.svg)





<a name="memory-json-tls"></a>

![HttpArena json-tls: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels.](../../../resources/benchmarks/benchmark-memory-json-tls-dark.svg)





<a name="memory-8gbit"></a>

![HttpArena 8gbit: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels. Achieved rate and measurement status are shown alongside RAM.](../../../resources/benchmarks/benchmark-memory-8gbit-dark.svg)





<a name="memory-static-tls"></a>

![HttpArena static-tls: sampled peak memory for the overall top 15; lower is better; linear scale from zero; independent scale per workload, shared by its connection panels.](../../../resources/benchmarks/benchmark-memory-static-tls-dark.svg)





**Source and measurement notes:** [Original summary](../../../resources/benchmarks/summary.txt)
and [complete parsed data](../../../resources/benchmarks/data.json).
These include every measured server, revisions, failures, skipped profiles
and measurement warnings. Only the current dataset is retained here.

The `scaleway-test-014-feature-ci` campaign completed **219 server/workload pairs**.
The suite skipped nine unsubscribed pairs, and three server starts failed before measurement.
[HttpArena adapter](../../../benchmarks/http/v11/httparena/README.md).
