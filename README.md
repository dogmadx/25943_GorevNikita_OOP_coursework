# Менеджер рецептов и планировщик питания

## Ubuntu

```bash
cmake -S . -B build
cmake --build build
./build/szhigay-kalorii
```

## macOS

```bash
cmake -S . -B build
cmake --build build
open build/szhigay-kalorii.app
```

## Тесты

```bash
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```
