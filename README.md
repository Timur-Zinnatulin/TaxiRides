# TaxiRides

A C++20 application that calculates average taxi trip distances grouped by
passenger count for trips entirely contained within a given time interval.

The query is equivalent to the following SQL operation over the preprocessed dataset:

```sql
SELECT passenger_count, AVG(trip_distance)
FROM trips
WHERE tpep_pickup_datetime >= :start
  AND tpep_dropoff_datetime <= :end
GROUP BY passenger_count;
```

## Requirements

- CMake >= 3.20
- C++20-compatible compiler
- Git
- Apache Arrow C++ with Parquet, Compute and Acero shared libraries

## Build and run

```bash
cmake -S . -B build \
    -DCMAKE_BUILD_TYPE=Release \
    -DQUERY_DEBUG=ON

cmake --build build --parallel
```

Run benchmarks from the repository root:

```bash
./build/TaxiRides
```

Run tests:

```bash
ctest --test-dir build --output-on-failure
```

`QUERY_DEBUG` enables benchmarking and diagnostic output. Without it, the
executable performs no queries.

Tests can be disabled with `-DBUILD_TESTING=OFF`

## Implementation

The dataset consists of 12 Parquet files totalling approximately 358 MB of
compressed data. The four relevant columns expand into approximately 420 MB of
uncompressed storage, so in-memory processing of this data is reasonable.

### Preprocessing

- Read only the four required columns (`tpep_pickup_datetime`,
`tpep_dropoff_datetime`, `passenger_count`, `trip_distance`) using
Arrow's Parquet reader
- Remove incomplete records, invalid trip intervals, non-positive passenger counts
and invalid distances
- Normalize passenger counts to `int32`
- Sort the dataset by pickup timestamp and combine column chunks into contiguous
arrays

### Query execution

Every valid trip satisfies `pickup <= dropoff`. Every trip matching a query must
also satisfy:

```text
start <= pickup <= dropoff <= end
```

This allows the sorted pickup timestamp column to serve as an index.

Two binary searches locate the range of candidates that gets passed to Arrow
Acero through a zero-copy table slice. Acero preforms the remaining filtering and
grouped aggregation in parallel.

### Design decisions and tradeoffs

- **Columnar storage** provides contiguous buffers and reduces unneccessary I/O
and cache misses
- **In-memory processing** gets rid of repeated Parquet encoding and decoding at
the cost of *increased memory usage*
- **Physical sorting** enables efficient range selection without maintaining an
index but *increases initialization time*
- **Single-column indexing** keeps the overall implementation simple, although
selected rows still require rechecking against dropoff timestamp

Expected query complexity is **O(log N + K)**, where **N** is the total number of
records, and **K** is the number of candidate records. Therefore, queries that
cover the entire dataset are **O(N)** and perform a sequential scan.

### Testing and benchmarks

The test suite covers timestamp conversion, interval boundaries, grouped
aggregation, preprocessing and zero-copy slicing.

Correctness is additionally verified through differential testing against
an independent full-scan implementation using 2,000 synthetic records and 100
randomized queries.

The benchmark compares full-table scans against optimized range queries over
intervals ranging from one hour to one year.

My machine specs:

- **CPU**: 12th Gen Intel(R) Core(TM) i3-12100F
- **RAM**: 16GB DDR4
- **Compiler**: clang++ 23.1.7
- **Arrow**: v26.0.1

| Query interval | Full scan | Optimized scan | Speedup |
|:--------------:|-----------|----------------|---------|
| 1 year         | 63.4722ms | 57.4023ms      | x1,18   |
| 6 months       | 45.7754ms | 41.4103ms      | x1,11   |
| 1 month        | 25.6806ms | 14.1026ms      | x1,82   |
| 1 week         | 16.8464ms | 7.61961ms      | x2,21   |
| 1 day          | 15.2482ms | 1.89643ms      | x8,04   |
| 12 hours       | 15.6571ms | 0.901915ms     | x17,4   |
| 1 hour         | 15.2629ms | 0.332617ms     | x45,9   |
