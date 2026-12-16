# TaxiRides

Querify Labs home assignment

## Requirements

- CMake >= 3.20
- C++20-compatible compiler
- Git
- Apache Arrow

## Configure

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
```

## Build

```bash
cmake --build build --parallel
```

## Run tests

```bash
ctest --test-dir build --output-on-failure
```

## Run application

```bash
./build/TaxiRides
```

## Disable tests

```bash
cmake -S . -B build -DBUILD_TESTING=OFF
```
