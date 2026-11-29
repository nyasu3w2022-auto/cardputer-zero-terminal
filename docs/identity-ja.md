# 1.0 — ZRTermの識別名と手動削除方針

現行実装の正式版番号は`1.0`です。採用済みpreview2から機能は変更せず、版番号と配布準備文書のみを更新します。正式配布物を組み立て中の未公開の準備版であり、外部公開、Git commit／push、タグ・Release作成、GitHubのpublic化、ストア提出は未承認です。GitHub上の既存Releaseはv0.1.6のままです。

## 1.0で使う識別名

表示名は**ZRTerm**、実行名・Debianパッケージ名は**zrterm**、共有コードは**ZRTM**です。CMakeプロジェクトとターゲット、vcpkg、app-builderの`package_name`／`bin_name`、ログタグの識別名は維持します。GitHubリポジトリ`nyasu3w2022-auto/cardputer-zero-terminal`とURLも変更しません。共有コードは準備用設定で、予約・ストア掲載済みではありません。

```text
表示名:                  ZRTerm
実行ファイル:            /usr/bin/zrterm
アセット:                /usr/share/zrterm/
ドキュメント:            /usr/share/doc/zrterm/
ランチャーエントリ:      /usr/share/APPLaunch/applications/zrterm.desktop
ランチャーの実画像:      /usr/share/APPLaunch/share/images/zrterm.png
CMake PROJECT_VERSION:   1.0
app-builder version:     1.0
APP_DEBIAN_REVISION:      空文字
DEB:                     zrterm_1.0_arm64.deb
Debianの版数:            1.0
ヘルプの版表示:          ZRTerm 1.0
```

上記は1.0の組み立て仕様です。生成物の実測照合結果は、完了後に[test-logs/identity-v1.0.log](test-logs/identity-v1.0.log)へ新規記録する予定で、ここでは成功件数を推測しません。ビルド例では既存キャッシュでも`-DAPP_DEBIAN_REVISION=`を明示し、出力を`dist/zrterm_1.0_arm64.deb`とします。容量・SHAは配布物の外側の記録と別添`SHA256SUMS`へ記録し、同梱文書へ自己参照として埋め込みません。

ランチャーは`Name=ZRTerm`、`Exec=/usr/bin/zrterm`、`Icon=share/images/zrterm.png`です。旧予約設定は既に除去済みで、現行パッケージには含めません。起動設定は引数で指定します。旧パッケージの手動削除方針を維持し、`Conflicts`／`Replaces`／`Provides`、移行処理、旧名互換リンク、削除スクリプトは追加しません。

実機報告はpreview2での53×16／40×12、短いEsc、約1秒のバー表示と途中解除、約3秒の終了、およびFn+QとFn+WASDを含む通常利用に関するものです。1.0自体の実機確認やFn+Escの個別確認、全キー・性能・長期安定性の検証とは扱いません。採用済み英語字幕動画もpreview2撮影であり、1.0とは機能が同じです。

preview1・preview2・旧v0.1.6の成果物、過去のログ、Git履歴とタグは維持します。旧Release添付資産の公開除外と旧Phosphor全文通知の追補は承認済み方針で、公開時の実行・最終照合は未完了です。以下の旧版記録は当時の仕様として保存し、現在の配布仕様と混同しません。

## v0.1.4 — ZRTermの識別名と手動削除方針（履歴）

この文書はv0.1.4の履歴記録です。今回のローカル53×16評価版は[確認手順](viewport-53x16-trial-ja.md)を参照してください。コマンド・パッケージ識別名と手動削除方針は維持しますが、評価DEB名は`zrterm_0.1.7-preview1_arm64.deb`です。未使用だった予約設定はその後mainから除去し、今はパッケージへ含めません。v0.1.5の日本語補完は2026-11-28にユーザーが採用しました。GitHub上の最新Releaseはv0.1.6のまま変更しません。

表示名は **ZRTerm**、通常のソフトウェア識別名は **zrterm** です。GitHubリポジトリ `nyasu3w2022-auto/cardputer-zero-terminal` は指定どおり変更しません。v0.1.4は正式版ではなくプレビューです。

## 現在使う名前

実行コマンド、CMakeプロジェクトとターゲット、Debianパッケージ、vcpkgの識別名、app-builderのpackage_name/bin_name、ログタグは `zrterm` です。ヘルプは `ZRTerm 0.1.4` と `Usage: zrterm` を表示します。

