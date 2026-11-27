# ZRTerm — Cardputer Zero Terminal

Cardputer Zero 向けのネイティブ Linux / LVGL ターミナルです。[CardputerZero/Template](https://github.com/CardputerZero/Template) をベースに、libvterm と実際の PTY を使用しています。仮想画面と子プロセスの端末サイズは常に **80列×25行**。液晶にはカーソル近傍の **50列×15行**、または **40列×12行**を表示します。

v0.1.2ではランチャー表示名を **ZRTerm** に短縮し、黒地に白い `>_` の専用アイコンを使用します。最下段のステータスラインはAUTOが青系、MANがオレンジ系です。[今回のテスト結果](docs/testing-ui-ja.md) を参照してください。v0.1.1のSym入力修正はユーザーによる実機確認済みです。今回のUI・ランチャー変更は開発側のLinuxシミュレータとARM64ビルドで検証しており、実機確認とは区別します。[設計](docs/design-ja.md)、[Sym修正の詳細](docs/sym-input-ja.md)、[初期版のテスト結果](docs/testing-ja.md) も同梱しています。

![ZRTermのランチャーアイコン](assets/images/zrterm.png)

以下は実装から保存した320×170のANSIデモ描画です。実機の写真ではありません。

![50×15・6×10フォント](screenshot/terminal-50x15.png)

![40×12・8×13フォント](screenshot/terminal-40x12.png)

MANモードではステータスラインがオレンジ系になります。

![50×15・MANモード](screenshot/terminal-50x15-man.png)

## 表示と操作

50×15 は6×10ピクセルの X11 ビットマップフォントで300×150ピクセルを使用します。40×12 は8×13フォントで320×156ピクセルです。アンチエイリアスや縮小は使用しません。下端には `AUTO` / `MAN`、表示サイズ、仮想画面の表示範囲を表示します。範囲外のカーソルは `C列,行` で示します。

最下段は端末内容とは別のステータスラインです。**AUTO（追従ON）は水色の文字と青みのある暗い背景、MAN（追従OFF）はオレンジの文字と茶系の暗い背景**になります。Fn+Qの切替、Fn+W/A/S/Dのパン、表示サイズ変更でも現在のモードに合わせて更新します。子プロセスが使うANSI色は変更しません。

- **Fn+Q**: カーソル追従のON/OFF。長押しで繰り返し切り替えません。
- **Fn+W / A / S / D**: 上 / 左 / 下 / 右へ表示範囲を1セル移動。長押しリピートあり。操作すると追従はOFFになります。
- **Fn+I**: 40×12、**Fn+U**: 50×15を選択。同じ操作の繰り返しでも循環しません。
- **Fn+F / Z / X / C**: 子プロセスへ通常の上 / 左 / 下 / 右キーを送信。
- **Fn+Esc**: アプリを終了。**Esc単独**は子プロセスへ送信します。
- **Ctrl+C**: 本物の端末Ctrl+C。表示移動には使いません。

**Sym**は実機の印字どおりに入力します。例: Sym+V=`,`、Sym+B=`.`、Sym+N=`/`、Sym+M=`?`、Sym+K=`\`、Sym+L=`|`。NumLockなどのLinuxキー名ではなく、Cardputer専用の記号表で変換します。

追従OFFは、通常の入力、時間経過、ズーム変更では解除されません。ズームしてもPTYのサイズは変わらず、子プロセスへSIGWINCHを送りません。手動移動はスクロールバックではありません。表示中の内容は引き続き更新されます。

自動追従は出力バッチの最終カーソルが可視のときだけ動きます。余白は50×15で左右5列・上下2行、40×12で左右4列・上下2行です。表示位置は仮想画面内に制限されます。

## Linuxデスクトップでビルド

C++17、CMake **3.31以上**、Ninja、SDL2、libpng、libjpeg、fmt、FreeType、zlibが必要です。libvtermは同梱されているため別途インストール不要です。

```sh
sudo apt install build-essential ninja-build libpng-dev libjpeg-dev \
  libfmt-dev libsdl2-dev libfreetype-dev zlib1g-dev
# UbuntuなどのCMakeが古い場合は、別途3.31以上を用意してください。
cmake --preset linux-x86-64 -DBUILD_TESTING=ON
cmake --build --preset linux-x86-64-dbg -j 6
ctest --test-dir build/linux-x86-64 -C Debug --output-on-failure
./build/linux-x86-64/Debug/cardputer-zero-terminal
```

SDLシミュレータでは **右AltをFnとして押しながら**操作します。画面上の仮想FnキーをクリックしてからQなどをクリックする方法も使えます。通常の入力はSDLのUTF-8テキスト入力を使います。macOS/Windowsのテンプレート用プリセットは残していますが、このPTY/evdev実装の対応対象はLinuxです。

```sh
# ANSIデモ（子シェルを起動しない）
./build/linux-x86-64/Debug/cardputer-zero-terminal --demo
# 指定コマンドを起動
./build/linux-x86-64/Debug/cardputer-zero-terminal -- /bin/sh -lc 'stty size; exec /bin/sh'
# ネイティブ320×170フレームを保存
./build/linux-x86-64/Debug/cardputer-zero-terminal --demo \
  --capture /tmp/terminal.png --state-file /tmp/terminal.json
```

## ARM64パッケージ

```sh
sudo apt install crossbuild-essential-arm64 dpkg-dev
cmake --preset cp0-cross
cmake --build --preset cp0-cross-rel -j 6
cpack --preset cp0-cross-deb
# または cmake --workflow --preset cp0-cross-package
```

初回はテンプレートの仕組みにより公式BSPとLVGL、必要に応じてfmtを取得します。出力は `dist/ZRTerm_0.1.2_rev1_arm64.deb` です。以前のビルドディレクトリを再利用する場合、`cmake --preset cp0-cross -DAPP_DISPLAY_NAME=ZRTerm` でキャッシュ済みの表示名も更新してください。

実機へファイルを転送し、実機上でインストールします。この開発作業では実機への転送・インストールは行っていません。

```sh
sudo apt install ./ZRTerm_0.1.2_rev1_arm64.deb
cardputer-zero-terminal
# 自動検出で内部キーボードを発見できない場合
cardputer-zero-terminal --input /dev/input/eventN
# 起動時に大きい文字を選択
cardputer-zero-terminal --large
```

標準では `/dev/fb0` を使用します。fbdevを使用中の他のアプリを終了してから起動してください。APPLaunch用エントリも同梱します。DRMは `-DAPP_USE_DRM=ON` で別途ビルドするオプションで、リリースパッケージはfbdev版です。

ランチャーには `Name=ZRTerm` と `Icon=share/images/zrterm.png` を指定します。実際の画像は `/usr/share/APPLaunch/share/images/zrterm.png` にインストールします。表示名だけの変更なのでDebianパッケージ名、実行コマンド、設定・フォントのパスは従来の `cardputer-zero-terminal` を維持し、既存インストールを更新します。

キーボードは標準で `EVIOCGRAB` による排他的入力です。Fn操作が音量・輝度操作として他プロセスにも届くことを防ぐため、grab失敗時は起動を中止します。`--no-grab` は明示的な診断用縮退モードであり、他プロセスへのキー漏れを防げません。内部キーボードの自動検出はCardputer/TCA8418らしい機器に限定し、無関係な入力機器を勝手にgrabしません。

画面とevdevへの読み書き権限を用意してください。安易に `sudo` で起動すると**子シェルもroot**になります。アプリは呼び出したユーザーの権限でシェルを起動し、ログインや権限分離を提供しません。一般ユーザー向けの適切なdevice group/udev設定を推奨します。systemdサービスは標準でインストールしません。

終了すると子プロセスグループへ終了シグナルを送り、PTYとキーボードgrabを解放します。シェルの `exit` でもアプリは終了します。

## 制限と構成

日本語IME、日本語グリフの網羅、スクロールバック、選択・コピー、タブ、フォント設定の保存は今回の範囲外です。libvtermはUTF-8と全角セルを処理しますが、同梱BDFにない文字は `?` になります。全角は2セルを維持します。`TERM=xterm-256color` を設定するため、端末定義用の `ncurses-term` をパッケージ依存に含めています。完全なxterm互換性を保証するものではありません。

`src/model/terminal_model.*` がlibvtermの80×25モデル、`terminal_viewport.*` が追従・表示位置、`src/platform/pty_session.*` が実PTY、`terminal_input.*` / `terminal_keymap.*` がevdev入力を担当します。ViewModelがローカル操作と子プロセス入力を分離し、`src/view/screens/terminal_screen.*` が320×170のピクセルをLVGLへ描画します。テンプレートのデモ用クラスは残していますが、端末のライフサイクルからは使用しません。

`/etc/cardputer-zero-terminal.conf` はテンプレート互換の予約ファイルで、今回の端末アプリは読み込みません。設定は起動引数で指定してください。

`app-builder.json` の識別情報はこのパッケージに合わせています。`store` は未公開の草案で、`share_code` は未割り当ての空文字です。ローカルの構造検証が成功してもストア提出可能とは限りません。今回の公開先はユーザー所有の**非公開GitHubリポジトリ**だけで、ストア公開は行っていません。

## License / provenance

アプリはMIT。テンプレートの著作権表示を維持しています。libvtermはMIT、端末用X11ビットマップフォントはpublic domainです。詳細は [third_party/README.md](third_party/README.md) と同梱ライセンスを参照してください。

`assets/images/zrterm.png` はこのアプリ向けにAI生成した黒地・白いターミナル記号を256×256へ縮小した新規アイコンです。テンプレートのHello World画像ではありません。

## English summary

ZRTerm is a native Linux/LVGL terminal for Cardputer Zero. The PTY and libvterm remain fixed at 80×25; a cursor-following viewport shows 50×15 with a 6×10 bitmap font, or 40×12 with an 8×13 font. AUTO status is blue; MAN status is amber. Fn+Q toggles follow, Fn+WASD pans and disables follow, Fn+I/U selects large/compact, Fn+FZXC sends terminal arrows, and Fn+Esc exits. Ctrl+C remains terminal input. Desktop simulation uses Right Alt as Fn. The v0.1.1 Sym fix was confirmed on hardware by the user; v0.1.2 UI/launcher changes still require hardware validation. Run with ordinary-user display/input permissions rather than starting an unintended root shell.

## SDL/PTY integration tests

ウィンドウ操作と実PTYを使う統合テストは、Linux上のXvfb・xdotool・libXtst・Vim・Python3で再実行できます。通常のビルド/実行ではこれらのテスト用依存は不要です。

```sh
sudo apt install xvfb xdotool libxtst6 vim python3-pil
xvfb-run -a python3 tests/test_simulator.py
# 特定のケースのみ
xvfb-run -a python3 tests/test_simulator.py --only 'PTY size'
```

テストのFn操作は単一の右Alt実キーコードをXTestで注入します。名前付きの `xdotool Alt_R` がXvfbで余計な左Altを補助注入するケースを避け、実アプリのAlt入力を誤って除去しないためです。テスト成果物は `build/simulator-tests/` に保存します。
