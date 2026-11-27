# v0.1.3 — ZRTermの識別名整理と検証結果

表示名を **ZRTerm**、通常のソフトウェア識別名を **zrterm** に統一しました。GitHubリポジトリ `nyasu3w2022-auto/cardputer-zero-terminal` は指定どおり変更しません。v0.1.3は正式版ではなくプレビューです。

## 現在使う名前

実行コマンド、CMakeプロジェクトとターゲット、Debianパッケージ、vcpkgの識別名、app-builderのpackage_name/bin_name、ログタグは `zrterm` です。ヘルプは `ZRTerm 0.1.3` と `Usage: zrterm` を表示します。

```text
表示名:                  ZRTerm
実行ファイル:            /usr/bin/zrterm
予約設定ファイル:        /etc/zrterm.conf
アセット:                /usr/share/zrterm/
ドキュメント:            /usr/share/doc/zrterm/
ランチャーエントリ:      /usr/share/APPLaunch/applications/zrterm.desktop
ランチャーの実画像:      /usr/share/APPLaunch/share/images/zrterm.png
DEB:                     ZRTerm_0.1.3_rev1_arm64.deb
Debianの版数:            0.1.3-rev1
```

ランチャーは `Name=ZRTerm`、`Exec=/usr/bin/zrterm`、`Icon=share/images/zrterm.png` です。旧コマンドの互換リンクやラッパーは作成しません。予約設定ファイルはテンプレート由来のもので、端末アプリ自身は読み込みません。起動設定は引数で指定します。

## アイコン

青い大枠が大きな仮想テキスト画面、水色の小枠が現在の表示窓、下の両矢印が表示窓の移動を表します。小枠の `>_` でターミナルであることも示します。正確な80×25のセル数を描く図ではなく、部分表示と移動を表すシンボルです。

新アイコンはこのアプリ向けのAI生成画像を256×256 PNGに縮小したものです。リポジトリの `assets/images/zrterm.png`、アプリ用アセット、APPLaunchの実画像、ストア草案の参照を一致させています。ストア公開は行っていません。

## 旧名を残す場所

`cardputer-zero-terminal` は、リポジトリURLとGit履歴、過去のリリース・検証報告、そのログに残します。履歴を現在の名前に書き換えることはしません。作業ディレクトリ名もリポジトリ名のままで、ビルドログやデバッグ情報にそのパスが現れる場合があります。これは現在の実行名・インストール先とは別です。

旧版との移行に必要なDebianの `Conflicts` / `Replaces` と移行テストにも旧名を残します。`Provides` で旧パッケージを名乗ることはしません。通常の削除は設定を消去するpurgeではないため、更新後も `/etc/cardputer-zero-terminal.conf` とdpkgの `config-files` 状態が残り得ます。旧設定は新アプリから読み込まず、自動で取り込みません。

現行のソース・パッケージ設定を検索し、残る旧名を履歴・リポジトリ由来・移行用に分類しました。新パッケージの実行ファイル、設定、データ、ドキュメント、ランチャーのインストール先に旧名はありません。任意の文書やELFの全バイトから旧文字列を消す、という保証ではありません。

## ビルドと回帰テスト

Linux x86-64 Debugの `zrterm` とARM64 Releaseの `zrterm` を既存プリセットでビルドしました。入力テスト24/24、CTest 4/4、SDLウィンドウと実PTYを使う統合テスト18/18が成功しています。統合テストはAUTO/MANの色、Fnの追従切替とパン、表示サイズ、80×25のPTY維持、Ctrl+C、Vim操作を含みます。Sym修正の入力テストも維持しています。

manifest/package validatorが成功し、ARM64パッケージについて `tests/test_package_identity.py` の15/15件が成功しました。13件は現行パッケージの名前、依存、AArch64 ELF、ヘルプ、設定、フォント、ドキュメント、ランチャー、新画像の一致、旧パスやサービス・メンテナスクリプトがないことを確認します。残り2件はv0.1.2アーカイブとの比較と隔離したdpkg移行です。

## 隔離した旧版からの移行

明示的な `--run-migration` の指定でのみ、TemporaryDirectory内のルートにfakerootでv0.1.2を導入し、旧予約設定に追記してからv0.1.3を導入しました。旧実行ファイル、旧ランチャー、旧データと旧ドキュメントの消滅、新実行ファイル・設定・フォント・画像・ドキュメントの導入、新パッケージのinstalled状態、旧パッケージのconfig-files状態、追記済み旧設定の保全を確認しています。

この検証ではルート、dpkg管理DB、ログをすべて一時領域に明示しました。ホストのドキュメント除外設定は当該dpkg呼び出しだけで打ち消します。ホストのdpkg DBや設定は変更していません。両パッケージにメンテナスクリプトやトリガーがないことを確認してから実施し、sudo、purge、ARMバイナリ実行は行っていません。

これは依存解決を省略した隔離dpkgのライフサイクル検証です。Cardputer Zero実機でのapt依存解決、インストール、ランチャー表示の直接検証ではありません。v0.1.1のSym修正はユーザーが実機確認済みですが、今回の改名と新アイコンについては実機確認が必要です。

## 更新と再検証

実機にDEBを転送し、アプリを終了してから実行してください。aptが示す旧パッケージ削除と新パッケージ導入の内容を確認してください。

```sh
sudo apt install ./ZRTerm_0.1.3_rev1_arm64.deb
zrterm
```

開発環境での再検証は次のとおりです。

```sh
cmake -DPACKAGE_FILE=dist/ZRTerm_0.1.3_rev1_arm64.deb \
  -P .agents/skills/cardputerzero-package-release/scripts/validate_app_builder.cmake
python3 tests/test_package_identity.py \
  --package dist/ZRTerm_0.1.3_rev1_arm64.deb \
  --previous-package dist/ZRTerm_0.1.2_rev1_arm64.deb \
  --run-migration
```

新パッケージだけを調べる場合は `--previous-package` と `--run-migration` を省略できます。ビルド・テストの記録は [test-logs/identity-v0.1.3.log](test-logs/identity-v0.1.3.log) に保存しています。
