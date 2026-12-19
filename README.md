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