```text
表示名:                  ZRTerm
実行ファイル:            /usr/bin/zrterm
予約設定ファイル:        /etc/zrterm.conf
アセット:                /usr/share/zrterm/
ドキュメント:            /usr/share/doc/zrterm/
ランチャーエントリ:      /usr/share/APPLaunch/applications/zrterm.desktop
ランチャーの実画像:      /usr/share/APPLaunch/share/images/zrterm.png
DEB:                     ZRTerm_0.1.4_rev1_arm64.deb
Debianの版数:            0.1.4-rev1
```

ランチャーは `Name=ZRTerm`、`Exec=/usr/bin/zrterm`、`Icon=share/images/zrterm.png` です。予約設定はテンプレート由来のファイルで、端末アプリ自身は読み込みません。起動設定は引数で指定します。

## 新アイコン

青い大枠が大きな仮想テキスト画面、水色の小枠が現在の表示窓、下の両矢印が表示窓の移動を表します。小枠の `>_` でターミナルであることも示します。正確な80×25のセル数を描く図ではなく、部分表示と移動を表すシンボルです。

このアプリ向けのAI生成画像を256×256 PNGに縮小しました。リポジトリの `assets/images/zrterm.png`、アプリ用アセット、APPLaunchの実画像、ストア草案の参照を一致させています。ストア公開は行っていません。

## 手動削除を前提にした導入

ユーザーの最新指示に従い、v0.1.3で追加した旧パッケージの自動削除・置換情報を取り除きました。v0.1.4のcontrolには `Conflicts` / `Replaces` / `Provides` を設定していません。移行処理、旧名コマンドの互換リンク、削除スクリプトも含みません。旧版の移行テストとその実行オプションは削除しました。

旧パッケージはユーザーが手動で削除してから新版を導入してください。旧予約設定は新アプリから参照せず、新パッケージはその消去・取り込みを行いません。旧版と新版の同時インストールは検証対象にしていません。

```sh
sudo apt install ./ZRTerm_0.1.4_rev1_arm64.deb
zrterm
```

v0.1.3は方針変更前の履歴として残します。手動削除方針に対応した成果物はv0.1.4です。

## 旧名を残す場所

旧名はリポジトリURLとGit履歴、過去のリリース・検証報告、そのログに残します。履歴を現在の名前に書き換えることはしません。作業ディレクトリもリポジトリ名のままで、ビルドログやデバッグ情報にそのパスが現れる場合があります。

現在の実行ファイル、設定、データ、ドキュメント、ランチャーのインストール先は新しい名前です。任意の文書やELFの全バイトから履歴由来の旧文字列を消す、という保証ではありません。

## ビルドと検証

Linux x86-64 DebugとARM64 Releaseを既存プリセットでビルドしました。入力テスト24/24、CTest 4/4、SDLウィンドウと実PTYを使う統合テスト18/18が成功しています。統合テストはAUTO/MANの色、Fnの追従切替とパン、表示サイズ、80×25のPTY維持、Ctrl+C、Vim操作を含みます。Sym修正の入力テストも維持しています。

manifest/package validatorが成功し、`tests/test_package_identity.py` の読み取り専用パッケージ検証13/13件が成功しました。controlの識別名と自動置換情報がないこと、依存、AArch64 ELF、ヘルプ、設定、フォント、ドキュメント、ランチャー、画像の一致、インストール先、サービスやメンテナスクリプトがないことを確認します。

パッケージの抽出と調査のみを一時領域で行います。dpkg/aptによる導入・削除、ARMバイナリ実行、purgeは行いません。ホストのdpkg DBや設定も変更していません。

これは実機での依存解決、インストール、ランチャー表示の直接検証ではありません。v0.1.1のSym修正はユーザーが実機確認済みですが、今回の改名と新アイコンについては実機確認が必要です。

```sh
cmake -DPACKAGE_FILE=dist/ZRTerm_0.1.4_rev1_arm64.deb \
  -P .agents/skills/cardputerzero-package-release/scripts/validate_app_builder.cmake
python3 tests/test_package_identity.py \
  --package dist/ZRTerm_0.1.4_rev1_arm64.deb
```

ビルド・テストの記録は [test-logs/identity-v0.1.4.log](test-logs/identity-v0.1.4.log) に保存しています。
