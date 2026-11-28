# Third-party components

`libvterm/` is libvterm **v0.3.3**, commit `9d6d2112335080312ef8c36667fa717ded4f7daf`, obtained from https://github.com/neovim/libvterm. Its MIT license is preserved in `libvterm/LICENSE`. The C source is built statically for both desktop and ARM64; the device does not need a separate libvterm package.

ZRTerm v0.1.5 carries one local fix in `libvterm/src/unicode.c`: combining marks take zero-width precedence over the fullwidth table. That table includes U+3099/U+309A, which otherwise consume extra cells when received with their base in one batch, unlike separately received marks. `tests/test_terminal_core.cpp` verifies the same Japanese cell layout across every two-chunk boundary and bytewise input. No PTY bytes are normalized or rewritten.

`assets/fonts/6x10.bdf` and `assets/fonts/8x13.bdf` are the X11 misc-fixed bitmap fonts from Markus Kuhn's Unicode font package, downloaded from https://www.cl.cam.ac.uk/~mgk25/download/ucs-fonts.tar.gz. Source information: https://www.cl.cam.ac.uk/~mgk25/ucs-fonts.html. Their public-domain copyright declarations are retained inside each BDF. These existing glyphs retain their original one-bit, unscaled rendering. Missing glyphs may use antialiased FreeType rasterization from an already installed system font. No Noto or other Japanese font file is bundled or downloaded by ZRTerm.

The application is derived from https://github.com/CardputerZero/Template at commit `477fa6d217b683e3084c361a757f03dc8ca9f753`. Its MIT license, source notices and the two simulator shell images used by the current desktop simulator remain in this repository. Unused demo fonts, template launcher icons and screenshots were removed in the 2026-11-27 cleanup. The current assets/images/zrterm.png is an AI-generated ZRTerm viewport icon, not the starter-template launcher icon.

LVGL is fetched at **v9.5.0** by the original CMake configuration. The optional cross-build fallback fmt is fetched at **10.1.1**. Their upstream licenses apply.

The two `libvterm/src/encoding/*.inc` lookup tables are generated from the original `.tbl` files and checked in so normal CMake builds do not need Perl. To regenerate them from the repository root:

```sh
for table in third_party/libvterm/src/encoding/*.tbl; do
  perl -CSD third_party/libvterm/tbl2inc_c.pl "$table" > "${table%.tbl}.inc"
done
```
