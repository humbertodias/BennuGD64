add_library (
  des
  ${MODULES}
  cbc_cksm.c
  pcbc_enc.c
  qud_cksm.c
  cbc3_enc.c
  cfb64ede.c
  cfb64enc.c
  cfb_enc.c
  ecb3_enc.c
  ofb64ede.c
  ofb64enc.c
  ofb_enc.c
  rand_key.c
  rpc_enc.c
  str2key.c
  supp.c
  xcbc_enc.c
  cbc_enc.c
  ecb_enc.c
  fcrypt.c
  set_key.c
  des_enc.c
  fcrypt_b.c
)

# fd-based enc_read/enc_writ need POSIX read/write; skip on nxdk/libXenon (unused by Bennu).
if (NOT BENNUGD_PLATFORM_XBOX AND NOT BENNUGD_PLATFORM_XBOX360)
  target_sources (des PRIVATE
    enc_read.c
    enc_writ.c
  )
endif ()

if (NOT BENNUGD_CONSOLE AND NOT BENNUGD_TARGET_PLATFORM MATCHES "^(wasm|wasi|tvos|ios)$")
  target_sources (des PRIVATE
    read_pwd.c
    read2pwd.c
  )
endif ()
