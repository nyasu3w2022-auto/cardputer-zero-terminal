# v0.1.1 Sym入力修正のテスト結果

2026-11-27にLinux x86-64の開発環境で検証しました。Cardputer Zero実機は接続していません。v0.1.0の記録は [初期版テスト結果](testing-ja.md) に残しています。

## 入力の回帰テスト

`test_terminal_input` の24グループがすべて成功しました。従来の20グループのSym期待値を公式v5配列に合わせて訂正し、次の4グループを追加しています。

- 全32記号: MSC_SCAN付き変換済みイベント、コードのみ、論理Symと標準キーコード、現在の論理Symがない変換済みコードを検証。
- 押下文字の保持: Symを先に離した後のリピート、同一スキャンでコードが変わるリピート・解放、孤立リピートの無視、次の通常入力への復帰を検証。
- 修飾と機器分離: Shiftの二重適用を防ぎ、Ctrl/Altを維持。通常USBの記号・テンキー・ロックキーに変換を適用しないことを検証。
- libvterm出力: 32記号を実際のlibvtermキーボードAPIへ渡し、出力されたASCIIバイト列を全体比較。

ASan/UBSanを有効にした入力処理C++の別ビルドでも24グループが成功し、診断はありませんでした。`-Wall -Wextra -Wpedantic -Werror` も通過しています。この検証のlibvterm静的ライブラリ自体は通常ビルドです。

## 既存機能の回帰テスト

CTestの4ターゲット（端末モデル/表示範囲、PTY、evdev入力、ビットマップフォント）がすべて成功しました。SDL/実PTY統合テスト12ケースも成功しました。初期表示、追従トグル、パンのリピートとFn解放順、ズーム、仮想キー、端末入力バイト列、25×80のPTYサイズ、Ctrl+C、Alt/Ctrl/Shift、Vim編集保存、手動モード維持を含みます。

SDLテストは通常入力の回帰確認です。実機Sym層は合成evdevイベントで検証しており、SDL上の結果だけで実機入力の成功を主張していません。

## ARM64ビルド

既存の `cp0-cross-rel` プリセットでReleaseビルドが成功しました。fbdev、サービスOFF、固定80×25 PTY、50×15/40×12ビューポートという構成は変更していません。

`CardputerZeroTerminal_0.1.1_rev1_arm64.deb` を生成し、manifest/package validatorが成功しました。Debianの版数は `0.1.1-rev1`、機器種別は `arm64`。パッケージから抽出した実行ファイルのELFもAArch64でした。設定ファイル、フォント、APPLaunchエントリ、Sym修正文書を確認し、systemdサービスを含まないことも確認しています。実行ファイルが要求する依存の最低版は従来どおりlibc6 2.38、libstdc++6 13.2です。

再実行コマンド:

```sh
cmake --build --preset linux-x86-64-dbg -j 6
./build/linux-x86-64/Debug/test_terminal_input
ctest --test-dir build/linux-x86-64 -C Debug --output-on-failure
xvfb-run -a python3 tests/test_simulator.py
cmake --build --preset cp0-cross-rel -j 6
cpack --preset cp0-cross-deb
```

保存ログは [test-logs/sym-v0.1.1.log](test-logs/sym-v0.1.1.log) に同梱しています。今回の修正が実機のSym+N/V/B/Lで期待どおり動作するかは、更新後の実機確認が必要です。
