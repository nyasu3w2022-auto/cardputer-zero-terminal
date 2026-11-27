# v0.1.2 ZRTerm / 表示・ランチャー変更のテスト結果

2026-11-27にLinux x86-64開発環境で検証しました。v0.1.1のSym入力修正はユーザーから実機確認済みとの報告をいただいています。今回のモード色とランチャー変更は、こちらでは実機確認を行っていません。

## ステータスライン

AUTOの文字色はRGB `#87D2FF`、背景は `#141920`。MANの文字色は `#FFBC70`、背景は `#2A1D0C` です。警告時の文字色は従来の警告色を優先しますが、帯の背景は現在のモードに合わせます。子プロセスのANSI色は変えていません。

既存のSDL/実PTY統合12ケースに、実際に出力された320×170 PNGのステータス領域を検査する6ケースを追加し、18ケースが成功しました。追加ケースは50×15のAUTO、Fn+Q後のMAN、再度Fn+QでAUTO復帰、FnパンでMAN、40×12へ切替後のMAN維持、40×12のAUTOです。既存の表示サイズ往復ケースにもMAN色保持の確認を追加しました。

保存PNGは両表示サイズとも、期待する文字色と背景色の両方が最下段に存在することを確認します。50×15はx=10〜309/y=160〜169、40×12はx=0〜319/y=157〜169が検査範囲です。端末本文の色をステータス色と取り違えないようにしています。AUTOとMANの50×15デモ画像を比較し、ステータスラインより上の160行は同一バイト列であることも確認しました。

![AUTO 50×15](../screenshot/terminal-50x15.png)

![MAN 50×15](../screenshot/terminal-50x15-man.png)

端末モデル/表示範囲、PTY、evdev入力、ビットマップフォントのCTest 4ターゲットも成功。Sym修正を含む入力テスト24グループもすべて成功しました。終了操作はFn+Escを維持しています。

## ランチャー名・アイコン・更新互換性

ARM64 Releaseビルドと `ZRTerm_0.1.2_rev1_arm64.deb` の生成が成功し、manifest/package validatorも成功しました。抽出した実行ファイルのELFはAArch64で、ヘルプの表示名・版数は `ZRTerm 0.1.2` です。systemdサービスは含みません。

パッケージから抽出したAPPLaunchエントリを検査しました。

```ini
Name=ZRTerm
Exec=/usr/bin/cardputer-zero-terminal
Icon=share/images/zrterm.png
```

参照先の `/usr/share/APPLaunch/share/images/zrterm.png` と通常アセット配下の画像が、リポジトリの新しい256×256 PNGにバイト単位で一致することを確認しました。旧ランチャー画像 `terminal.png` は新DEBに含みません。新アイコンは黒地に白い `>_` をAI生成し、正方形のまま256×256へ縮小しています。

Debian識別名は旧版と同じ `cardputer-zero-terminal`。新しい版数 `0.1.2-rev1` が `0.1.1-rev1` より新しいことをdpkgで確認しました。表示名変更で別パッケージに分裂させず、設定・フォント・実行コマンドのパスは維持します。この検証はパッケージ内容と版数の確認であり、実機へのインストール実行やランチャー画面の確認ではありません。

## 再実行

```sh
cmake --preset linux-x86-64 -DBUILD_TESTING=ON -DAPP_DISPLAY_NAME=ZRTerm
cmake --build --preset linux-x86-64-dbg -j 6
ctest --test-dir build/linux-x86-64 -C Debug --output-on-failure
xvfb-run -a python3 tests/test_simulator.py
cmake --preset cp0-cross -DAPP_DISPLAY_NAME=ZRTerm
cmake --build --preset cp0-cross-rel -j 6
cpack --preset cp0-cross-deb
cmake -DPACKAGE_FILE=dist/ZRTerm_0.1.2_rev1_arm64.deb \
  -P .agents/skills/cardputerzero-package-release/scripts/validate_app_builder.cmake
```

テストログは [test-logs/ui-v0.1.2.log](test-logs/ui-v0.1.2.log) に保存します。`docs/testing-ja.md` と `docs/testing-sym-ja.md` は過去のリリース時点の記録として残しています。
