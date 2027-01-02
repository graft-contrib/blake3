# blake3

[English](README.md) | 简体中文

BLAKE3 密码学哈希、密钥 MAC、密钥派生与可扩展输出（XOF）库，支持 `native`、`wasm-gc` 和 `js`。核心包兼容标准 MoonBit；编译期校验的类型化摘要位于 `blake3/typed`，多核 Merkle 并行哈希位于 `blake3_parallel`。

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

如需 native 多核 Merkle 并行哈希，可额外添加：

```bash
moon add graft-contrib/blake3_parallel
```

## Packages

| Package | Description |
| --- | --- |
| `blake3` | 一次性 `hash`、`keyed_hash`、`derive_key`、流式 `Hasher` 与可 seek 的 `OutputReader`（native 下支持 AArch64 NEON 加速）。 |
| `blake3/typed` | Graft 定长 `Digest[N]`、域隔离 `KeyedHasher[Domain]` / `DomainDigest[Domain, N]` 与结构化哈希。 |
| `blake3_parallel` (`parallel/`) | 基于 `braid` 的独立 native 模块，提供多核 Merkle 子树并行哈希。 |

## Usage

### Typed Digests

`blake3/typed` 在编译期校验可扩展输出长度与域标签：

```gmbt
let d64 : @typed.Digest[64] = @typed.hash_xof[64](b"hello world"[:])
let d32 : @typed.Digest[32] = @typed.truncate_digest[64, 32](d64)
let h : @blake3.Hash = d32.to_hash()

// 使用不同的编译期标签进行域隔离密钥派生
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

对公开 struct 和命名元组进行带规范字段名分帧的结构化哈希，并支持域隔离或环境 `Hasher` 注入：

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

更多细节见 [typed/README.mbt.md](typed/README.mbt.md)。

### Parallel Hashing

在 `native` 目标下使用 `blake3_parallel` 对大缓冲区（64 KiB 及以上）执行多核 Merkle 子树并行哈希：

```mbt
let data = Bytes::makei(1048576, fn(i) { (i * 37 % 251).to_byte() })
let digest = @blake3_parallel.hash_parallel(data)
let derived = @blake3_parallel.derive_key_parallel("acme.archive.v1", data)
```

密钥 MAC 与模块说明见 [parallel/README.mbt.md](parallel/README.mbt.md)。

## Pure MoonBit

`graft-contrib/blake3` 与 `blake3/parallel` 均启用了 `mbt_compat = "strict"`，可在标准 MoonBit 中直接完成一次性哈希、流式更新、密钥 MAC、密钥派生与可 seek 的 XOF 输出：

```mbt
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
