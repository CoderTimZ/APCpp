# Concurrent JSON regression

This test drives APCpp's response parser and bounce serializer concurrently,
checking every payload against its originating thread. It requires no server
and sends no network messages. The old shared reader/writer implementation
fails this test with the JSON stack assertion or corrupted payloads.

From the APCpp directory in UCRT64, after building the library:

```bash
g++ -std=c++17 -O2 -static -I . tests/json_concurrency.cpp \
    -lstdc++ -lgcc_eh build/libAPCpp.dll -o build/json_concurrency.exe
./build/json_concurrency.exe
```

The standard runtime libraries precede the DLL to avoid importing APCpp's
exported copies of standard-library implementation symbols into the test.
Success reports 16,000 validated parse/serialize round trips.

To check player IDs, alias changes, and ordered delivery across threads, run
the same commands with `messages` in place of `json_concurrency`.
