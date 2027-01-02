# blake3/typed

Graft subpackage adding compile-time-checked digest lengths, domain-separated hashing, and structural hashing on top of `blake3`.

## Usage

```gmbt
pub(all) struct AuditRecord {
  id : UInt64
  actor : String
  ok : Bool
}

// Fixed-length XOF digests with compile-time truncation checks
let d64 : @typed.Digest[64] = @typed.hash_xof[64](b"message"[:])
let d32 : @typed.Digest[32] = @typed.truncate_digest[64, 32](d64)
let raw_hash : @blake3.Hash = d32.to_hash()

// Domain-labeled hashing and streaming XOF
let kh = @typed.new_keyed_hasher["acme.auth.token.v1"]()
kh.update(b"payload"[:])
let auth_digest : @typed.DomainDigest["acme.auth.token.v1", 48] = @typed.finalize_domain_xof[
  "acme.auth.token.v1",
  48,
](kh)

// Structural hashing for accessible structs and named tuples
let rec : AuditRecord = { id: 42UL, actor: "ada", ok: true }
let h1 = @typed.hash_struct(rec)
let h2 = @typed.hash_row(#(id = 42UL, actor = "ada", ok = true)) // matches h1
let h_dom = @typed.hash_struct_domain["acme.audit.v1"](rec)
```

Also provides `digest_from_bytes`, `digest_from_hash`, `keyed_xof`, `derive_key_xof`, `hash_struct_domain_xof`, and ambient `hash_struct_with` via `using (h : @blake3.Hasher)`.
