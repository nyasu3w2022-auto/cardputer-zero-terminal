# Third-party components

`libvterm/` is libvterm **v0.3.3**, commit `9d6d2112335080312ef8c36667fa717ded4f7daf`, obtained from https://github.com/neovim/libvterm. Its MIT license is preserved in `libvterm/LICENSE`. The C source is built statically for both desktop and ARM64; the device does not need a separate libvterm package.

ZRTerm v0.1.5 carries one local fix in `libvterm/src/unicode.c`: combining marks take zero-width precedence over the fullwidth table. That table includes U+3099/U+309A, which otherwise consume extra cells when received with their base in one batch, unlike separately received marks. `tests/test_terminal_core.cpp` verifies the same Japanese cell layout across every two-chunk boundary and bytewise input. No PTY bytes are normalized or rewritten.

ZRTerm `1.1~preview4`では、上記Unicode修正を保ち、第2の局所修正を`libvterm/src/state.c`のCSI REP処理へ加えます。同じvendored v0.3.3に対するローカル変更で、上流版の更新ではありません。反復後の`pos.col`は次セルを指しているため、遅延折返し判定で`combine_width`を再加算せず、`if (state->pos.col >= row_width)`とします。理由のコメントを残し、既存のREPを行内に制限する方針は維持します。PTYバイト列やRogueは改変しません。

公開可能な合成回帰は`ESC[2J ESC[12;65H '-' ESC[14b '-'`です。修正前は12行65〜79列の15個の`-`の後、80列目を空白のまま最後の`-`が13行1列目へ出ました。tmux 3.4とXTerm 390では12行65〜80列の16個になり、修正後もこの配置です。`tests/test_terminal_core.cpp`に分割・1バイト入力、最終行、通常折返し、autowrap無効、既存のREP制限などの合成回帰を追加します。一般的な全角REPや完全な端末適合性を認証する変更ではありません。[修正範囲・実機未確認の手順](../docs/rogue-wrap-preview4-ja.md)を参照してください。実セーブ・マップ本文・非公開キャプチャのパスは収録しません。

`assets/fonts/4x6.bdf`, `assets/fonts/6x10.bdf` and `assets/fonts/8x13.bdf` are the X11 misc-fixed bitmap fonts from Markus Kuhn's Unicode font package, downloaded from https://www.cl.cam.ac.uk/~mgk25/download/ucs-fonts.tar.gz. Source information: https://www.cl.cam.ac.uk/~mgk25/ucs-fonts.html. Their public-domain copyright declarations are retained inside each BDF. The unmodified 4x6 font, contributed by Janne V. Kujala, is used for the 80x25 overview; its SHA-256 is `14677cf206c468d5cd13e57a7479da635058b3abaa50900249a2b4d88ea97c76`. These glyphs retain their original one-bit, unscaled rendering. Missing glyphs may use antialiased FreeType rasterization from an already installed system font. No Noto or other Japanese font file is bundled or downloaded by ZRTerm.

The historical `assets/fonts/Phosphor-Fill.ttf` in v0.1.0–v0.1.4 is no longer bundled in the current application. Its formerly truncated notice is supplemented in [`phosphor-historical-license.txt`](phosphor-historical-license.txt), which retains two complete verified upstream MIT notices: Copyright (c) 2020-2021 Phosphor Icons from the official webfont distribution and Copyright (c) 2020 Phosphor Icons from the official homepage LICENSE referenced inside the font. The old file is byte-identical to the official web v2.1.1 font at commit `9634e6f3bccabbc1bf2c59dc283abd283d00946d`; this is a verified content reference, not a claim to know the original download/package version. See [`docs/historical-font-notice-ja.md`](../docs/historical-font-notice-ja.md) for the affected versions, original sources and approved historical-release policy. Preserve the complete supplemental notice in new distribution documentation. This does not restore the font, rewrite old Git objects or archives, automatically correct old DEBs, or guarantee complete legal resolution of past distributions.

The application is derived from https://github.com/CardputerZero/Template at commit `477fa6d217b683e3084c361a757f03dc8ca9f753`. Its MIT license, source notices and the two simulator shell images used by the current desktop simulator remain in this repository. Unused demo fonts, template launcher icons and screenshots were removed in the 2026-11-27 cleanup. The current assets/images/zrterm.png is an AI-generated ZRTerm viewport icon, not the starter-template launcher icon.

LVGL is fetched at **v9.5.0** by the original CMake configuration and statically linked into ZRTerm. Its complete upstream MIT notice, Copyright (c) 2025 LVGL Kft, is preserved in `lvgl-license.txt` and installed as `/usr/share/doc/zrterm/lvgl-license.txt` from the 0.1.7-preview1 evaluation package. This does not modify or resolve the separately reviewed notices in older Release artifacts. The optional cross-build fallback fmt is fetched at **10.1.1**; its upstream license applies.

The two `libvterm/src/encoding/*.inc` lookup tables are generated from the original `.tbl` files and checked in so normal CMake builds do not need Perl. To regenerate them from the repository root:

```sh
for table in third_party/libvterm/src/encoding/*.tbl; do
  perl -CSD third_party/libvterm/tbl2inc_c.pl "$table" > "${table%.tbl}.inc"
done
```
