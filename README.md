# ZRTerm

Cardputer Zero向けのネイティブLinux / LVGLターミナルです。[CardputerZero/Template](https://github.com/CardputerZero/Template)を基に、libvtermと実際のPTYを使用しています。**80列×25行の仮想端末の一部分を、53列×16行または40列×12行の表示窓で使います。**

現行正式版は**1.0**です。採用済み0.1.7-preview2と同じ機能を、版番号・配布文書・ライセンス通知を整えて[GitHub Release v1.0](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0)で公開しています。旧Releaseの23添付資産は公開対象から除外し、旧Releaseのタイトル・説明・タグ・Git履歴は履歴として保持しています。2026-11-29、正式ストア提出[PR #1094](https://github.com/CardputerZero/packages/pull/1094)を作成済みで、open・未mergeです。公式CIは成功し、運営の実機動画・内容確認と手動merge待ちで、ストア掲載完了ではありません。同日、正式1.0 DEBの実機確認完了・問題なしとのユーザー報告を受領しました。

正式1.0の[実機確認報告](docs/device-confirmation-v1.0-ja.md)と、preview2で受領した53×16／40×12、短いEsc、約1秒保持でのバー表示と途中解除、約3秒保持での終了の報告を区別して保持しています。preview2ではFn+QとFn+WASDを含む通常利用にも不具合は報告されていません。Fn+Escの個別確認、全キー・性能・長期安定性の検証を意味しません。履歴は[リリースノート](docs/release-notes-ja.md)を参照してください。英語字幕付き・GPS情報除去済みの実機紹介動画は[提出PRコメント](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)へ投稿済みです。撮影時の版はpreview2で、1.0と機能が同じであることを明記しています。

![ZRTermのランチャーアイコン](assets/images/zrterm.png)

## 1.0のダウンロード

GitHub Releaseから[ARM64 DEB](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/zrterm_1.0_arm64.deb)、[対応ソース](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/zrterm-1.0-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.0/SHA256SUMS)を取得できます。ダウンロード先で`sha256sum -c SHA256SUMS`を実行してください。

配布ソースの195ファイルは[v1.0タグ](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/tree/v1.0)と全て一致します。mainにはその後の文書・掲載画像の整理を含みますが、検証済みDEBとソースアーカイブは再生成していません。同梱文書や版付きログの「GitHub未同期」や実機確認待ちは生成時点の記録であり、現在の状態は本書を参照してください。

## 自動追従と手動スクロール

**AUTO**では、端末のカーソルが見えるように表示窓が自動で移動します。**MAN**では自動追従を止め、端末のカーソルを動かさずに仮想画面の別の場所を確認できます。MANでも端末内容は更新され続けます。Fn+Qで両モードを切り替え、Fn+W/A/S/Dで手動移動するとMANになります。通常の入力、時間経過、表示サイズ変更では勝手にAUTOへ戻りません。

最下段は端末内容とは別のステータス行です。モード名に加え、AUTOは水色の文字と青みのある暗い背景、MANはオレンジの文字と茶系の暗い背景で区別します。表示サイズと仮想画面の表示範囲も示し、範囲外のカーソルは`C列,行`で表示します。子プロセスのANSI色は変更しません。手動移動は過去の出力をさかのぼるスクロールバックではありません。

以下は実アプリが保存した320×170のデモ描画で、実機写真ではありません。

![53×16・AUTO](screenshot/terminal-53x16.png)

![53×16・MAN](screenshot/terminal-53x16-man.png)

![40×12表示窓](screenshot/terminal-40x12.png)

## キー操作

- **Fn+Q**：AUTO／MAN切替。長押しで繰り返し切り替えません。
- **Fn+W / A / S / D**：上／左／下／右へ1セル手動移動し、MANへ切替。長押しリピートあり。
- **Fn+I**：40×12、**Fn+U**：53×16を選択。仮想端末とPTYは80×25のままです。
- **Fn+F / Z / X / C**：子プロセスへ通常の上／左／下／右キーを送信。
- **Esc**：押した時点で子端末へ1回送信。**修飾キーなしで3秒長押しするとアプリを終了**します。1秒経過時に残り時間とプログレスバーを表示し、3秒までに離せば終了を取り消します。
- **Fn+Esc**：従来どおり即時終了。
- **Ctrl+C**：本物の端末Ctrl+C。表示移動には使いません。
- **Shift+Space**：通常のスペース。Ctrl/Altの意味とShift+Tab等は維持します。

Ctrl/Alt/Shift付きEscは長押し終了を開始しません。途中で修飾キーを押した場合や入力の同期が失われた場合もカウントダウンを取り消します。長押し中のEscリピートは抑制しますが、最初のEscは端末に届くため、取消によって端末側のEsc操作まで取り消すわけではありません。SDLではフォーカス喪失でも取り消します。

![長押しEscの残り時間・プログレスバー（実アプリのデモ描画）](screenshot/terminal-exit-countdown.png)

**Sym**は実機の印字どおりです。例：Sym+V=`,`、Sym+B=`.`、Sym+N=`/`、Sym+M=`?`、Sym+K=`\`、Sym+L=`|`。NumLock等の一般的なLinuxキー名ではなくCardputer用の記号表で変換します。

## 表示とフォント

53×16は6×10のBDFビットマップフォントで本文318×160ピクセル、左右1ピクセルの黒い余白、最下段10ピクセルのステータス行を使います。40×12は8×13 BDFで本文320×156ピクセルです。全角は2セルで、表示窓の端ではクリップし、実際の折返し位置は80列目を維持します。

欧文や記号は同梱BDFを優先し、日本語などBDFにない文字だけをインストール済みシステムNoto CJK等からFreeTypeで補います。日本語フォントは同梱・ダウンロード・インストールしません。フォントがなければ従来の欠字表示と`NO FONT`警告になります。かな＋結合濁点・半濁点は合成しますが、任意言語の組版や絵文字の完全対応ではありません。複雑な漢字には40×12も利用してください。

```sh
zrterm --japanese-demo
zrterm --japanese-demo --large
zrterm --japanese-demo --no-system-font
zrterm --system-font /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
```

## おまけ：Rogue

Rogueもある程度遊べます。ZRTermには同梱せず、必須依存にも含めません。利用する場合だけ、実機のOS・APT設定で取得できることを確認して導入してください。完全な互換性の保証ではありません。

```sh
sudo apt install bsdgames-nonfree
/usr/games/rogue
```

## Linuxデスクトップでビルド・検証

C++17、CMake **3.31以上**、Ninja、SDL2、libpng、libjpeg、fmt、FreeType、zlibが必要です。libvtermは同梱しています。

```sh
sudo apt install build-essential ninja-build libpng-dev libjpeg-dev \
  libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev
cmake --preset linux-x86-64 -DBUILD_TESTING=ON -DAPP_NAME=zrterm \
  -DAPP_DISPLAY_NAME=ZRTerm -DAPP_DEBIAN_REVISION=
cmake --build --preset linux-x86-64-dbg -j 6
ctest --test-dir build/linux-x86-64 -C Debug --output-on-failure
./build/linux-x86-64/Debug/zrterm
```

SDLでは**右AltをFnとして押しながら**操作するか、画面上の仮想キーボードを使います。通常の入力はSDLのUTF-8テキスト入力です。macOS/WindowsのTemplate用プリセットは残っていますが、このPTY/evdev実装の対象はLinuxです。

```sh
./build/linux-x86-64/Debug/zrterm --demo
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
  -DAPP_DEBIAN_REVISION=
cmake --build --preset cp0-cross-rel -j 6
cpack --preset cp0-cross-deb
# 実機でZRTermと他のfbdevアプリを終了してから：
sudo apt install ./zrterm_1.0_arm64.deb
zrterm
# 必要な場合：
zrterm --input /dev/input/eventN
zrterm --large
```

1.0の出力先は`dist/zrterm_1.0_arm64.deb`です。初回は公式BSP・LVGL、必要に応じてfmtを取得します。既存キャッシュでも`-DAPP_DEBIAN_REVISION=`を明示し、DEBの版数を接尾辞なしの`1.0`にします。preview1・preview2・旧v0.1.6の成果物は上書きせず保存します。最終容量・SHAはReleaseの`SHA256SUMS`で確認してください。Linux／ARM64ビルド、CTest6/6、SDL／実PTY29/29、日本語描画61/61、パッケージ検査13/13の実測結果は[専用ログ](docs/test-logs/identity-v1.0.log)へ保存済みです。配布済みDEBと同梱文書のバイト一致検査には、後続文書を含むmainではなくv1.0のソースを使います。

標準は`/dev/fb0`で、APPLaunchエントリも同梱します。ランチャー名は`ZRTerm`、実行名とDebian名は`zrterm`、アイコンは`/usr/share/APPLaunch/share/images/zrterm.png`、アセットは`/usr/share/zrterm/`です。DRMは`-DAPP_USE_DRM=ON`で別途ビルドする選択肢で、配布DEBはfbdev版です。

実行は一般ユーザーで行い、画面・evdevの適切なdevice group/udev権限を用意してください。`sudo zrterm`では子シェルもrootになるため推奨しません。キーボードは標準で`EVIOCGRAB`による排他入力を行い、grab失敗時は起動を中止します。`--no-grab`は明示的な診断用で、他プロセスへのキー漏れを防げません。無関係な入力機器を勝手にgrabしません。

終了時は子プロセスグループへ終了シグナルを送り、PTYとキーボードgrabを解放します。シェルの`exit`でも終了します。systemdサービス、maintainer scripts、移行・削除スクリプト、旧名の互換リンク、Conflicts/Replacesは追加しません。旧名パッケージはユーザーが手動削除する方針です。

子シェルと`-- command`は`$HOME`から起動し、子の`HOME`と`PWD`を揃えます。HOME未設定・空ならアカウント情報から取得し、不正なHOMEはエラーにします。GUIのcwdは変えません。相対コマンドはHOME基準になるため、別の場所のファイルには絶対パスを使ってください。

## 制限・文書・ライセンス

IME、スクロールバック、タブ、選択・コピー／貼り付け、設定の永続保存は未対応です。`TERM=xterm-256color`として`ncurses-term`に依存しますが、完全なxterm互換性は保証しません。現行の表示・入力仕様は本書とリリースノートを優先し、[初期設計](docs/design-ja.md)、旧表示画像、版付き検証ログは当時の記録として残します。[識別名の整理](docs/identity-ja.md)と[ストア準備状況](docs/store-readiness-ja.md)も参照してください。

アプリ、LVGL、libvtermはMIT、端末用X11 BDFはpublic domainです。Templateの著作権表示を維持し、LVGLの全文通知もDEBへ同梱します。詳細は[third_party/README.md](third_party/README.md)と同梱通知を参照してください。履歴中の旧Phosphorへの全文通知は追補済みです。GitHubリポジトリは公開中で、旧Releaseの23添付資産は公開対象から除外済みです。旧Releaseのタイトル・説明・タグ・Git履歴は履歴として保持しています。アイコンは本アプリ向けにAI生成した256×256画像です。リポジトリ名とURLは変更しません。共有コード`ZRTM`はストア提出済みですが、掲載・確保確定ではありません。提出PRは動画投稿・公式CI成功後の運営確認と手動merge待ちです。正式1.0の実機確認完了・問題なしとのユーザー報告を受領済みです。

## English summary

ZRTerm is a native Linux/LVGL terminal for Cardputer Zero. Its 80×25 PTY is viewed through a movable 53×16 or 40×12 viewport. AUTO follows the terminal cursor; MAN lets you inspect another area without moving that cursor. Fn+Q switches modes, Fn+WASD pans and enters MAN, and the separate status band is blue for AUTO or amber for MAN. This is not scrollback. Fn+I/U selects the size, Fn+FZXC sends terminal arrows, and Ctrl+C remains terminal input. Esc is sent immediately; hold unmodified Esc for 3 seconds to exit, with a remaining-time overlay after 1 second and release-to-cancel. Fn+Esc still exits immediately.

Version `1.0` is publicly available in the [v1.0 GitHub Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0), with the same functionality as the accepted preview2. The source archive matches every file in the v1.0 tag; main has later documentation and listing-image maintenance. The validated release artifacts remain unchanged. The repository is public, and the 23 attachments on older Releases are excluded; their titles, descriptions, tags, and Git history remain as history. The app was submitted to the store on 2026-11-29 in [PR #1094](https://github.com/CardputerZero/packages/pull/1094), which is open and unmerged. Both official CI checks passed, and the DEB copied to official staging has the original SHA-256. As a first submission of a new app, it awaits maintainer review of the device video and content, followed by a manual merge; it is not yet listed, and share code `ZRTM` is not confirmed as secured. The English-subtitled, GPS-stripped demo was [posted to the PR](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024), explicitly noting that it was filmed with preview2, which has the same functionality as 1.0. The user confirmed final 1.0 DEB testing on Cardputer Zero with no issues on 2026-11-29. Earlier detailed device reports were recorded with preview2. These reports do not establish individual Fn+Esc, all-key, performance, or long-term stability testing. Missing BDF glyphs use installed system fonts only; no Japanese font is bundled or downloaded. Rogue is playable to some extent as an optional external command (`sudo apt install bsdgames-nonfree`), without a full-compatibility guarantee. Run ZRTerm as an ordinary user with display/input permissions, not as an unintended root shell.
