# Read the evidence.

Performance is a property of a measured implementation, workload and machine.
doba's extensible server model does not make one benchmark a result for every
protocol or transport a developer might build.

## HTTP/1.1 benchmarks

The [benchmark report](benchmarks.md) documents a local run of the official
HttpArena HTTP/1.1 suite on Scaleway on **10 November 2026**. It includes the
ranking, workloads, sampled peak container memory, machine and methodology.
Reference-model verification is incomplete. These are local results, not the
published HttpArena leaderboard.

Keep the workload, transport, selected repetition and measurement limitations
attached to each result. HTTP and TLS workloads describe the tested
configurations, not custom integrations in general.

## Coverage and qualification

The [coverage report](coverage.md) contains historical Linux and Windows
measurements, denominators, module breakdowns and reproducibility information.
These snapshots do not assert current-checkout totals or a published release tag.

For current evidence, run the [qualification tooling](../../../tests/qualification/README.md).
The [project roadmap](../project/roadmap.md) tracks outstanding implementation
and release decisions.

## Verify your integration

Use the [extension verification guide](../extend/verification.md) for ownership,
serialization, processing turns, closure and resource boundaries before
measuring a custom integration under representative load.
