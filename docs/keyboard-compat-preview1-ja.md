# 1.1.1~preview1 — CLI向けCtrlキー互換処理

ZRTermが一部のCtrlキーを拡張入力列のCSI-uとして送っていた問題を修正します。通常のCLIプログラムが受け取る従来の制御文字へ変換します。外部IME専用の処理は追加しません。

これは開発版です。正式版1.1のDEB、GitHub Release、ストア掲載は変更しません。ストア用メタデータと既定のビルド版は1.1のままにし、今回のビルドでは`APP_RELEASE_VERSION=1.1.1~preview1`を明示します。

## 修正したキー

1.1ではCtrl+I/J/Mが、それぞれ`ESC[105;5u`、`ESC[106;5u`、`ESC[109;5u`になっていました。Ctrl+[やCtrl+@、Ctrl+?にも同様の問題がありました。

| キー | 送るバイト | 用途・対応する制御文字 |
| --- | --- | --- |
| Ctrl+A〜Z | `01`〜`1a` | 各英字の従来の制御文字。大小文字とも同じ |
| Ctrl+I | `09` | HT。通常のTabと同じバイト |
| Ctrl+J | `0a` | LF |
| Ctrl+M | `0d` | CR。通常のEnterと同じバイト |
| Ctrl+Space／@／バッククォート／2 | `00` | NUL |
| Ctrl+[／{／3 | `1b` | Esc |
| Ctrl+バックスラッシュ／縦棒／4 | `1c` | FS |
| Ctrl+]／}／5 | `1d` | GS |
| Ctrl+^／~／6 | `1e` | RS |
| Ctrl+_／スラッシュ／7 | `1f` | US |
| Ctrl+?／8 | `7f` | DEL |

表は文字に対する変換です。例えばCtrl+?は、通常のUSキーボードならCtrl+Shift+スラッシュに相当します。CardputerのSymで得た記号も同じ文字変換を通ります。数字・記号の別名は、[xtermの従来入力に関する実装](https://github.com/ThomasDickey/xterm-snapshots/blob/master/input.c)を参考に採用しています。

Ctrl+Shift+英字やCapsLockによる大文字も同じ制御文字にします。Altを併用した場合は、制御文字の前にEscを1つ付けます。NULも長さ付きの出力で送り、文字列を途中で切りません。

変換はZRTermの端末モデルで行います。libvterm本体は変更せず、evdev・SDL・画面上の仮想キーボードに共通の処理を使います。grab設定、キーリピート、長押しEsc、表示窓の操作は変更しません。

## 今回変更しないキーと残る注意点

**Ctrl+Enter／Ctrl+Tab／Ctrl+Backspaceには、端末間で共通の単一バイト割当がありません。** 今回は既存の区別を維持します。Ctrl+Backspaceを勝手にCtrl+Wへ変換することもしません。

| キー | 現在の入力 | 今回の扱い |
| --- | --- | --- |
| Ctrl+Enter | `ESC[13;5u` | 維持。newlineモードでは既存のCRLF処理 |
| Shift+Enter | `ESC[13;2u` | 維持。newlineモードでは既存のCRLF処理 |
| Ctrl+Tab | `ESC[9;5u` | 維持 |
| Ctrl+Backspace | `ESC[127;5u` | 維持 |
| Ctrl+Esc | `ESC[27;5u` | 維持 |
| Shift+Backspace／Shift+Esc | CSI-u | 維持 |
| Ctrl+1／0／9など、表にない文字 | 既存の拡張入力 | 制御文字を推測して割り当てない |

これらのCSI-uを読めないCLIでは、入力列が文字として残る可能性があります。従来のキーだけを使う場合、TabはCtrl+I、CRはCtrl+M、EscはCtrl+[でも送れます。Shift+Enterを通常のEnterへ揃えることなどは、今回の明確なCtrl文字変換とは分けて判断します。

Shift+Tabの`ESC[Z`、修飾付き矢印やFキーのCSI列は、従来のxterm系でも使われる形式です。CSI列というだけで問題扱いせず、そのまま維持します。通常／application cursor、テンキーのモード処理も維持します。

## 検証

単体テストではCtrl+大小英字の全26文字と、表の数字・記号を確認しました。ShiftとAltの併用、NULを含む連続入力、通常のSym文字、非ASCII文字も検査しました。修正前にCtrl+IとCtrl+@で失敗することを確認したうえで、修正後はコア30件が成功しました。

evdevキー変換から端末モデル、実PTY子のraw入力までの統合テストも追加しました。内蔵・USBプロファイルの両方で成功し、キーリピートと解放後の停止も確認しました。全CTestは8ターゲットが成功しました。既存のSDL統合45件、日本語描画61件も成功しました。

生成したARM64 DEBのバイナリでも、QEMUと模擬evdev/fbdevを使った試験が成功しました。100個のキーイベントから、実PTY子が受け取った47バイトを期待値と完全一致で確認しました。通常起動と`--no-grab`起動の両方で成功し、NUL、LF、CR、DEL、AltのEscプレフィクスを含めました。パッケージ識別検査も13件が成功しました。今回の開発DEBの実機確認はまだです。

ビルドと検査は次の指定で行います。

```sh
cmake --preset cp0-cross -DAPP_RELEASE_VERSION='1.1.1~preview1' \
  -DAPP_NAME=zrterm -DAPP_DISPLAY_NAME=ZRTerm -DAPP_DEBIAN_REVISION=
cmake --build --preset cp0-cross-rel -j 6
cpack --preset cp0-cross-deb
python3 tests/test_package_identity.py \
  --package 'dist/zrterm_1.1.1~preview1_arm64.deb' \
  --expected-version '1.1.1~preview1'
```

## 実機での確認

ZRTermを終了してから、添付の開発版DEBを導入します。

```sh
sudo apt install './zrterm_1.1.1~preview1_arm64.deb'
zrterm
```

通常のシェルでCtrl+JがEnter同様にコマンド行を実行し、`6;5u`などが残らないことを確認してください。Ctrl+Iで補完、Ctrl+Mでコマンド行の実行ができることも確認できます。シェルがこれらを独自に割り当てている場合は、下のraw入力確認を使います。

Python 3がある場合は、次のコマンドでキー1回分の先頭バイトを直接確認できます。開始後10秒以内に対象のキーを押してください。終了時は元の端末設定へ戻します。

```sh
python3 -c '
import os, select, sys, termios, tty
fd = sys.stdin.fileno()
old = termios.tcgetattr(fd)
print("Press a key within 10 seconds.", flush=True)
try:
    tty.setraw(fd)
    ready, _, _ = select.select([fd], [], [], 10)
    data = os.read(fd, 1) if ready else b""
finally:
    termios.tcsetattr(fd, termios.TCSANOW, old)
print(data.hex() if data else "timeout")
'
```

Ctrl+Jなら`0a`、Ctrl+Iなら`09`、Ctrl+Mなら`0d`、Ctrl+@またはCtrl+2なら`00`が期待値です。このコマンドは複数バイトのAlt入力や矢印の全列を検査するものではありません。

最後にCtrl+C、通常の矢印、Shift+Space、Fn+I/U/Q/H、Esc長押しが従来どおりかを確認してください。実機の全キーを確認済みという記録は付けていません。
