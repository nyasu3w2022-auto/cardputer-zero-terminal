# Sym記号入力の修正 — v0.1.1

v0.1.0では内部キーボードのSym層を通常のUS evdevキーコードとして解釈していました。しかしCardputer Zero v5ドライバは、Symの印字記号にNumLock/ScrollLock、日本語変換キー、テンキーなどの空きコードを割り当てています。[1] [2] 日本語キーを無視したり、テンキーの数字として処理したりしていたため、一部の文字が入力できず、他の記号も印字どおりになりませんでした。

v0.1.1では認識されたCardputer内部キーボードに専用の32記号変換表を適用します。通常のUSBキーボードには適用しません。例えば、Sym+Vは`,`、Sym+Bは`.`、Sym+Nは`/`、Sym+Mは`?`、Sym+Kは`\`、Sym+Lは`|`です。数字列やその他のSym印字記号も修正対象です。

押下時に文字を確定し、Symを先に離しても保持中のキーのリピートでは同じ記号を送ります。NumLock/ScrollLockコードの記号を修飾キーとして捨てず、二重にUS Shift変換もしません。Ctrl/Altの端末修飾は維持します。物理スキャン付きの公開ドライバ、スキャンなしの変換済みコード、論理Symを伴う標準キーコードの代替形式をテスト対象にします。

対応表は固定コミットの公開一次資料とテンプレートの印字レイアウトに基づきます。公式ランチャーも専用マップを読み込み、keysymをxkbcommonで文字に変換しています。[2] [3] 標準US XKBだけで特殊コードが正しく解釈されるという意味ではありません。こちらで実機のイベント記録を取得したわけではありません。

全記号の変換、Sym解除後のリピート、Ctrl/Alt保持、Shiftの二重適用防止、USBキーボードへの非適用、libvtermが出力するASCIIバイト列を回帰テストで確認しました。画面・追従・Fn操作の設計は変更しません。結果は [修正版テスト結果](testing-sym-ja.md) に記録しています。

## References

[1]: https://github.com/m5stack/m5stack-linux-dtoverlays/blob/a3fd3e83c0247e16e194e7e40f7fc1f5be933dd4/modules/CardputerZero/cardputerzero-v5-overlay.dts "公式Cardputer Zero v5 Device Tree・Sym層"
[2]: https://raw.githubusercontent.com/m5stack/m5stack-linux-dtoverlays/a3fd3e83c0247e16e194e7e40f7fc1f5be933dd4/modules/tca8418-1.0/tca8418_keypad_m5stack_keymap.map "公式v5ドライバの文字マップ"
[3]: https://raw.githubusercontent.com/CardputerZero/launcher/d59f15918c473bc61de13b4960d69ce0e7514899/ext_components/cp0_lvgl/src/cp0/cp0_keyboard_keymap.c "公式ランチャーの専用文字変換"
