# blake3

English | [简体中文](README.zh-CN.md)

BLAKE3 cryptographic hash, keyed MAC, key derivation, and extendable output reader across `native`, `wasm-gc`, and `js`. Works with standard MoonBit; compile-time-checked typed digests live in `blake3/typed`, and multi-core Merkle hashing lives in `blake3_parallel`.

## Contents

- [Install](#install)
- [Packages](#packages)
- [Usage](#usage)
  - [Typed Digests](#typed-digests)
  - [Structural Hashing](#structural-hashing)
  - [Parallel Hashing](#parallel-hashing)
- [Pure MoonBit](#pure-moonbit)

## Install

```bash
moon add graft-contrib/blake3
```

For multi-core native Merkle hashing, also add:

```bash
moon add graft-contrib/blake3_parallel
```

## Packages

| Package | Description |
| --- | --- |
| `blake3` | One-shot `hash`, `keyed_hash`, `derive_key`, streaming `Hasher`, and seekable `OutputReader` (with native AArch64 NEON acceleration). |
| `blake3/typed` | Graft fixed-length `Digest[N]`, domain-labeled `KeyedHasher[Domain]` / `DomainDigest[Domain, N]`, and structural hashing. |
| `blake3_parallel` (`parallel/`) | Separate native module for multi-core Merkle subtree hashing built on `braid`. |

## Usage

### Typed Digests

`blake3/typed` validates extendable output lengths and domain labels at compile time:

```gmbt
let d64 : @typed.Digest[64] = @typed.hash_xof[64](b"hello world"[:])
let d32 : @typed.Digest[32] = @typed.truncate_digest[64, 32](d64)
let h : @blake3.Hash = d32.to_hash()

// Domain-separated key derivation with distinct compile-time labels
let token : @typed.DomainDigest["acme.auth.token.v1", 48] = @typed.domain_hash_xof[
  "acme.auth.token.v1",
  48,
](b"payload"[:])

let kh = @typed.new_keyed_hasher["acme.auth.token.v1"]()
kh.update(b"pay"[:])
kh.update(b"load"[:])
let streamed : @typed.DomainDigest["acme.auth.token.v1", 48] = @typed.finalize_domain_xof[
  "acme.auth.token.v1",
  48,
](kh)
let same = token.ct_eq(streamed) // true
```

### Structural Hashing

Hash accessible structs and named tuples with canonical field-name framing and optional domain separation or ambient `Hasher` context:

```gmbt
pub(all) struct AuditRecord {
  id : UInt64
  actor : String
  ok : Bool
  tags : Array[String]
}

let rec : AuditRecord = {
  id: 42UL,
  actor: "ada",
  ok: true,
  tags: ["prod", "eu-west"],
}

let digest = @typed.hash_struct(rec)
let domain_digest = @typed.hash_struct_domain["acme.audit.v1"](rec)

let streaming = @blake3.Hasher::new()
given h : @blake3.Hasher = streaming
@typed.hash_struct_with(rec)
let same = streaming.finalize().ct_eq(digest) // true
```

See [typed/README.mbt.md](typed/README.mbt.md) for details.

### Parallel Hashing

Use `blake3_parallel` on `native` for multi-core Merkle subtree hashing of large buffers (64 KiB and above):

```mbt nocheck
///|
let data = Bytes::makei(1048576, fn(i) { (i * 37 % 251).to_byte() })

///|
let digest = @blake3_parallel.hash_parallel(data)

///|
let derived = @blake3_parallel.derive_key_parallel("acme.archive.v1", data)
```

See [parallel/README.mbt.md](parallel/README.mbt.md) for keyed MAC and module details.

## Pure MoonBit

`graft-contrib/blake3` and `blake3/parallel` enforce `mbt_compat = "strict"` and work directly in standard MoonBit for one-shot hashing, streaming, keyed MACs, key derivation, and seekable XOF output:

```mbt nocheck
let one_shot = @blake3.hash(b"hello world"[:])

let hasher = @blake3.Hasher::new()
hasher.update(b"hello "[:])
hasher.update(b"world"[:])
let streamed = hasher.finalize()

let same = one_shot.ct_eq(streamed) // true
let hex = one_shot.to_hex()         // "d74981efa70a0c880b8d8c1985d075dbcbf679b99a5f9914e5aaf96b831a9e24"

let mac = @blake3.keyed_hash(b"0123456789abcdef0123456789abcdef"[:], b"msg"[:])
let key = @blake3.derive_key("acme.session.v1", b"seed"[:])

let reader = hasher.finalize_xof()
let out = FixedArray::make(64, b'\x00')
reader.seek(0UL)
reader.fill(out, 0, 64)
```
