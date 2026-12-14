# ZRTerm

Cardputer Zero向けのネイティブLinux / LVGLターミナルです。[CardputerZero/Template](https://github.com/CardputerZero/Template)を基に、libvtermと実際のPTYを使用しています。**固定80列×25行の仮想端末を、Overview 80×25／Compact 53×16／Large 40×12で表示します。**

**正式版1.1.1（2026-12-14）：** Ctrl文字入力、`CSI s/u`、`ESC 7/8`の文字集合保存、RISの反転・代替画面同期、DECOM時のCPRを修正し、短い視覚BEL通知を追加しました。採用されたpreview2から機能変更はありません。ユーザーからBEL・横罫線・画面反転と復帰・cp0-imeの実機動作OKを受領しました。[導入・変更内容](docs/release-1.1.1-ja.md)と[実機確認記録](docs/device-confirmation-v1.1.1-ja.md)を参照してください。ストア更新の進行状況は[1.1.1ストア更新記録](docs/store-submission-v1.1.1-ja.md)に記録します。既存1.0・1.1のGitHub配布物は維持します。

**1.1.1のストア配信も完了しました（2026-12-14 11:43:56 JST確認）。** [更新PR #1592](https://github.com/CardputerZero/packages/pull/1592)は公式検査成功後にmergeされ、APT配布も成功しました。両地域の公開カタログとAPTで1.1.1を確認し、実配布DEB・6画像・アイコンと3言語の説明を原本に照合しました。[配信記録](docs/store-submission-v1.1.1-ja.md)に結果を記録しています。

**2026-12-04、[v1.1正式Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1)を公開しました。** mainへの反映済みで、preview5から機能変更はなく、版番号と配布文書の整備のみです。1.0からはOverview、Fn+Hヘルプ、段階的な文字サイズ変更、端ジャンプ、通常入力のリピート修正、Rogue右角修正を追加・更新しています。

1.1の実機確認は**Fn+Hの版表示・シェルの`a`長押しリピート／解放停止の2項目が実施済み・OK**と受領しました。Rogueの1.1再確認は任意・未実施です。preview5の3モードでのキーリピートとRogue右下角OKの既存報告は保持し、1.1の全検証へ広げません。Shift+Fn+WASDは今回未検査です。[1.1実機確認記録](docs/device-confirmation-v1.1-ja.md)と[導入・確認](docs/release-1.1-ja.md)を参照してください。

**ストア1.1更新は正式配信完了です（2026-12-04 16:31 JST確認）。[PR #1296](https://github.com/CardputerZero/packages/pull/1296)は公式validate成功後、同日16:27:55 JSTにMERGEDとなり、Update APT Indexも成功しました。** 両地域の公開registryでZRTM／ZRTerm 1.1・review `approved`・承認済み3言語の説明と6画像を確認し、APTの版・容量・SHA-256も一致しています。両カタログの実download URLから未ログイン取得したDEBは承認済み原本と完全一致し、公式6画像も320×170 PNG・原本バイト一致を確認済みです。初回の8画像での試行は上限6画像の事前検査で拒否され、その試行ではupload・branch・PR作成はありませんでした。16:22 JSTに最終6画像の承認を受領し、6画像での再実行によるupload・branch pushを経てPRを作成しました。承認済みの英語／日本語／簡体字中国語と最終画像は`app-builder.json`へ反映済みです。参照URL・merge SHA・照合結果は[1.1ストア更新記録](docs/store-submission-v1.1-ja.md)を参照してください。初回提出PR #1094は2026-12-01にMERGEDとなり、公式mainのZRTermメタデータも公開済みです。新しい動画は今回不要で、初回動画はpreview2撮影のまま保持します。

![ZRTermのランチャーアイコン](assets/images/zrterm.png)

## ダウンロード：正式1.1.1

[v1.1.1 GitHub Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1.1)から[ARM64 DEB `zrterm_1.1.1_arm64.deb`](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1.1/zrterm_1.1.1_arm64.deb)、[対応ソース `zrterm-1.1.1-src.tar.gz`](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1.1/zrterm-1.1.1-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1.1/SHA256SUMS)を取得できます。ダウンロード先で`sha256sum -c SHA256SUMS`を実行してください。ソースはv1.1.1タグのスナップショットで、公開後の文書更新と配布原本は区別します。

### 旧正式1.1

旧v1.1のGitHub Releaseから[ARM64 DEB `zrterm_1.1_arm64.deb`](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm_1.1_arm64.deb)、[対応ソース `zrterm-1.1-src.tar.gz`](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm-1.1-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/SHA256SUMS)を取得できます。ダウンロード先で`sha256sum -c SHA256SUMS`を実行してください。未ログインで取得した3資産のチェックサム検証と配布原本との一致を確認済みです。

| 配布物 | SHA-256 |
| --- | --- |
| DEB（1,892,440 bytes） | `c8de8f8260fd3900cf9f05a5da0d758f19cfc11a7da1fdded0a85cda4d755f73` |
| 対応ソース | `654d9e288075993dab766aa8711eef9e87df4cf6a1587a9af61ef3c3b72c8c60` |

対応ソース全217ファイルはv1.1タグ（`c5f86c74975f9dfd65c26e6e606a4d8e09fd3585`）と一致します。**配布原本は再生成せず、DEB同梱文書のバイト照合はv1.1タグを基準とします。** mainの公開後の文書・メタデータ更新は配布時点のスナップショットと区別してください。[1.1版付き検証ログ](docs/test-logs/identity-v1.1.log)は生成時点の記録です。

旧正式1.0も[v1.0 Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0)から[ARM64 DEB](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/zrterm_1.0_arm64.deb)、[対応ソース](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/zrterm-1.0-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/SHA256SUMS)を取得できます。配布ソース195ファイルはv1.0タグ（`13576200e1c57b65e41434e1d632d4c146a03292`）と一致し、配布物・タグは変更・再生成しません。1.0同梱文書と版付きログは生成時点の記録です。

## 自動追従・手動スクロール・Overview

**AUTO**では、端末カーソルが見えるように表示窓が自動で移動します。**MAN**では自動追従を止め、端末カーソルを動かさずに仮想画面の別の場所を確認できます。MANでも端末内容は更新され続けます。Fn+Qで両モードを切り替え、53×16／40×12でFn+W/A/S/Dを押すと手動移動してMANになります。Shift+Fn+W/A/S/Dは対応する表示窓の端へ移動し、すでにその端にいる場合もMANになります。通常入力、時間経過、表示サイズ変更では勝手にAUTOへ戻りません。

Overviewは80×25の全体を表示します。**Overview中のFn+W/A/S/DとShift+Fn+W/A/S/Dは何もせず、AUTO／MANも変えません。** MANのままOverviewを抜けると、入る前の位置へ新しい表示窓の範囲内で復帰します。AUTOなら通常のカーソル追従へ戻ります。これは過去の出力をさかのぼるスクロールバックではありません。

最下段は端末内容とは別のステータス行です。AUTOは水色の文字と青みのある暗い背景、MANはオレンジの文字と茶系の暗い背景で区別します。表示サイズ・表示範囲を示し、範囲外のカーソルは`C列,行`で表示します。子プロセスのANSI色は変更しません。

以下は実アプリが保存した320×170のデモ描画で、実機写真ではありません。

![53×16・AUTO](screenshot/terminal-53x16.png)

![53×16・MAN](screenshot/terminal-53x16-man.png)

![40×12表示窓](screenshot/terminal-40x12.png)

![80×25・Overview（全体把握用の小さい本文）](screenshot/terminal-80x25.png)

## キー操作

- **Fn+H**：ローカルヘルプを開閉。ビルド版番号を含む10行で、版番号以外はキー割当だけを表示します。`Shift+Fn+WASD  Jump to edge`も表示します。
- **Fn+Q**：AUTO／MAN切替。長押しで繰り返し切り替えません。
- **通常入力**：文字、Backspace、端末カーソルキーなどは長押しで繰り返し入力され、キーを離すと停止します。カーネルのリピートイベントがない場合のタイマー補完を維持します。1.1ではシェルの`a`長押し／解放停止のOK報告を受領済みです。preview5の3モードでの`a`／`b`／`c`・Sym+T/G等は別の報告であり、全キーの個別確認ではありません。[1.1実機確認範囲](docs/device-confirmation-v1.1-ja.md)と[preview5当時の手順](docs/key-repeat-preview5-ja.md)を参照してください。
- **Fn+W / A / S / D**：53×16／40×12では上／左／下／右へ1セル手動移動してMANへ切替。長押しリピートあり。Overviewでは無効です。
- **Shift+Fn+W / A / S / D**：53×16／40×12で表示窓を上／左／下／右端へジャンプし、すでに端にいる場合もMANへ切替。押下時だけで長押しリピートなし。Wは`y=0`・`x`維持、Aは`x=0`・`y`維持、Sは`y=25-viewportrows`・`x`維持、Dは`x=80-viewportcols`・`y`維持です。`x`・`y`は表示窓左上の0始まり座標です。Overviewでは無効でAUTO／MANも維持します。
- **Fn+I**：文字を拡大（Overview 80×25 → Compact 53×16 → Large 40×12）。**Fn+U**は逆順に縮小します。端で止まり、循環せず、長押しでも1回の押下につき1段階だけです。PTYは80×25のままです。
- **Fn+F / Z / X / C**：子プロセスへ通常の上／左／下／右キーを送信。**Fn+O / P**のF11／F12も変更しません。
- **Esc**：通常画面では押した時点で子端末へ1回送信。**修飾キーなしで3秒長押しすると終了**します。1秒経過時に残り時間とバーを表示し、3秒までに離せば終了を取り消します。
- **Fn+Esc**：ヘルプ中も含め、即時終了。
- **Ctrl+C**：通常画面では本物の端末Ctrl+C。表示移動には使いません。
- **Shift+Space**：通常のスペース。Ctrl/Altの意味とShift+Tab等は維持します。

ヘルプは子端末に文字列を流さないモーダル画面です。**ヘルプ中の修飾キーなしEscは、子端末へ送らずにヘルプだけを閉じます。その同じEscを押し続ければ、押下から1秒でバー、3秒で終了します。** 離すと終了を取り消しますが、ヘルプは閉じたままです。ヘルプ中は通常キーやパン・端ジャンプ・サイズ切替等を抑制します。一方、PTYのポーリングと出力の取り込みは継続するため、閉じると更新後の端末が見えます。

次のヘルプ画像は**ZRTerm 1.1.1のネイティブアプリ描画を保存した320×170のキャプチャ**です。実機写真ではありません。

![Fn+Hのローカルヘルプ（ZRTerm 1.1.1・ネイティブ描画キャプチャ、実機写真ではありません）](screenshot/terminal-help.png)

Ctrl/Alt/Shift付きEscは長押し終了を開始しません。途中の修飾キー押下や入力の同期喪失でもカウントダウンを取り消し、SDLではフォーカス喪失でも取り消します。Escリピートは抑制します。通常画面で最初に送ったEscは取り消せませんが、ヘルプを閉じるEscは送信しません。

![長押しEscの残り時間・プログレスバー（実アプリのデモ描画）](screenshot/terminal-exit-countdown.png)

**Sym**は実機の印字どおりです。例：Sym+V=`,`、Sym+B=`.`、Sym+N=`/`、Sym+M=`?`、Sym+K=`\`、Sym+L=`|`。一般的なLinuxキー名ではなくCardputer用の記号表で変換します。

## 表示とフォント

| モード | 本文セル／フォント | 本文の大きさ | ステータス |
| --- | --- | --- | --- |
| Overview 80×25 | 4×6 BDF | 320×150 px（y=0…149）、下に10 pxの空き | 6×10 BDF、y=160…169 |
| Compact 53×16（標準） | 6×10 BDF | 318×160 px、左右1 pxの余白 | 6×10 BDF、y=160…169 |
| Large 40×12 | 8×13 BDF | 320×156 px | 8×13 BDF、y=157…169 |

53×16／40×12の既存の描画寸法は変更しません。Overviewは配置や色、画面全体を確認するための小さい表示で、**細かい文字の可読性は保証しません**。全角は2セルで、表示窓の端ではクリップし、端末の折返し位置は固定80列です。preview4のREP後の早すぎる折返しの局所修正と、既存のREPを行内に制限する方針を1.1でも維持します。preview4の当該症状の解消報告に続き、preview5でRogue右下角の表示OK報告を受領済みです。1.1でのRogue再確認は任意・未実施です。一般的な全角REP、すべての描画や端末適合性は保証しません。

ヘルプは全モード共通の**8×13 BDF**で表示します。英語ラベルだけを使い、システム日本語フォントの有無に依存しません。

端末本文は同梱BDFを優先し、欠字だけをインストール済みシステムNoto CJK等からFreeTypeで補います。日本語フォントは同梱・ダウンロード・インストールしません。フォントがなければ欠字表示と`NO FONT`警告になります。かな＋結合濁点・半濁点は合成しますが、任意言語の組版や絵文字の完全対応ではありません。複雑な漢字には40×12も利用してください。

```sh
zrterm --overview                 # 明示的に80×25で起動
zrterm --show-help                # ヘルプを開いて起動
zrterm --large                   # 40×12で起動
zrterm --overview --show-help     # Overviewでもヘルプは8×13
zrterm --japanese-demo
zrterm --japanese-demo --large
zrterm --japanese-demo --no-system-font
zrterm --system-font /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
```

`--overview`と`--show-help`は試験・明示起動用のオプションです。オプションなしの毎回の起動は53×16で、前回の表示サイズは保存しません。`--help`は画面・入力を開かないCLIヘルプで、`--show-help`とは別です。

## おまけ：Rogue

Rogueもある程度遊べます。ZRTermには同梱せず、必須依存にも含めません。利用する場合だけ、実機のOS・APT設定で取得できることを確認して導入してください。完全な互換性の保証ではありません。

```sh
sudo apt install bsdgames-nonfree
/usr/games/rogue
```

## Linuxデスクトップでビルド・検証

C++17、CMake **3.31以上**、Ninja、SDL2、libpng、libjpeg、fmt、FreeType、zlibが必要です。libvtermは同梱しています。CMakeの数値版、ビルド表示・DEB用の`APP_RELEASE_VERSION`の既定値、app-builderの`version`は`1.1.1`です。Debianでは`1.1.1~preview2`より`1.1.1`が新しい版として並びます。

```sh
sudo apt install build-essential ninja-build libpng-dev libjpeg-dev \
  libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev
cmake --preset linux-x86-64 -DBUILD_TESTING=ON -DAPP_NAME=zrterm \
  -DAPP_DISPLAY_NAME=ZRTerm -DAPP_RELEASE_VERSION=1.1.1 \
  -DAPP_DEBIAN_REVISION=
cmake --build --preset linux-x86-64-dbg -j 6
ctest --test-dir build/linux-x86-64 -C Debug --output-on-failure
./build/linux-x86-64/Debug/zrterm
```

SDLでは**右AltをFnとして押しながら**操作するか、画面上の仮想キーボードを使います。通常入力はSDLのUTF-8テキスト入力です。macOS/WindowsのTemplate用プリセットは残っていますが、このPTY/evdev実装の対象はLinuxです。

```sh
./build/linux-x86-64/Debug/zrterm --demo --overview
./build/linux-x86-64/Debug/zrterm --demo --show-help
./build/linux-x86-64/Debug/zrterm -- /bin/sh -lc 'stty size; exec /bin/sh'
./build/linux-x86-64/Debug/zrterm --demo \
  --capture /tmp/terminal.png --state-file /tmp/terminal.json
# 統合テスト用にはXvfb・xdotool・libXtst・Vim・Pillowが必要です。
xvfb-run -a python3 tests/test_simulator.py
xvfb-run -a python3 tests/test_japanese_rendering.py
```

## ARM64パッケージと導入

```sh
sudo apt install crossbuild-essential-arm64 dpkg-dev
cmake --preset cp0-cross -DAPP_NAME=zrterm -DAPP_DISPLAY_NAME=ZRTerm \
  -DAPP_RELEASE_VERSION=1.1.1 -DAPP_DEBIAN_REVISION=
cmake --build --preset cp0-cross-rel -j 6
cpack --preset cp0-cross-deb
# DEBを実機へ転送し、ZRTermと他のfbdevアプリを終了してから：
sudo apt install ./zrterm_1.1.1_arm64.deb
zrterm
# 必要な場合：
zrterm --input /dev/input/eventN
zrterm --large
zrterm --overview --show-help
```

上記は開発者向けのビルド例です。通常の導入には正式ReleaseのDEBを使い、配布原本を再ビルド・上書きしません。ローカル出力は`dist/zrterm_1.1.1_arm64.deb`です。初回は公式BSP・LVGL、必要に応じてfmtを取得します。既存キャッシュでも上記の版文字列と空の`APP_DEBIAN_REVISION`を明示してください。1.1.1配布物のバイト照合にはv1.1.1タグ、旧1.1・1.0には各タグのソースを使い、mainの後続文書更新とは区別します。[1.1.1版付きログ](docs/test-logs/identity-v1.1.1.log)と[導入・確認](docs/release-1.1.1-ja.md)を参照してください。

Rogueを再確認する場合は実際のゲーム内ログイン状態・セーブファイルのinodeと更新時刻を確認してください。任意のコピーを復元すれば原本が戻るとは限らないため、データを別途バックアップし、ハードウェア側に残した復旧可能な元データを使ってください。同一ゲーム内でサイズだけ切り替えて比較し、コピーの復元を繰り返さないでください。

標準は`/dev/fb0`で、APPLaunchエントリも同梱します。ランチャー名は`ZRTerm`、実行名とDebian名は`zrterm`、アイコンは`/usr/share/APPLaunch/share/images/zrterm.png`、アセットは`/usr/share/zrterm/`です。DRMは`-DAPP_USE_DRM=ON`で別途ビルドする選択肢で、配布DEBはfbdev版です。

実行は一般ユーザーで行い、画面・evdevの適切なdevice group/udev権限を用意してください。`sudo zrterm`では子シェルもrootになるため推奨しません。キーボードは標準で`EVIOCGRAB`による排他入力を行い、grab失敗時は起動を中止します。`--no-grab`は明示的な診断用で、他プロセスへのキー漏れを防げません。無関係な入力機器を勝手にgrabしません。

終了時は子プロセスグループへ終了シグナルを送り、PTYとキーボードgrabを解放します。シェルの`exit`でも終了します。systemdサービス、maintainer scripts、移行・削除スクリプト、旧名の互換リンク、Conflicts/Replacesは追加しません。旧名パッケージはユーザーが手動削除する方針です。

子シェルと`-- command`は`$HOME`から起動し、子の`HOME`と`PWD`を揃えます。HOME未設定・空ならアカウント情報から取得し、不正なHOMEはエラーにします。GUIのcwdは変えません。相対コマンドはHOME基準になるため、別の場所のファイルには絶対パスを使ってください。

## 1.1 preview検証の履歴

2026-12-04の[preview5実機確認記録](docs/device-confirmation-v1.1~preview5-ja.md)は、3画面モードすべてで`a`／`b`／`c`・Sym+T/G等のキーリピート動作OK、Rogue右下角の表示OKという報告です。Fn操作の原文は「Fn+I/O,H」で、正式な拡大縮小キーFn+I/UのUを個別確認済みとは断定しません。Shift+Fn+WASDは今回未検査です。OSドライバーが原因と特定したわけではなく、生イベントも未収集です。[preview5キーリピートガイド](docs/key-repeat-preview5-ja.md)は当時の試験手順として保持します。

2026-12-03、[preview2の番号付きチェック1〜4はすべてOK](docs/device-confirmation-v1.1~preview2-ja.md)との報告に続き、preview3ガイド案内後にユーザーから**「その他の確認項目はOKでした。」**と受領しました。[preview3実機確認記録](docs/device-confirmation-v1.1~preview3-ja.md)は端ジャンプ・ヘルプ等の案内に対するユーザー報告で、各細目の独立確認や全キー・性能・長期安定性の保証ではありません。以前から続くRogueの右角問題はpreview3では未修正です。同じCardputerへSSH接続した場合は正常との報告も受領しました。

添付セーブのコピーを未改変の`bsdgames-nonfree 2.17-9build1`で復元し、実出力を私的領域で再生しました。修正前の症状を再現、修正後は参照tmuxと80×25の全2,000セルが一致し、入力分割を変えても同じ画面です。原本は変更・公開していません。ホストのコア回帰は修正前26件中23成功・3失敗、修正後26/26成功です。これは当該早期折返しのホスト検証であり、実機報告も当該症状に限られます。一般的な全角REP・完全な端末適合性の認証ではありません。

## 正式1.0の履歴・ストア提出

正式1.0は採用済み`0.1.7-preview2`と同じ機能です。2026-11-29、ユーザーから正式DEBの実機確認完了・問題なしとの報告を受領しました。preview2で受領した53×16／40×12、Esc短押し・1秒後のバー・解除取消・3秒終了、およびFn+Q／Fn+WASDを含む通常利用の報告とは区別します。Fn+Escの個別確認、全キー・性能・長期安定性の検証を意味しません。[リリースノート](docs/release-notes-ja.md)と[実機確認記録](docs/device-confirmation-v1.0-ja.md)を保持します。

2026-11-29の[ストア提出記録](docs/store-submission-v1.0-ja.md)では、[PR #1094](https://github.com/CardputerZero/packages/pull/1094)はopen・未merge、公式CI成功、運営の確認・手動merge待ちでした。**その後2026-12-01にMERGEDとなり、公式mainのZRTermメタデータも公開済みです。** 英語字幕付き・GPS情報除去済みの[提出動画](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)はpreview2撮影で、1.0と機能同一と明記済みです。1.1の新機能を撮影済みとは説明しません。

## 制限・文書・ライセンス

IME、スクロールバック、タブ、選択・コピー／貼り付け、設定・表示サイズの永続保存は未対応です。Shift+Fn+WASDは片軸の端ジャンプで、角へ移動する専用キー割当はありません。永続設定・サイズ保存と角へのキー割当は今後の判断事項で、1.1.1には含めません。`TERM=xterm-256color`として`ncurses-term`に依存し、一般的な全角REPや完全なxterm互換性は保証しません。実機受領は上記の各版・項目に限り、全機能の検証ではありません。

現行の仕様・導入は本書と[1.1.1の案内](docs/release-1.1.1-ja.md)、最新の受領状態は[1.1.1実機確認記録](docs/device-confirmation-v1.1.1-ja.md)を優先してください。preview4のRogue修正範囲は[preview4の手順](docs/rogue-wrap-preview4-ja.md)と[実機確認記録](docs/device-confirmation-v1.1~preview4-ja.md)、共通の詳細確認は[preview1の手順](docs/help-overview-preview1-ja.md)を参照してください。旧[preview3ガイド](docs/edge-jump-preview3-ja.md)等の「未確認」、[初期設計](docs/design-ja.md)、旧表示画像、版付き検証ログは当時の記録として残します。[識別名の整理](docs/identity-ja.md)と[リリースノート](docs/release-notes-ja.md)の旧節も履歴として保持します。

アプリ、LVGL、libvtermはMIT、端末用X11 BDFはpublic domainです。Templateの著作権表示を維持し、LVGLの全文通知もDEBへ同梱します。詳細は[third_party/README.md](third_party/README.md)と同梱通知を参照してください。旧Phosphorへの全文通知は追補済みです。旧Releaseの23添付資産は公開対象から除外済みで、旧Releaseのタイトル・説明・タグ・Git履歴は履歴として保持しています。アイコンは本アプリ向けにAI生成した256×256画像です。リポジトリ名とURLは変更しません。

## English summary

ZRTerm is a native Linux/LVGL terminal for Cardputer Zero. Previous release: **[v1.1 is formally released](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1) and merged into main.** There are no functional changes from preview5. Compared with 1.0, it adds Overview, Fn+H help, stepped text sizing, edge jumps, held-key repeat fixes and the Rogue right-edge REP fix. The ARM64 DEB, matching source and SHA256SUMS are linked above and were retrieved without login, verified and compared with the originals. All 217 source files match the fixed v1.1 tag; later main documentation/metadata changes do not regenerate the release artifacts. Use the v1.1 tag for bundled-document byte comparisons. The v1.0 tag, release and artifacts remain unchanged.

The latest formal version is **1.1.1**. It includes legacy Ctrl text input, CSI s/u save/restore, saved character sets, RIS screen/reverse consistency, origin-relative CPR and a short visual BEL indicator. It has the same runtime implementation as the user-tested preview2. BEL, horizontal rules, reverse/reset and cp0-ime were confirmed on the device. See the [1.1.1 guide](docs/release-1.1.1-ja.md) and [store update record](docs/store-submission-v1.1.1-ja.md). The previous 1.1 release assets remain unchanged.

On 2026-12-04, the user confirmed **only 1.1 checks 1–2**: Fn+H displays ZRTerm 1.1, and shell `a` repeats while held and stops on release. The optional Rogue recheck was not performed. Preview5's three-mode `a`/`b`/`c`, Sym+T/G and Rogue lower-right-corner OK report remains separate; it is not full 1.1 coverage. Its Fn wording was “Fn+I/O,H”, not individual Fn+U verification. Shift+Fn+WASD was not tested in the current report. See the [1.1 device record](docs/device-confirmation-v1.1-ja.md).

Overview 80×25, Compact 53×16 and Large 40×12 use a fixed 80×25 PTY. Fn+I enlarges text, Fn+U shrinks it, one step per press with no wrapping. AUTO follows the cursor; MAN pans without moving it. Fn+Q toggles AUTO/MAN; Fn+WASD pans with repeat in Compact/Large, while Shift+Fn+WASD jumps to the corresponding viewport edge without repeat. Both are no-ops in Overview. Help uses bundled 8×13 English BDF labels and suppresses modal input while PTY output continues. Plain Esc closes help without sending a byte; holding it shows a countdown at one second and exits at three seconds, with release cancelling exit. Outside help, Esc is sent once immediately and retains that hold-to-exit timer. Fn+Esc quits immediately. Each startup defaults to 53×16 unless given `--overview` or `--large`; settings and size are not saved. The 1.1.1 help image is a 320×170 native-render capture, not a physical-device photograph.

On 2026-12-03, numbered preview2 checks 1–4 and the subsequent preview3 “other checks” report were received. These historical reports do not independently certify every subtest, performance or long-term stability. Rogue's corner issue remained unfixed in preview3. Private host replay of a copy of the supplied save with unmodified `bsdgames-nonfree 2.17-9build1` reproduced the old defect; after the fix, all 2,000 cells matched reference tmux, including varied input chunking. The original save, map and raw output are not published. These host results and the preview4/5 device reports are distinct from the limited 1.1 confirmation.

**The 1.1 store update is fully distributed, verified at 16:31 JST on 2026-12-04. [PR #1296](https://github.com/CardputerZero/packages/pull/1296) passed official validation and was merged at 16:27:55 JST; Update APT Index also succeeded.** Both public regional registries show ZRTM/ZRTerm 1.1 with review `approved`, the approved three-language descriptions and six screenshots. The APT entry matches the version, size and SHA-256. DEBs retrieved without login from both catalogs' actual download URLs are byte-identical to the approved original; all six official screenshots are 320×170 PNGs and byte-identical to their originals. The first eight-image attempt was rejected by the six-image preflight limit, with no upload, branch or PR from that attempt. The final six images were approved at 16:22 JST; the retry uploaded the DEB and pushed the branch before the PR was created. Approved English, Japanese and Simplified Chinese text and the final images are reflected in `app-builder.json`. Initial store [PR #1094](https://github.com/CardputerZero/packages/pull/1094) was merged on 2026-12-01, and official-main ZRTerm metadata is public. See the [1.1 store record](docs/store-submission-v1.1-ja.md) for reference URLs, the merge SHA and comparison results. No new video is needed for this update; the original subtitled, GPS-stripped video remains preview2 footage and does not document 1.1's new features.

Missing BDF glyphs use installed system fonts only; no Japanese font is bundled or downloaded. IME, scrollback, tabs and copy/paste remain unsupported. Rogue is optional (`sudo apt install bsdgames-nonfree`), not a full-compatibility guarantee. General wide-character REP and complete xterm conformance are not certified. Run ZRTerm as an ordinary user with display/input permissions, not as an unintended root shell.
