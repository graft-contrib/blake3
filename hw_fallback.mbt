///|
/// MoonBit fallback backend (`wasm`, `wasm-gc`, `js`) powered
/// directly by the compile-time-unrolled `compress_unrolled` and
/// `compress_cv_unrolled` functions emitted by `blake3/internal/macros`.

///|
fn hw_blake3_compress(
  cv : FixedArray[UInt32],
  block_words : FixedArray[UInt32],
  counter : UInt64,
  block_len : Int32,
  flags : UInt32,
  out : FixedArray[UInt32],
) -> Unit {
  compress_unrolled(cv, block_words, counter, block_len, flags, out)
}

///|
fn compress_full_chunk_fallback(
  key_words : FixedArray[UInt32],
  flags : UInt32,
  counter : UInt64,
  data : BytesView,
  off : Int32,
  out_cv : FixedArray[UInt32],
) -> Unit {
  let cv = copy_words8(key_words)
  let bw = FixedArray::make(BLAKE3_BLOCK_WORDS, 0U)
  let next_cv = FixedArray::make(BLAKE3_CV_WORDS, 0U)
  for b in 0..<16 {
    let boff = off + b * BLAKE3_BLOCK_LEN
    for i in 0..<BLAKE3_BLOCK_WORDS {
      bw[i] = read_le_u32_view(data, boff + i * 4)
    }
    let mut bf = flags
    if b == 0 {
      bf = bf | BLAKE3_CHUNK_START
    }
    if b == 15 {
      bf = bf | BLAKE3_CHUNK_END
    }
    compress_cv_unrolled(cv, bw, counter, BLAKE3_BLOCK_LEN, bf, next_cv)
    for i in 0..<BLAKE3_CV_WORDS {
      cv[i] = next_cv[i]
    }
  }
  for i in 0..<BLAKE3_CV_WORDS {
    out_cv[i] = cv[i]
  }
}

///|
fn hw_blake3_compress_chunk(
  key : FixedArray[UInt32],
  counter : UInt64,
  data : BytesView,
  off : Int32,
  flags : UInt32,
  out_cv : FixedArray[UInt32],
) -> Unit {
  compress_full_chunk_fallback(key, flags, counter, data, off, out_cv)
}

///|
fn hw_blake3_hash4(
  key : FixedArray[UInt32],
  start_counter : UInt64,
  data : BytesView,
  off : Int32,
  flags : UInt32,
  out_cvs : FixedArray[UInt32],
) -> Unit {
  let cv = FixedArray::make(BLAKE3_CV_WORDS, 0U)
  for lane in 0..<4 {
    compress_full_chunk_fallback(
      key,
      flags,
      start_counter + lane.to_uint64(),
      data,
      off + lane * BLAKE3_CHUNK_LEN,
      cv,
    )
    for i in 0..<BLAKE3_CV_WORDS {
      out_cvs[lane * BLAKE3_CV_WORDS + i] = cv[i]
    }
  }
}
