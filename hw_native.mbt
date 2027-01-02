///|
#borrow(cv, block_words, out)
extern "c" fn mbt_blake3_compress(
  cv : FixedArray[UInt32],
  block_words : FixedArray[UInt32],
  counter : UInt64,
  block_len : Int32,
  flags : UInt32,
  out : FixedArray[UInt32],
) -> Unit = "mbt_blake3_compress"

///|
#borrow(key, data, out_cv)
extern "c" fn mbt_blake3_compress_chunk(
  key : FixedArray[UInt32],
  counter : UInt64,
  data : Bytes,
  off : Int32,
  flags : UInt32,
  out_cv : FixedArray[UInt32],
) -> Unit = "mbt_blake3_compress_chunk"

///|
#borrow(key, data, out_cvs)
extern "c" fn mbt_blake3_hash4(
  key : FixedArray[UInt32],
  start_counter : UInt64,
  data : Bytes,
  off : Int32,
  flags : UInt32,
  out_cvs : FixedArray[UInt32],
) -> Unit = "mbt_blake3_hash4"

///|
fn hw_blake3_compress(
  cv : FixedArray[UInt32],
  block_words : FixedArray[UInt32],
  counter : UInt64,
  block_len : Int32,
  flags : UInt32,
  out : FixedArray[UInt32],
) -> Unit {
  mbt_blake3_compress(cv, block_words, counter, block_len, flags, out)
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
  mbt_blake3_compress_chunk(
    key,
    counter,
    data.data(),
    data.start_offset() + off,
    flags,
    out_cv,
  )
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
  mbt_blake3_hash4(
    key,
    start_counter,
    data.data(),
    data.start_offset() + off,
    flags,
    out_cvs,
  )
}
