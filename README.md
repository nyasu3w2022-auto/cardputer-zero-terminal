# ZRTerm

Cardputer Zero向けのネイティブLinux / LVGLターミナルです。[CardputerZero/Template](https://github.com/CardputerZero/Template)を基に、libvtermと実際のPTYを使用しています。**固定80列×25行の仮想端末を、Overview 80×25／Compact 53×16／Large 40×12で表示します。**

今回のストア向け候補は**`1.1`**です。**preview5から機能変更はなく、版番号と配布文書の整備のみ**です。2026-12-04、ユーザーからpreview5の3画面モードすべてで`a`／`b`／`c`・Sym+T/G等のキーリピート動作OK、Rogue右下角の表示OKとの実機報告を受領しました。Fn操作の原文は「Fn+I/O,H」で、正式な拡大縮小キーFn+I/UのUを今回個別確認済みとは断定しません。Shift+Fn+WASDは今回未検査です。これは全キー・全機能や、版番号変更後の1.1 DEBそのものの実機確認済みを意味しません。[preview5実機確認記録](docs/device-confirmation-v1.1~preview5-ja.md)と[1.1の導入・短い確認](docs/release-1.1-ja.md)を参照してください。通常入力のリピート修正、Rogue右角修正、端ジャンプ、版番号込み10行のヘルプは維持します。OSドライバーが原因と特定したわけではなく、生イベントも未収集です。[preview5キーリピートガイド](docs/key-repeat-preview5-ja.md)は当時の試験手順として保持します。開発ブランチは`feature/help-overview-1.1-preview1`で、mainへの反映、新しいGitHub正式Release、ストア提出・更新はまだ行いません。

2026-12-03、[preview2の番号付きチェック1〜4はすべてOK](docs/device-confirmation-v1.1~preview2-ja.md)との報告に続き、preview3ガイド案内後にユーザーから**「その他の確認項目はOKでした。」**と受領しました。[preview3実機確認記録](docs/device-confirmation-v1.1~preview3-ja.md)は端ジャンプ・ヘルプ等の案内に対するユーザー報告で、各細目の独立確認や全キー・性能・長期安定性の保証ではありません。以前から続くRogueの右角問題はpreview3では未修正です。同じCardputerへSSH接続した場合は正常との報告も受領しました。

添付セーブのコピーを未改変の`bsdgames-nonfree 2.17-9build1`で復元し、実出力を私的領域で再生しました。修正前の症状を再現、修正後は参照tmuxと80×25の全2,000セルが一致し、入力分割を変えても同じ画面です。原本は変更・公開していません。ホストのコア回帰は修正前26件中23成功・3失敗、修正後26/26成功です。これは当該早期折返しのホスト検証であり、実機報告も当該症状に限られます。一般的な全角REP・完全な端末適合性の認証ではありません。

**正式配布済みは1.0、今回のストア向け候補は1.1**です。[v1.0 Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0)、v1.0タグ（参照コミット`13576200e1c57b65e41434e1d632d4c146a03292`）、DEB、対応ソース、ストア提出PR #1094は今回変更しません。2026-11-29の[正式1.0実機確認報告](docs/device-confirmation-v1.0-ja.md)は1.0だけを対象とし、1.1の確認済みを意味しません。

![ZRTermのランチャーアイコン](assets/images/zrterm.png)

## ダウンロード：今回の1.1候補と正式配布済み1.0

今回のストア向け候補の出力先は[ARM64 DEB `zrterm_1.1_arm64.deb`](dist/zrterm_1.1_arm64.deb)です。これはローカルビルド出力への相対リンクです。`dist/`はGit管理対象外のためGitHub上からは取得できず、今回の配布はタスクのDEB添付を使います。新しいGitHub正式Releaseやストア提出・更新はまだ行いません。ビルド・検証の記録先は[1.1版付きログ](docs/test-logs/identity-v1.1.log)です。追加スイート・パッケージの結果、容量・SHAは実際の生成後の検証記録とタスク添付で確認し、未実施の成功や旧版の値を流用しません。[導入・短い確認](docs/release-1.1-ja.md)も参照してください。

正式1.0はGitHub Releaseから[ARM64 DEB](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/zrterm_1.0_arm64.deb)、[対応ソース](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/zrterm-1.0-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/SHA256SUMS)を取得できます。ダウンロード先で`sha256sum -c SHA256SUMS`を実行してください。配布ソースの195ファイルはv1.0タグと一致し、正式配布物は再生成しません。1.0同梱文書と版付きログは生成時点の記録です。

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

- **Fn+H**：ローカルヘルプを開閉。ビルド版番号を含む10行で、版番号以外はキー割当だけを表示します。新しい行は`Shift+Fn+WASD  Jump to edge`です。
- **Fn+Q**：AUTO／MAN切替。長押しで繰り返し切り替えません。
- **通常入力**：文字、Backspace、端末カーソルキーなどは長押しで繰り返し入力され、キーを離すと停止します。preview5で追加した、カーネルのリピートイベントがない場合のタイマー補完を1.1でも維持します。preview5の3モードで`a`／`b`／`c`・Sym+T/G等の動作OK報告を受領済みですが、全キーや解放停止の各細目を独立確認済みとはしません。[実機確認範囲](docs/device-confirmation-v1.1~preview5-ja.md)と[当時の確認手順](docs/key-repeat-preview5-ja.md)を参照してください。
- **Fn+W / A / S / D**：53×16／40×12では上／左／下／右へ1セル手動移動してMANへ切替。長押しリピートあり。Overviewでは無効です。
- **Shift+Fn+W / A / S / D**：53×16／40×12で表示窓を上／左／下／右端へジャンプし、すでに端にいる場合もMANへ切替。押下時だけで長押しリピートなし。Wは`y=0`・`x`維持、Aは`x=0`・`y`維持、Sは`y=25-viewportrows`・`x`維持、Dは`x=80-viewportcols`・`y`維持です。`x`・`y`は表示窓左上の0始まり座標です。Overviewでは無効でAUTO／MANも維持します。
- **Fn+I**：文字を拡大（Overview 80×25 → Compact 53×16 → Large 40×12）。**Fn+U**は逆順に縮小します。端で止まり、循環せず、長押しでも1回の押下につき1段階だけです。PTYは80×25のままです。
- **Fn+F / Z / X / C**：子プロセスへ通常の上／左／下／右キーを送信。**Fn+O / P**のF11／F12も変更しません。
- **Esc**：通常画面では押した時点で子端末へ1回送信。**修飾キーなしで3秒長押しすると終了**します。1秒経過時に残り時間とバーを表示し、3秒までに離せば終了を取り消します。
- **Fn+Esc**：ヘルプ中も含め、即時終了。
- **Ctrl+C**：通常画面では本物の端末Ctrl+C。表示移動には使いません。
- **Shift+Space**：通常のスペース。Ctrl/Altの意味とShift+Tab等は維持します。

ヘルプは子端末に文字列を流さないモーダル画面です。**ヘルプ中の修飾キーなしEscは、子端末へ送らずにヘルプだけを閉じます。その同じEscを押し続ければ、押下から1秒でバー、3秒で終了します。** 離すと終了を取り消しますが、ヘルプは閉じたままです。ヘルプ中は通常キーやパン・端ジャンプ・サイズ切替等を抑制します。一方、PTYのポーリングと出力の取り込みは継続するため、閉じると更新後の端末が見えます。

次のヘルプ画像は1.1の実アプリから保存した320×170のデモ描画です。実機写真ではありません。

![Fn+Hのローカルヘルプ（ZRTerm 1.1のデモ描画）](screenshot/terminal-help.png)

Ctrl/Alt/Shift付きEscは長押し終了を開始しません。途中の修飾キー押下や入力の同期喪失でもカウントダウンを取り消し、SDLではフォーカス喪失でも取り消します。Escリピートは抑制します。通常画面で最初に送ったEscは取り消せませんが、ヘルプを閉じるEscは送信しません。

![長押しEscの残り時間・プログレスバー（実アプリのデモ描画）](screenshot/terminal-exit-countdown.png)

**Sym**は実機の印字どおりです。例：Sym+V=`,`、Sym+B=`.`、Sym+N=`/`、Sym+M=`?`、Sym+K=`\`、Sym+L=`|`。一般的なLinuxキー名ではなくCardputer用の記号表で変換します。

## 表示とフォント

| モード | 本文セル／フォント | 本文の大きさ | ステータス |
| --- | --- | --- | --- |
| Overview 80×25 | 4×6 BDF | 320×150 px（y=0…149）、下に10 pxの空き | 6×10 BDF、y=160…169 |
| Compact 53×16（標準） | 6×10 BDF | 318×160 px、左右1 pxの余白 | 6×10 BDF、y=160…169 |
| Large 40×12 | 8×13 BDF | 320×156 px | 8×13 BDF、y=157…169 |

53×16／40×12の既存の描画寸法は変更しません。Overviewは配置や色、画面全体を確認するための小さい表示で、**細かい文字の可読性は保証しません**。全角は2セルで、表示窓の端ではクリップし、端末の折返し位置は固定80列です。preview4のREP後の早すぎる折返しの局所修正と、既存のREPを行内に制限する方針を1.1でも維持します。preview4の当該症状の解消報告に続き、preview5でRogue右下角の表示OK報告を受領済みです。[実機確認範囲](docs/device-confirmation-v1.1~preview5-ja.md)を参照してください。一般的な全角REP、すべての描画や端末適合性は保証しません。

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

C++17、CMake **3.31以上**、Ninja、SDL2、libpng、libjpeg、fmt、FreeType、zlibが必要です。libvtermは同梱しています。CMakeの数値版、ビルド表示・DEB用の`APP_RELEASE_VERSION`の既定値、app-builderの`version`は`1.1`です。Debianでは`1.1~preview5`より`1.1`が新しい版として並びます。

```sh
sudo apt install build-essential ninja-build libpng-dev libjpeg-dev \
  libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev
cmake --preset linux-x86-64 -DBUILD_TESTING=ON -DAPP_NAME=zrterm \
  -DAPP_DISPLAY_NAME=ZRTerm -DAPP_RELEASE_VERSION=1.1 \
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
  -DAPP_RELEASE_VERSION=1.1 -DAPP_DEBIAN_REVISION=
cmake --build --preset cp0-cross-rel -j 6
cpack --preset cp0-cross-deb
# DEBを実機へ転送し、ZRTermと他のfbdevアプリを終了してから：
sudo apt install ./zrterm_1.1_arm64.deb
zrterm
# 必要な場合：
zrterm --input /dev/input/eventN
zrterm --large
zrterm --overview --show-help
```

出力先は`dist/zrterm_1.1_arm64.deb`です。初回は公式BSP・LVGL、必要に応じてfmtを取得します。既存キャッシュでも上記の版文字列と空の`APP_DEBIAN_REVISION`を明示してください。正式1.0と旧previewの配布物は上書きしません。1.0配布物のバイト一致検査には開発ブランチではなくv1.0のソースを使います。1.1の検証記録先は[版付きログ](docs/test-logs/identity-v1.1.log)、短い実機追加確認は[1.1の案内](docs/release-1.1-ja.md)を参照してください。preview5でRogue右下角の表示OK報告を受領済みですが、再確認する場合は実際のゲーム内ログイン状態・セーブファイルのinodeと更新時刻を確認してください。任意のコピーを復元すれば原本が戻るとは限らないため、データを別途バックアップし、ハードウェア側に残した復旧可能な元データを使ってください。同一ゲーム内でサイズだけ切り替えて比較し、コピーの復元を繰り返さないでください。

標準は`/dev/fb0`で、APPLaunchエントリも同梱します。ランチャー名は`ZRTerm`、実行名とDebian名は`zrterm`、アイコンは`/usr/share/APPLaunch/share/images/zrterm.png`、アセットは`/usr/share/zrterm/`です。DRMは`-DAPP_USE_DRM=ON`で別途ビルドする選択肢で、配布DEBはfbdev版です。

実行は一般ユーザーで行い、画面・evdevの適切なdevice group/udev権限を用意してください。`sudo zrterm`では子シェルもrootになるため推奨しません。キーボードは標準で`EVIOCGRAB`による排他入力を行い、grab失敗時は起動を中止します。`--no-grab`は明示的な診断用で、他プロセスへのキー漏れを防げません。無関係な入力機器を勝手にgrabしません。

終了時は子プロセスグループへ終了シグナルを送り、PTYとキーボードgrabを解放します。シェルの`exit`でも終了します。systemdサービス、maintainer scripts、移行・削除スクリプト、旧名の互換リンク、Conflicts/Replacesは追加しません。旧名パッケージはユーザーが手動削除する方針です。

子シェルと`-- command`は`$HOME`から起動し、子の`HOME`と`PWD`を揃えます。HOME未設定・空ならアカウント情報から取得し、不正なHOMEはエラーにします。GUIのcwdは変えません。相対コマンドはHOME基準になるため、別の場所のファイルには絶対パスを使ってください。

## 正式1.0の履歴・ストア提出

正式1.0は採用済み`0.1.7-preview2`と同じ機能です。2026-11-29、ユーザーから正式DEBの実機確認完了・問題なしとの報告を受領しました。preview2で受領した53×16／40×12、Esc短押し・1秒後のバー・解除取消・3秒終了、およびFn+Q／Fn+WASDを含む通常利用の報告とは区別します。Fn+Escの個別確認、全キー・性能・長期安定性の検証を意味しません。[リリースノート](docs/release-notes-ja.md)と[実機確認記録](docs/device-confirmation-v1.0-ja.md)を保持します。

2026-11-29の[ストア提出記録](docs/store-submission-v1.0-ja.md)では、[PR #1094](https://github.com/CardputerZero/packages/pull/1094)はopen・未merge、公式CI成功、運営の確認・手動merge待ちでした。**これは当時の記録で、今回PRの現在の状態は再照会していません。** ストア掲載や共有コード`ZRTM`の確保確定を意味しません。英語字幕付き・GPS情報除去済みの[提出動画](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)はpreview2撮影で、1.0と機能同一と明記済みです。今回の1.1候補作成ではPR更新は行いません。

## 制限・文書・ライセンス

IME、スクロールバック、タブ、選択・コピー／貼り付け、設定・表示サイズの永続保存は未対応です。Shift+Fn+WASDは片軸の端ジャンプで、角へ移動する専用キー割当はありません。永続設定・サイズ保存と角へのキー割当は今後の判断事項で、1.1には含めません。REPの早期折返しの局所修正に関してはpreview4で当該Rogue症状の解消、preview5で右下角の表示OKとの実機報告を受領済みです。preview5の通常キーリピートは3モードで`a`／`b`／`c`・Sym+T/G等の動作OK報告を受領済みですが、全キーや1.1 DEB自体の実機検証ではありません。`TERM=xterm-256color`として`ncurses-term`に依存し、一般的な全角REPや完全なxterm互換性は保証しません。

現行の仕様・確認依頼は本書と[1.1の案内](docs/release-1.1-ja.md)、最新の受領状態は[preview5実機確認記録](docs/device-confirmation-v1.1~preview5-ja.md)を優先してください。[preview5キーリピート手順](docs/key-repeat-preview5-ja.md)は現在の受領状況を追記し、元の試験手順を履歴として保持します。preview4のRogue修正範囲は[preview4の手順](docs/rogue-wrap-preview4-ja.md)と[実機確認記録](docs/device-confirmation-v1.1~preview4-ja.md)、共通の詳細確認は[preview1の手順](docs/help-overview-preview1-ja.md)を参照してください。2026-12-03の受領報告は[preview2実機確認記録](docs/device-confirmation-v1.1~preview2-ja.md)と[preview3実機確認記録](docs/device-confirmation-v1.1~preview3-ja.md)に記載します。旧[preview3ガイド](docs/edge-jump-preview3-ja.md)等の「未確認」、[初期設計](docs/design-ja.md)、旧表示画像、版付き検証ログは当時の記録として残します。[識別名の整理](docs/identity-ja.md)と[リリースノート](docs/release-notes-ja.md)の旧節も履歴として保持します。

アプリ、LVGL、libvtermはMIT、端末用X11 BDFはpublic domainです。Templateの著作権表示を維持し、LVGLの全文通知もDEBへ同梱します。詳細は[third_party/README.md](third_party/README.md)と同梱通知を参照してください。旧Phosphorへの全文通知は追補済みです。旧Releaseの23添付資産は公開対象から除外済みで、旧Releaseのタイトル・説明・タグ・Git履歴は履歴として保持しています。アイコンは本アプリ向けにAI生成した256×256画像です。リポジトリ名とURLは変更しません。

## English summary

ZRTerm is a native Linux/LVGL terminal for Cardputer Zero. The current **store-targeted DEB candidate is `1.1`**, with **no functional changes from preview5**; only the version number and distribution documentation are updated. On 2026-12-04, the user reported key-repeat operation OK for `a`/`b`/`c` and Sym+T/G in all three display modes, and Rogue’s lower-right corner displaying correctly. The Fn portion of the original report reads **“Fn+I/O,H”**; the documented size controls are Fn+I/U, but **Fn+U is not claimed as individually verified in this report**. Shift+Fn+WASD was explicitly not tested. This is a preview5 device report, not all-key/all-feature coverage or hardware verification of the newly numbered 1.1 DEB. See the [preview5 device record](docs/device-confirmation-v1.1~preview5-ja.md) and [1.1 installation and short follow-up checks](docs/release-1.1-ja.md). The ordinary held-key repeat fix and Rogue right-edge fix are retained. App-level timed repeat is used when kernel repeat events are unavailable, without double repeating; this does not identify an OS/driver cause or claim hardware-event telemetry. General wide-character REP or complete terminal conformance is not certified. Shift+Fn+WASD edge jumps and ten-line Fn+H help are retained. Overview 80×25, Compact 53×16 and Large 40×12 are unchanged; the PTY remains 80×25. Each startup defaults to 53×16 unless given `--overview` or `--large`; size/settings are not saved. CMake's numeric version, the `APP_RELEASE_VERSION` default and app-builder's `version` are `1.1`, which Debian sorts after `1.1~preview5`.

Ordinary terminal text, Backspace, cursor arrows, keypad and Sym input repeat while held and stop on release. Fn+I enlarges text (80×25 → 53×16 → 40×12); Fn+U reverses it. Each press moves one step, without key-repeat or wrapping at the ends. AUTO follows the terminal cursor; MAN pans without moving it. Fn+Q switches AUTO/MAN. Normal Fn+WASD pans one cell with repeat and enters MAN in Compact/Large. Shift+Fn+W sets `y=0` while preserving `x`; A sets `x=0` while preserving `y`; S sets `y=25-viewportrows` while preserving `x`; D sets `x=80-viewportcols` while preserving `y`. Here `x`/`y` are the zero-based viewport origin. Edge jumps are press-only, do not repeat, and enter MAN even when already at that edge. In Overview, both normal pans and edge jumps are no-ops and preserve AUTO/MAN. Leaving Overview in MAN restores the previous position, clamped to the new viewport; AUTO resumes normal cursor following. This is not scrollback. Existing Compact/Large geometry is unchanged. Overview uses 4×6 cells (320×150), a 10-pixel gap, and a 6×10 status band at y=160–169; tiny-text legibility is not guaranteed.

Help always uses bundled 8×13 BDF English labels, independent of system fonts. Fn+H toggles it. Plain Esc closes help **without sending a byte to the child**; keeping that same Esc held shows the countdown at 1 second and exits at 3 seconds. Releasing cancels exit. Ordinary modal input, including edge jumps, is suppressed while PTY polling/output continues. Outside help, Esc is sent once immediately and has the same hold-to-exit timer. Fn+Esc always quits immediately. Fn+FZXC sends arrows, Fn+O/P remains F11/F12, and normal Sym/Ctrl+C/Shift+Space input is preserved. Persistent settings/size and dedicated corner bindings remain future decisions, outside 1.1.

On **2026-12-03**, the user reported that numbered preview2 checks 1–4 were all OK, then reported “the other checks were OK” after the preview3 edge-jump/help guide. See the [preview2 report](docs/device-confirmation-v1.1~preview2-ja.md) and [preview3 report](docs/device-confirmation-v1.1~preview3-ja.md). This does not independently confirm every subtest or imply all-key, performance or long-term-stability coverage. The longstanding Rogue corner issue remained unfixed in preview3; the user also reported normal output over SSH to the same Cardputer. Using a copy of the supplied save and unmodified `bsdgames-nonfree 2.17-9build1`, private host replay reproduced the old defect; the fixed grid matched reference tmux in all 2,000 cells, including varied input chunking. The original save is unchanged and neither the save nor its map/raw output is published. These historical preview2/3 reports are distinct from [preview4 confirmation](docs/device-confirmation-v1.1~preview4-ja.md) of the Rogue issue and the latest preview5 key-repeat/corner report.

The [1.1 ARM64 DEB output](dist/zrterm_1.1_arm64.deb) is a local Git-ignored artifact; use this task's attachment, not the GitHub relative link. The build/test log destination is [identity-v1.1.log](docs/test-logs/identity-v1.1.log); suite/package results, sizes and hashes must come from completed verification, not old versions. Install with `sudo apt install ./zrterm_1.1_arm64.deb`, then run `zrterm` as an ordinary user. The short 1.1 follow-up checks are the help version and shell `a` repeat/stop-on-release; these are requests, not completed results. The existing preview5 Rogue corner OK report is retained. For Rogue rechecks, verify actual in-game login state and save-file inode/mtime; an arbitrary restored copy may not restore the original. Back up data separately, use the hardware-side recoverable original, compare sizes within one game session and avoid repeated copy restores. Work belongs to `feature/help-overview-1.1-preview1`, not main; **no new GitHub formal Release or store submission/update is included yet**. The formally distributed **1.0** remains in the [v1.0 Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0), with its tag, DEB and source unchanged and not regenerated. The user's 2026-11-29 device confirmation applies only to 1.0. Store [PR #1094](https://github.com/CardputerZero/packages/pull/1094) is unchanged: the 2026-11-29 record reported it open/unmerged with CI passed, awaiting maintainer review/manual merge; **its current live status was not rechecked for this work**. This is not a claim of store listing or secured share code `ZRTM`.

Missing BDF glyphs in terminal content use installed system fonts only; no Japanese font is bundled or downloaded. IME, scrollback, tabs and copy/paste remain unsupported. Rogue is an optional external command (`sudo apt install bsdgames-nonfree`), not a full-compatibility guarantee. Run ZRTerm as an ordinary user with display/input permissions, not as an unintended root shell.
