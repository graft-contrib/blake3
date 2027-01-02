name = "graft-contrib/blake3_parallel"

version = "0.2.0"

readme = "README.mbt.md"

repository = "https://github.com/graft-contrib/blake3"

license = "Apache-2.0"

keywords = [ "graft", "blake3", "hash", "parallel", "braid" ]

preferred_target = "native"

description = "Native multi-core BLAKE3 Merkle subtree hashing built on braid worker pools."

import {
  "graft-contrib/blake3@0.2.0",
  "graft-contrib/braid@0.2.0",
}
