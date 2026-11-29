# ZRTerm

Cardputer Zero 向けのネイティブ Linux / LVGL ターミナルです。[CardputerZero/Template](https://github.com/CardputerZero/Template) をベースに、libvterm と実際の PTY を使用しています。仮想画面と子プロセスの端末サイズは常に **80列×25行**。液晶にはカーソル近傍の **50列×15行**、または **40列×12行**を表示します。

v0.1.4では表示名 **ZRTerm** に加え、実行名・パッケージ名・設定とアセットの識別名も **zrterm** に統一しました。アイコンは大きな仮想画面、水色の小さな表示窓、移動矢印で「部分表示してスクロールする」特徴を表します。[名前の整理と検証結果](docs/identity-ja.md) を参照してください。v0.1.3に追加した旧パッケージの自動削除・置換情報は、ユーザーの最新方針に合わせて取り除きました。最下段のAUTO/MAN色とSym修正は維持しています。v0.1.1のSym修正はユーザーによる実機確認済みですが、今回の改名・アイコン変更はこちらでは実機未確認です。

![ZRTermのランチャーアイコン](assets/images/zrterm.png)

以下は実装から保存した320×170のANSIデモ描画です。実機の写真ではありません。

![50×15・6×10フォント](screenshot/terminal-50x15.png)

![40×12・8×13フォント](screenshot/terminal-40x12.png)

MANモードではステータスラインがオレンジ系になります。

![50×15・MANモード](screenshot/terminal-50x15-man.png)

ユーザーの2026-11-28の判断により、v0.1.5の欠字限定システムフォント補完を採用しました。v0.1.6ではその実装を維持し、子シェルの起動ディレクトリを`$HOME`へ揃え、Shift+Spaceを通常のスペースとして送信するように修正しました。追加の日本語フォントは同梱せず、既存ASCII・罫線・Fn操作は維持します。既存のv0.1.4／v0.1.5タグと配布成果物は変更しません。[リリースノート](docs/release-notes-ja.md)と[ストア準備状況](docs/store-readiness-ja.md)を参照してください。

## 表示と操作

50×15 は6×10ピクセルの X11 ビットマップフォントで300×150ピクセルを使用します。40×12 は8×13フォントで320×156ピクセルです。既存BDF字形は引き伸ばさず、従来の1ビット描画を維持します。欠字補完だけはFreeTypeのアンチエイリアス付き字形を固定セル内へ配置します。下端には `AUTO` / `MAN`、表示サイズ、仮想画面の表示範囲を表示します。範囲外のカーソルは `C列,行` で示します。

最下段は端末内容とは別のステータスラインです。**AUTO（追従ON）は水色の文字と青みのある暗い背景、MAN（追従OFF）はオレンジの文字と茶系の暗い背景**になります。Fn+Qの切替、Fn+W/A/S/Dのパン、表示サイズ変更でも現在のモードに合わせて更新します。子プロセスが使うANSI色は変更しません。

- **Fn+Q**: カーソル追従のON/OFF。長押しで繰り返し切り替えません。
- **Fn+W / A / S / D**: 上 / 左 / 下 / 右へ表示範囲を1セル移動。長押しリピートあり。操作すると追従はOFFになります。
- **Fn+I**: 40×12、**Fn+U**: 50×15を選択。同じ操作の繰り返しでも循環しません。
- **Fn+F / Z / X / C**: 子プロセスへ通常の上 / 左 / 下 / 右キーを送信。
- **Fn+Esc**: アプリを終了。**Esc単独**は子プロセスへ送信します。
- **Ctrl+C**: 本物の端末Ctrl+C。表示移動には使いません。
- **Shift+Space**: 通常のスペース。CSI-uの文字列を送信しません。Ctrl/Altの意味とShift+Tab等は維持します。

**Sym**は実機の印字どおりに入力します。例: Sym+V=`,`、Sym+B=`.`、Sym+N=`/`、Sym+M=`?`、Sym+K=`\`、Sym+L=`|`。NumLockなどのLinuxキー名ではなく、Cardputer専用の記号表で変換します。

追従OFFは、通常の入力、時間経過、ズーム変更では解除されません。ズームしてもPTYのサイズは変わらず、子プロセスへSIGWINCHを送りません。手動移動はスクロールバックではありません。表示中の内容は引き続き更新されます。

自動追従は出力バッチの最終カーソルが可視のときだけ動きます。余白は50×15で左右5列・上下2行、40×12で左右4列・上下2行です。表示位置は仮想画面内に制限されます。

## システムフォント補完の比較

通常起動では、既存BDFにない文字だけをシステムのNoto CJK等で補います。日本語用TTC faceを優先し、字形を上限付きキャッシュへ保持します。フォントがない場合も端末は起動し、従来の欠字表示と`NO FONT`警告へ戻ります。かな＋結合濁点・半濁点は描画時の合成を行いますが、任意の言語の組版や絵文字の完全対応ではありません。

```sh
# 日本語を入力せずに字形を比較できるデモ。Fn+I/Uでサイズ切替。
zrterm --japanese-demo
# 初めから大きい表示
zrterm --japanese-demo --large
# 従来のBDFだけの表示と比較
zrterm --japanese-demo --no-system-font
# システムに存在する別のフォントファイルを明示指定
zrterm --system-font /usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc
```

アプリはフォントをダウンロード・インストールしません。compactでは複雑な漢字が小さくなるため、日本語文の読み取りにはlargeも利用してください。現行アプリのpiユーザーでの起動はユーザー確認済みです。

補完の現実装は2026-11-28にユーザーが採用を決定しました。上記の比較用デモと補完OFFオプションは引き続き利用できます。開発側による実機接続テストや、定量的な性能測定を行ったという意味ではありません。

## Linuxデスクトップでビルド

C++17、CMake **3.31以上**、Ninja、SDL2、libpng、libjpeg、fmt、FreeType、zlibが必要です。libvtermは同梱されているため別途インストール不要です。

```sh
sudo apt install build-essential ninja-build libpng-dev libjpeg-dev \
  libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev
# UbuntuなどのCMakeが古い場合は、別途3.31以上を用意してください。
cmake --preset linux-x86-64 -DBUILD_TESTING=ON -DAPP_NAME=zrterm
cmake --build --preset linux-x86-64-dbg -j 6
ctest --test-dir build/linux-x86-64 -C Debug --output-on-failure
./build/linux-x86-64/Debug/zrterm
```

SDLシミュレータでは **右AltをFnとして押しながら**操作します。画面上の仮想FnキーをクリックしてからQなどをクリックする方法も使えます。通常の入力はSDLのUTF-8テキスト入力を使います。macOS/Windowsのテンプレート用プリセットは残していますが、このPTY/evdev実装の対応対象はLinuxです。

```sh
# ANSIデモ（子シェルを起動しない）
./build/linux-x86-64/Debug/zrterm --demo
# 指定コマンドを起動
./build/linux-x86-64/Debug/zrterm -- /bin/sh -lc 'stty size; exec /bin/sh'
# ネイティブ320×170フレームを保存
./build/linux-x86-64/Debug/zrterm --demo \
  --capture /tmp/terminal.png --state-file /tmp/terminal.json
```

## ARM64パッケージ

```sh
sudo apt install crossbuild-essential-arm64 dpkg-dev
cmake --preset cp0-cross -DAPP_NAME=zrterm
cmake --build --preset cp0-cross-rel -j 6
cpack --preset cp0-cross-deb
# または cmake --workflow --preset cp0-cross-package
```

初回はテンプレートの仕組みにより公式BSPとLVGL、必要に応じてfmtを取得します。出力は `dist/zrterm_0.1.6-rev1_arm64.deb` です。新パッケージのファイル名は公式推奨の形式へ揃えました。上の `-DAPP_NAME` は旧ビルドキャッシュを再利用する場合にも新しい識別名を使うための指定です。表示名が古いキャッシュでは `-DAPP_DISPLAY_NAME=ZRTerm` も指定してください。

実機へファイルを転送し、実機上でインストールします。この開発作業では実機への転送・インストールは行っていません。

```sh
sudo apt install ./zrterm_0.1.6-rev1_arm64.deb
zrterm
# 自動検出で内部キーボードを発見できない場合
zrterm --input /dev/input/eventN
# 起動時に大きい文字を選択
zrterm --large
```

標準では `/dev/fb0` を使用します。fbdevを使用中の他のアプリを終了してから起動してください。APPLaunch用エントリも同梱します。DRMは `-DAPP_USE_DRM=ON` で別途ビルドするオプションで、リリースパッケージはfbdev版です。

ランチャーには `Name=ZRTerm`、`Exec=/usr/bin/zrterm`、`Icon=share/images/zrterm.png` を指定します。実際の画像は `/usr/share/APPLaunch/share/images/zrterm.png`、フォント等は `/usr/share/zrterm/` にインストールします。旧パッケージはユーザーが手動で削除してから新版を導入してください。自動削除・置換のパッケージ情報、移行処理、旧名の互換リンクは含めません。旧予約設定は新アプリから参照しません。

キーボードは標準で `EVIOCGRAB` による排他的入力です。Fn操作が音量・輝度操作として他プロセスにも届くことを防ぐため、grab失敗時は起動を中止します。`--no-grab` は明示的な診断用縮退モードであり、他プロセスへのキー漏れを防げません。内部キーボードの自動検出はCardputer/TCA8418らしい機器に限定し、無関係な入力機器を勝手にgrabしません。

画面とevdevへの読み書き権限を用意してください。安易に `sudo` で起動すると**子シェルもroot**になります。アプリは呼び出したユーザーの権限でシェルを起動し、ログインや権限分離を提供しません。一般ユーザー向けの適切なdevice group/udev設定を推奨します。systemdサービスは標準でインストールしません。

終了すると子プロセスグループへ終了シグナルを送り、PTYとキーボードgrabを解放します。シェルの `exit` でもアプリは終了します。

子シェルと`-- command`で起動するコマンドは、ランチャーの作業ディレクトリに関係なく`$HOME`から開始します。子プロセスの`HOME`と`PWD`も同期します。`HOME`が未設定または空なら起動ユーザーのアカウント情報からホームを取得します。指定された`HOME`が相対パス、存在しないディレクトリ、アクセスできない場所の場合は起動エラーを表示し、別の場所で勝手にシェルを開始しません。GUI本体の作業ディレクトリは変えないので、相対アセット・キャプチャの基準位置は維持します。`-- ./script`等の相対コマンドはHOME基準になるため、別の場所のファイルには絶対パスを使ってください。

## 制限と構成

日本語IME、日本語グリフの網羅、スクロールバック、選択・コピー、タブ、フォント設定の保存は今回の範囲外です。同梱BDFにない文字はシステムフォントで補いますが、そこにも字形がなければ従来の `?` になります。全角は2セルを維持します。`TERM=xterm-256color` を設定するため、端末定義用の `ncurses-term` をパッケージ依存に含めています。完全なxterm互換性を保証するものではありません。

`src/model/terminal_model.*` がlibvtermの80×25モデル、`terminal_viewport.*` が追従・表示位置、`src/platform/pty_session.*` が実PTY、`terminal_input.*` / `terminal_keymap.*` がevdev入力を担当します。ViewModelがローカル操作と子プロセス入力を分離し、`src/view/screens/terminal_screen.*` が320×170のピクセルをLVGLへ描画します。未使用だったTemplateのデモ画面・基底クラス・専用ウィジェットは削除し、端末とシミュレータが実際に使う経路だけを残しています。

mainの整理後は、実際には読み込んでいなかった予約設定ファイルとそのインストール処理を削除しました。設定は起動引数で指定します。永続的なアプリ設定は保存していません。今後追加する場合は `$HOME/.config/zrterm/` を使用する方針です。過去にインストール済みの設定ファイルを削除する処理は追加しません。

`app-builder.json` の識別情報はこのパッケージに合わせています。`store` は未公開の準備用メタデータです。共有コード `ZRTM` をユーザー承認で設定しましたが、予約・公開済みという意味ではありません。公式ポリシーのローカル検証と実機レビューは別です。今回の公開先はユーザー所有の**非公開GitHubリポジトリ**だけで、ストア公開は行っていません。

## License / provenance

アプリはMIT。テンプレートの著作権表示を維持しています。libvtermはMIT、端末用X11ビットマップフォントはpublic domainです。詳細は [third_party/README.md](third_party/README.md) と同梱ライセンスを参照してください。

`assets/images/zrterm.png` はこのアプリ向けにAI生成した、仮想画面の一部分を表示して移動することを表す256×256アイコンです。テンプレートのHello World画像ではありません。リポジトリURLと過去の検証記録は改名せず履歴として保存します。

## English summary

ZRTerm is a native Linux/LVGL terminal for Cardputer Zero. Its command and Debian package name are now zrterm. The icon shows a small movable viewport within a larger virtual text screen. The PTY remains fixed at 80×25 with 50×15 or 40×12 cursor-following viewports. AUTO status is blue; MAN is amber. Fn+Q toggles follow, Fn+WASD pans, Fn+I/U selects large/compact, Fn+FZXC sends terminal arrows, and Fn+Esc exits. Ctrl+C remains terminal input. The user confirmed the v0.1.1 Sym fix on hardware; the new identity/icon still requires hardware confirmation. The repository URL and historical evidence are deliberately unchanged. Run with ordinary-user display/input permissions rather than starting an unintended root shell.

The user adopted v0.1.5's missing-glyph-only installed-system-font fallback on 2026-11-28. v0.1.6 retains it, starts the child shell/command in HOME (without changing the GUI cwd), and sends Shift+Space as an ordinary space while retaining Ctrl/Alt behavior. No Japanese font is bundled or downloaded. Adoption is not a developer-side hardware performance benchmark.

## SDL/PTY integration tests

ウィンドウ操作と実PTYを使う統合テストは、Linux上のXvfb・xdotool・libXtst・Vim・Python3で再実行できます。通常のビルド/実行ではこれらのテスト用依存は不要です。

```sh
sudo apt install xvfb xdotool libxtst6 vim python3-pil
xvfb-run -a python3 tests/test_simulator.py
# Noto CJKが既に存在する環境で、補完ON/OFFと日本語字形を比較
xvfb-run -a python3 tests/test_japanese_rendering.py
# 特定のケースのみ
xvfb-run -a python3 tests/test_simulator.py --only 'PTY size'
```

テストのFn操作は単一の右Alt実キーコードをXTestで注入します。名前付きの `xdotool Alt_R` がXvfbで余計な左Altを補助注入するケースを避け、実アプリのAlt入力を誤って除去しないためです。テスト成果物は `build/simulator-tests/` に保存します。
