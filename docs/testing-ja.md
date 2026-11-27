# 検証結果 — v0.1.0

2026-11-27、Linux x86_64環境で検証しました。**Cardputer Zero実機での検証ではありません。** GUIはSDL2/Xvfb、デバイス用バイナリは公式BSPを使用するAArch64クロスビルドです。

## Linuxデスクトップ

`cmake --preset linux-x86-64 -DBUILD_TESTING=ON` と `cmake --build --preset linux-x86-64-dbg -j 6` が成功しました。C++17、LVGL 9.5.0、同梱libvterm 0.3.3を使用しています。

`ctest --test-dir build/linux-x86-64 -C Debug --output-on-failure` は **4/4ターゲット成功**。端末コア、実PTY、合成evdev入力、BDFフォントローダーが対象です。コア13項目、PTY9項目、入力20項目を含みます。部品単体ではASan/UBSanでもコア・PTY・入力の各テストが成功し、サニタイザ検出はありませんでした。

単体テストは80×25モデル、ANSI/UTF-8分割、全角・結合文字、alternate screen、カーソル可視性、色とキーボードモード、追従余白と制限、実際の `stty size`、部分書込みとFIFO、キュー上限、子終了後の出力回収、exec失敗、停止処理を検証します。evdev側ではFnの論理状態とMSC_SCAN、変換済みメディアコード、押下・リピート・解放順序、SYN_DROPPED/再同期、Ctrl+C、Caps/Symを合成イベントで検証します。**EVIOCGRABの実機動作は合成テストでは検証できません。**

## SDL/PTY統合テスト

`xvfb-run -a python3 tests/test_simulator.py` は **12ケースすべて成功**しました。[テストログ](test-logs/linux-host.log)を同梱しています。

- 初期50×15・追従ON。
- Fn+Q長押しでも追従を1回だけ切り替える。
- Fnを先に離しても手動パンのリピート経路を維持する。
- ズーム変更でも追従OFFと手動左上座標を維持する。
- Fn+Iの繰り返しが40×12選択のままで循環しない。
- クリック式仮想Fn/Q/I/Wとパンの長押し。
- 実PTYで通常文字、Fn矢印、Esc、Ctrl+Cのバイト列が一致し、ローカル操作が子プロセスに漏れない。
- パン/ズーム前後の `stty size` がどちらも `25 80`。
- Ctrl+Cで実際の前景プロセスを割り込む。
- 本物のLeftAlt/Ctrl/ShiftとFnの組合せは修飾矢印として維持する。
- Vimの全画面表示で入力し、Esc、`:wq`で保存・終了する。
- 追従OFF後に通常入力でカーソルが仮想画面右下へ動いても、表示範囲が勝手に追従しない。

Fnは右Altの単一実キーコードをXTestで注入しています。名前付きの `xdotool Alt_R` がXvfbで左Altまで補助注入する事象はテストハーネス側で回避しました。実アプリから本物のAltを取り除くような修正はしていません。

両モードの320×170描画バッファを保存して目視確認しました。さらに[SDLウィンドウ全体](../screenshot/simulator-window.png)も確認しました。デスクトップの性能モニタは無効化し、端末に重ならない設定です。画像は実機の写真ではありません。

## ARM64パッケージ

`cmake --preset cp0-cross`、`cmake --build --preset cp0-cross-rel -j 6`、`cpack --preset cp0-cross-deb` によるReleaseビルドとDEB生成が成功しました。`CardputerZeroTerminal_0.1.0_rev1_arm64.deb` のcontrolは `Package: cardputer-zero-terminal`、`Version: 0.1.0-rev1`、`Architecture: arm64` です。

`file`と`aarch64-linux-gnu-readelf`で、実行ファイルが実際にAArch64 ELFであることを確認しました。パッケージを展開して、ビルドしたELFと一致すること、両BDF、APPLaunchエントリ、アイコン、設定予約ファイル、ライセンスが含まれること、systemdサービスが含まれないことを確認しています。バイナリのABI要件GLIBC_2.38/GLIBCXX_3.4.32に合わせ、libc6>=2.38とlibstdc++6>=13.2を依存に指定しています。

テンプレートの `validate_app_builder.cmake` で識別情報、バージョン、画像パス、パッケージ版・arm64を検証しました。これは**ストア公開可能性の検証ではありません**。ストア草案のshare codeは空、リポジトリも非公開で、ストア公開は今回の対象外です。

## 未検証と既知の制限

実機の内部キーボードが参照した公開ドライバと一致するか、デバイス権限、排他的grabによるOS音量・輝度操作の抑止、fbdevの表示方向/解像度/アプリ終了時の画面復帰、実機負荷と消費電力は未検証です。DRMバックエンドはオプションとして残していますが、今回のパッケージはfbdev版です。macOS/WindowsはこのLinux PTY/evdevバックエンドの対象外です。

日本語IMEや日本語グリフの網羅はありません。非対応グリフは `?`。スクロールバック、選択・コピー、セッション保存、完全なxterm互換性も今回の範囲外です。終了処理は有界待機であり、カーネルの終了不能状態やセッションから離脱したdaemonまで終了を保証するものではありません。

テンプレート由来の未使用スクリーンショットサービス/ロガーに、日付 `snprintf` の切り詰め可能性警告が残ります。端末新規コードのコンパイルエラーはありません。
