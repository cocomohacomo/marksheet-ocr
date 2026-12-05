# marksheet-ocr

Lightweight, offline-first C++20 library for template-driven OMR and handwriting OCR.

## Initial implementation status

The first native core increment provides:

- A C-compatible public header.
- Opaque context lifecycle.
- Caller-owned grayscale, RGB24, and RGBA32 image views.
- Normalized ROI evaluation with optional inner inset.
- Three-way occupancy result: `UNMARKED`, `MARKED`, or `AMBIGUOUS`.
- Input bounds and ABI-version validation.
- A dependency-free CMake build and native unit tests.

This is an OMR foundation, not yet the complete v1.0 specification. JSON template loading, geometric alignment, image/PDF decoders, shape-specific check/cross/circle recognition, CSV output, and handwriting OCR remain planned work.

## Build

Requires CMake 3.20+ and a C++20 compiler. On Windows, use Visual Studio 2022 Build Tools or a compatible MSVC installation.

```powershell
cmake -S . -B build -A x64 -DMSOCR_BUILD_TESTS=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The library has no runtime network access and no third-party runtime dependency in this initial increment.

## C ABI

Public header: `include/marksheet_ocr/msocr.h`

Image memory remains owned by the caller and is borrowed only for the duration of `msocr_omr_evaluate`. Contexts are created and destroyed through the library. A context must not be used concurrently by multiple threads.

## Scope notes

The occupancy evaluator is suitable only for initial fill-density experiments. It does not yet distinguish checks, crosses, outlines, or printed borders semantically. Do not use it as a production mark-sheet classifier until alignment, shape-specific features, calibration, and corpus-based validation are implemented.
