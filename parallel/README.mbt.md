# blake3_parallel

Native multi-core BLAKE3 Merkle subtree hashing built on `blake3` and `braid`. Splits inputs of 64 KiB or larger into power-of-two subtrees, hashes them in parallel on worker threads, and folds parent chaining values into the standard BLAKE3 digest.

## Install

```bash
moon add graft-contrib/blake3_parallel
```

## Usage

```mbt nocheck
///|
let data = Bytes::makei(1048576, fn(i) { (i * 37 % 251).to_byte() })

///|
let key = b"0123456789abcdef0123456789abcdef"

///|
let digest = @blake3_parallel.hash_parallel(data)

///|
let mac = @blake3_parallel.keyed_hash_parallel(key, data)

///|
let derived = @blake3_parallel.derive_key_parallel("acme.archive.v1", data)
```

All three functions produce bit-for-bit identical digests to `@blake3.hash`, `@blake3.keyed_hash`, and `@blake3.derive_key`, falling back to sequential hashing below 64 KiB.
