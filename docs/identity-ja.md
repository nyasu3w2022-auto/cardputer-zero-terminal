# 1.1.1 — 正式公開版の識別名・版数

ZRTerm 1.1.1は、採用された1.1.1~preview2のCtrl入力・保存復元・RIS・CPR修正と視覚BELを含む正式版です。2026-12-14、ユーザーからBEL、横罫線、画面反転と復帰、cp0-imeの実機動作OKと正式公開・ストア更新の依頼を受領しました。preview2から機能変更はありません。

CMake、`APP_RELEASE_VERSION`既定値、app-builderの版番号は`1.1.1`です。Debian revisionは空、DEBは`zrterm_1.1.1_arm64.deb`、CLI／画面内ヘルプはZRTerm 1.1.1です。表示名ZRTerm、実行名・Debian名zrterm、共有コードZRTMを維持します。

[正式版の案内](release-1.1.1-ja.md)、[実機確認記録](device-confirmation-v1.1.1-ja.md)、[ストア更新記録](store-submission-v1.1.1-ja.md)、[版付き検査ログ](test-logs/identity-v1.1.1.log)を参照してください。旧正式1.0・1.1のGitHubタグと配布原本は保持します。以下は旧版の履歴です。

---

# 1.1 — 正式公開版の識別名・版数

2026-12-04、mainへの反映を完了し、[v1.1正式Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.1)を公開しました。preview5から機能変更はなく、版番号と配布文書の整備のみです。表示名**ZRTerm**、実行名・Debian名**zrterm**、共有コード**ZRTM**と既存のインストール先を維持します。旧名パッケージの自動削除・互換リンクは追加しません。**1.1のストア更新は正式配信完了です（同日16:31 JST確認）。[PR #1296](https://github.com/CardputerZero/packages/pull/1296)は公式validate成功後16:27:55 JSTにMERGEDとなり、Update APT Indexも成功しました。** 両地域の公開registryで1.1・review `approved`・承認済み3言語の説明と6画像、APTで版・容量・SHA-256の一致を確認済みです。両カタログの実download URLから未ログイン取得したDEBと公式6画像も承認済み原本とバイト一致しています。最終6画像は16:22 JSTに承認を受領し、承認済みの英語／日本語／簡体字中国語とともに`app-builder.json`へ反映済みです。試行履歴・参照URL・merge SHA・照合結果は[1.1ストア更新記録](store-submission-v1.1-ja.md)に記録します。

```text
CMake PROJECT_VERSION:   1.1
APP_RELEASE_VERSION:     1.1（既定値）
app-builder version:     1.1
APP_DEBIAN_REVISION:      空文字
DEB:                     zrterm_1.1_arm64.deb
Debianの版数:            1.1
CLI／画面内ヘルプの版表示: ZRTerm 1.1
```

[正式ARM64 DEB](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm_1.1_arm64.deb)、[対応ソース](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/zrterm-1.1-src.tar.gz)、[SHA256SUMS](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/download/v1.1/SHA256SUMS)を公開済みです。DEBは1,892,440 bytes、SHA-256は`c8de8f8260fd3900cf9f05a5da0d758f19cfc11a7da1fdded0a85cda4d755f73`、対応ソースのSHA-256は`654d9e288075993dab766aa8711eef9e87df4cf6a1587a9af61ef3c3b72c8c60`です。ソース全217ファイルはv1.1タグ（`c5f86c74975f9dfd65c26e6e606a4d8e09fd3585`）と一致します。配布原本は再生成せず、DEB同梱文書のバイト照合もこのタグを基準にします。mainの後続文書・メタデータ更新と配布時点のスナップショットは区別してください。[版付き検証ログ](test-logs/identity-v1.1.log)は生成時点の記録です。Debianでは`1.1~preview5`より`1.1`が新しい版として並びます。

2026-12-04 16:00 JST、ユーザーから1.1の確認項目1（Fn+Hの版表示）・2（シェルの`a`長押しリピートと解放停止）は実施済み・OKと受領しました。項目3のRogue再確認は任意のため未実施です。preview5の3モードでの`a`／`b`／`c`・Sym+T/G等とRogue右下角の既存OK報告は別の記録として保持し、1.1の全モード・全キー確認へ広げません。Shift+Fn+WASDは今回未検査です。[1.1実機確認記録](device-confirmation-v1.1-ja.md)と[導入・確認](release-1.1-ja.md)を参照してください。

既存1.0のDEB・対応ソース・タグ・Releaseは変更しません。初回ストア提出PR #1094は2026-12-01にMERGEDとなり、公式mainのZRTermメタデータも公開済みです。以下のpreview5以前の節は、未確認・未merge表記を含め当時の本文・版数・確認状態の履歴として保持します。現在の状態はこの1.1節と新しい記録を優先してください。

---

# 1.1~preview5 — 現在の開発版の識別名・版数

現在の開発版は`1.1~preview5`、正式版は引き続き`1.0`です。表示名**ZRTerm**、実行名・Debian名**zrterm**、共有コード**ZRTM**と既存の配布識別名を維持します。開発ブランチは`feature/help-overview-1.1-preview1`で、mainへの反映、新規GitHub Release・ストア更新、正式配布物の変更は対象外です。

```text
CMake PROJECT_VERSION:   1.1
APP_RELEASE_VERSION:     1.1~preview5（既定値）
app-builder version:     1.1~preview5
APP_DEBIAN_REVISION:      空文字
DEB:                     zrterm_1.1~preview5_arm64.deb
Debianの版数:            1.1~preview5
CLI／画面内ヘルプの版表示: ZRTerm 1.1~preview5
```

[ARM64 DEB出力先](../dist/zrterm_1.1~preview5_arm64.deb)はGit管理外のローカル`dist/`で、開発タスクの添付を使います。ビルド・検証ログの保存先は[test-logs/identity-v1.1~preview5.log](test-logs/identity-v1.1~preview5.log)です。成果物・テスト結果、容量・SHAは生成・検証後のログと添付を参照し、未確認値を作りません。

preview5は通常入力の長押しリピートを修正します。ユーザーの報告は、シェルで`a`を押し続けても`a`が1つだけ入力されるというものです。通常のテキスト、Backspace、端末カーソルキー、キーパッド、Sym入力にもタイマー補完を適用し、押下ごとにカーネルかタイマーの一方を使って二重送信を防ぎ、解放で停止します。有効なOSのリピート設定は遅延・間隔へ反映します。修飾キー、Fn+I/U/Q/H、Shift+Fn+WASDはリピートせず、Escの初回送信と既存の長押し終了は維持します。ヘルプで抑制した入力はキー解放まで通常入力へ流しません。実機のOS・ドライバーが原因と測定した主張ではなく、生イベントも未収集です。preview5の実機確認は未確認です。[キーリピート確認ガイド](key-repeat-preview5-ja.md)を参照してください。

preview4のRogue右角症状の修正は維持します。2026-12-03にユーザーから当該症状の解消を実機確認したとの報告を受領済みです。ガイド全項目や全サイズの独立確認ではありません。[preview4実機確認記録](device-confirmation-v1.1~preview4-ja.md)。

**以下のpreview4以前の節は当時の本文・版数履歴を保持します。** preview4の旧記述にあるキーリピート状態は当時の記録であり、最新の報告と確認依頼はこのpreview5節と[preview5ガイド](key-repeat-preview5-ja.md)を参照してください。

---

# 1.1~preview4 — 現在の開発版の識別名・版数

現在の開発版は`1.1~preview4`、正式版は引き続き`1.0`です。表示名**ZRTerm**、実行名・Debian名**zrterm**、共有コード**ZRTM**、ランチャー名・パスと手動削除方針は変更しません。開発ブランチは`feature/help-overview-1.1-preview1`のままで、mainへの反映、新規GitHub Release・ストア更新、正式タグ・DEB・対応ソース・Release・提出PR #1094の変更は対象外です。

```text
CMake PROJECT_VERSION:   1.1
APP_RELEASE_VERSION:     1.1~preview4（既定値）
app-builder version:     1.1~preview4
APP_DEBIAN_REVISION:      空文字
DEB:                     zrterm_1.1~preview4_arm64.deb
Debianの版数:            1.1~preview4
CLI／画面内ヘルプの版表示: ZRTerm 1.1~preview4
```

[ARM64 DEB出力先](../dist/zrterm_1.1~preview4_arm64.deb)はローカルのGit管理外`dist/`で、GitHubの相対リンクからは取得できません。開発タスクの添付を使います。ビルド・検証の記録先は[test-logs/identity-v1.1~preview4.log](test-logs/identity-v1.1~preview4.log)、[READMEのビルド例](../README.md#arm64パッケージと導入)では既存キャッシュにもpreview4と空のrevisionを明示します。Debianの`~`により正式`1.1`より前に並びます。追加スイート・パッケージの成功件数・容量・SHAは実行後の記録で確認し、未実施の結果や旧版の値を流用しません。

**2026-12-03追記：** ユーザーから「問題解消を確認しました。」との実機報告を受領しました。対象はRogueの右端の字形が左端へ出る症状の解消確認に限ります。ガイドの全項目・全サイズの独立確認ではありません。別途のキーリピート報告は対象キー等が未特定で、確認中です。[preview4実機確認記録](device-confirmation-v1.1~preview4-ja.md)を参照してください。

vendored libvterm 0.3.3のREP処理は、反復後に次セルを指す`pos.col`へ字形幅を再加算していたため、80列目がまだ空白でも遅延折返しを有効にしていました。`src/state.c`の条件を`if (state->pos.col >= row_width)`へ変更し、既存のREPを行内に制限する方針を維持します。一般的な全角REPや完全な端末適合性を認証する変更ではありません。

公開可能な合成再現`ESC[2J ESC[12;65H '-' ESC[14b '-'`では、修正後はtmux 3.4／XTerm 390と同じ12行65〜80列の16個の`-`になります。コア回帰は修正前26件中23成功・3失敗、修正後26/26成功です。未改変の`bsdgames-nonfree 2.17-9build1`で添付セーブのコピーを復元し、PTY80×25・`TERM=xterm-256color`の実出力を私的領域で再生した結果も、修正前の症状を再現、修正後は参照tmuxと全2,000セルが一致しました。入力分割を変えても同じ画面です。原本は変更・公開せず、マップ本文・実出力バイト列・非公開キャプチャのパスも収録しません。実機の成功とは区別します。

2026-12-03、preview3ガイド案内後にユーザーから「その他の確認項目はOKでした。」と受領しました。[preview3実機確認記録](device-confirmation-v1.1~preview3-ja.md)は端ジャンプ・ヘルプ等の案内に対する報告で、個々の細目を独立に明示確認済みとはしません。Rogueの右角が左端へ出る既知の問題はpreview3では未修正でした。preview4の実機報告は[専用記録](device-confirmation-v1.1~preview4-ja.md)に記載し、同じ原本のバックアップと作業用コピーでの復元を含む[preview4確認ガイド](rogue-wrap-preview4-ja.md)は当時の手順として保持します。

表示サイズ・PTY固定80×25、AUTO／MAN・パン・端ジャンプ、版番号込み10行のヘルプ、Escは維持します。設定・表示サイズの永続保存と角への専用キー割当は追加しません。

**以下のpreview3以前の節は当時の本文・ハッシュをそのまま保持しています。** 旧ガイド・ログの「未確認」は作成時点の状態であり、preview3とpreview4の受領状態は各[実機確認記録](device-confirmation-v1.1~preview3-ja.md)と[preview4実機確認記録](device-confirmation-v1.1~preview4-ja.md)を参照してください。後続の修正・確認依頼は上記preview4の節とガイドを優先してください。

---

# 1.1~preview3 — 現在の開発版の識別名・版数

現在の開発版は`1.1~preview3`、正式版は引き続き`1.0`です。表示名**ZRTerm**、実行名・Debian名**zrterm**、共有コード**ZRTM**、ランチャー名・パスと手動削除方針は変更しません。開発ブランチ名は`feature/help-overview-1.1-preview1`のままです。mainへの反映、新規GitHub Release・ストア更新、正式配布物と提出PR #1094の変更は対象外です。

```text
CMake PROJECT_VERSION:   1.1
APP_RELEASE_VERSION:     1.1~preview3（既定値）
app-builder version:     1.1~preview3
APP_DEBIAN_REVISION:      空文字
DEB:                     zrterm_1.1~preview3_arm64.deb
Debianの版数:            1.1~preview3
CLI／画面内ヘルプの版表示: ZRTerm 1.1~preview3
```

試用パッケージの出力先は[`dist/zrterm_1.1~preview3_arm64.deb`](../dist/zrterm_1.1~preview3_arm64.deb)、ビルド・検証の記録先は[test-logs/identity-v1.1~preview3.log](test-logs/identity-v1.1~preview3.log)です。[READMEのビルド例](../README.md#arm64パッケージと導入)では既存キャッシュにもpreview3と空のrevisionを明示します。Debianの`~`により正式`1.1`より前に並びます。この文書はビルド・検証成功、新しい件数・容量・SHAを断定せず、過去の値を流用しません。

Shift+Fn+WASDによる表示窓の端ジャンプを先行追加します。Compact／LargeでWは`y=0`・`x`維持、Aは`x=0`・`y`維持、Sは`y=25-viewportrows`・`x`維持、Dは`x=80-viewportcols`・`y`維持です。すでに端にいる場合もMANになります。Overviewではno-opでAUTO／MANを維持します。押下時のみでリピートせず、通常のFn+WASDの1セルパンと長押しリピートは維持します。ヘルプ中は端ジャンプも抑制します。ヘルプへ`Shift+Fn+WASD  Jump to edge`を追加し、版番号込み10行、版番号以外はキー割当だけです。削除済みの仕様説明2行は復活させません。

2026-12-03、ユーザーからpreview2ガイドの番号付きチェック1・2・3・4はすべてOKとの報告を受領しました。正確な範囲は[preview2実機確認記録](device-confirmation-v1.1~preview2-ja.md)を参照してください。全キー・性能・長期安定性の保証ではなく、**preview3の実機確認は未確認**です。同時に、以前から続く「右端にあるはずの字形がときどき左端に現れる」症状がOverview 80×25によって明確になったと報告されました。**UNRESOLVED（未解決）、原因は不明**で、今回は行折返しを修正しません。端ジャンプは診断用であり、修正済み・現行previewが全面的に問題なしとは扱いません。

現行の仕様と実機確認依頼は[preview3の端ジャンプガイド](edge-jump-preview3-ja.md)を参照してください。設定・表示サイズの永続保存と角への専用キー割当は今回の対象外です。

**以下のpreview2以前の節は当時の履歴として本文・ハッシュを維持しています。** preview2の「未確認・未受領」は作成時点の状態であり、2026-12-03の受領状態は[新しい実機確認記録](device-confirmation-v1.1~preview2-ja.md)が最新です。既存previewガイドは変更しません。

---

# 1.1~preview2 — 現在の開発版の識別名・版数

現在の開発版は`1.1~preview2`、正式版は引き続き`1.0`です。表示名**ZRTerm**、実行名・Debian名**zrterm**、共有コード**ZRTM**、ランチャー名・パスと手動削除方針は変更しません。開発ブランチ名は`feature/help-overview-1.1-preview1`のままです。mainへの反映、新規GitHub Release・ストア更新、正式配布物と提出PR #1094の変更は対象外です。

```text
CMake PROJECT_VERSION:   1.1
APP_RELEASE_VERSION:     1.1~preview2（既定値）
app-builder version:     1.1~preview2
APP_DEBIAN_REVISION:      空文字
DEB:                     zrterm_1.1~preview2_arm64.deb
Debianの版数:            1.1~preview2
CLI／画面内ヘルプの版表示: ZRTerm 1.1~preview2
```

試用DEBは[`dist/zrterm_1.1~preview2_arm64.deb`](../dist/zrterm_1.1~preview2_arm64.deb)、実測検証の記録先は[test-logs/identity-v1.1~preview2.log](test-logs/identity-v1.1~preview2.log)です。[READMEのビルド例](../README.md#arm64パッケージと導入)では既存キャッシュにもpreview2と空のrevisionを明示します。Debianの`~`により正式`1.1`より前に並びます。新しい件数・容量・SHAはここで断定せず、過去の値を流用しません。

ヘルプから`80x25 / 53x16 / 40x12`と`Bar at 1s; release cancels exit`の2行を削除し、版番号を含む9行、版番号以外はキー割当だけに整理します。Escの1秒後のバー・3秒終了・途中releaseでの取消と、既存の表示サイズ・入力動作は不変です。ユーザーは従来のヘルプを閲覧済みですが、**preview2の実機確認は未確認で、全項目の実機受け入れ報告も未受領**です。[preview2の短い確認ガイド](help-overview-preview2-ja.md)を参照してください。

**以下のpreview1以前の節は当時の履歴として本文・ハッシュを維持しています。**

---

# 1.1~preview1 — 開発版の識別名・版数

現在の開発版は`1.1~preview1`、現行正式版は引き続き`1.0`です。表示名**ZRTerm**、実行名・Debian名**zrterm**、共有コード**ZRTM**、ランチャー名・パスと手動削除方針は変更しません。開発ブランチは`feature/help-overview-1.1-preview1`で、mainへの反映、新規GitHub Release・ストア更新は今回の対象外です。

```text
表示名:                  ZRTerm
実行ファイル:            /usr/bin/zrterm
アセット:                /usr/share/zrterm/
ドキュメント:            /usr/share/doc/zrterm/
ランチャーエントリ:      /usr/share/APPLaunch/applications/zrterm.desktop
ランチャーの実画像:      /usr/share/APPLaunch/share/images/zrterm.png
CMake PROJECT_VERSION:   1.1
APP_RELEASE_VERSION:     1.1~preview1（既定値）
開発版メタデータ version: 1.1~preview1
APP_DEBIAN_REVISION:      空文字
DEB:                     zrterm_1.1~preview1_arm64.deb
Debianの版数:            1.1~preview1
CLI／画面内ヘルプの版表示: ZRTerm 1.1~preview1
```

CMakeの数値版と配布用文字列を分け、ビルド表示・パッケージには`APP_RELEASE_VERSION`を使います。Debianでは`~`により`1.1~preview1`は正式`1.1`より前に並びます。既存CMakeキャッシュでも`'-DAPP_RELEASE_VERSION=1.1~preview1' -DAPP_DEBIAN_REVISION=`を明示する[ビルド例](../README.md#arm64パッケージと導入)を使います。試用DEBは[`dist/zrterm_1.1~preview1_arm64.deb`](../dist/zrterm_1.1~preview1_arm64.deb)です。

Fn+Hの画面内ヘルプ、Overview 80×25、Fn+I/Uの段階的な拡大縮小を追加します。ヘルプは全モードで同梱8×13 BDFの英語ラベルを使い、システム日本語フォントに依存しません。毎回の標準起動は53×16、PTYは80×25固定です。`--overview`／`--show-help`は明示起動・試験用で、`--large`も維持します。操作仕様と実機受け入れは[preview1手順](help-overview-preview1-ja.md)を参照してください。**このpreviewの実機確認は未実施**です。実測テスト件数・容量・SHAは今回の記録を使用し、下記1.0の値を流用しません。

v1.0タグ（参照コミット`13576200e1c57b65e41434e1d632d4c146a03292`）、正式1.0のDEB・対応ソース・Release、提出PR #1094は変更しません。1.0の実機確認報告はそのまま保持します。**以下は1.0以前の履歴で、PR状態・CI等も2026-11-29時点の記録です。今回、PRの現在のライブ状態は再照会していません。** 当時の本文とハッシュは書き換えません。

---

# 1.0 — ZRTermの識別名と手動削除方針

現行正式版は`1.0`です。採用済みpreview2から機能は変更せず、版番号・配布文書・通知を整え、対応ソースをcommit／pushして[v1.0 Release](https://github.com/nyasu3w2022-auto/cardputer-zero-terminal/releases/tag/v1.0)へ検証済み配布物を登録しました。v1.0 Releaseとリポジトリは公開中です。旧Releaseの23添付資産は公開対象から除外し、旧Releaseのタイトル・説明・タグ・Git履歴は履歴として保持しています。正式DEB `zrterm_1.0_arm64.deb`の1.0実機確認はユーザーから完了・問題なしとの報告を受領済みです。詳細は[1.0実機確認記録](device-confirmation-v1.0-ja.md)を参照してください。2026-11-29、正式ストア提出[PR #1094](https://github.com/CardputerZero/packages/pull/1094)を作成済みで、open・未mergeです。公式CIは成功し、運営の実機動画・内容確認と手動merge待ちです。配布ソースはv1.0タグと全195ファイルが一致し、mainの後続文書整理によってDEBやアーカイブを再生成していません。

## 1.0で使う識別名

表示名は**ZRTerm**、実行名・Debianパッケージ名は**zrterm**、共有コードは**ZRTM**です。CMakeプロジェクトとターゲット、vcpkg、app-builderの`package_name`／`bin_name`、ログタグの識別名は維持します。GitHubリポジトリ`nyasu3w2022-auto/cardputer-zero-terminal`とURLも変更しません。共有コード`ZRTM`はストア提出済みですが、掲載・確保確定ではありません。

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

生成物の実測照合結果は[test-logs/identity-v1.0.log](test-logs/identity-v1.0.log)へ保存済みです。読み取り専用パッケージ検査13/13が成功しています。正式DEBは1,823,842 byte、SHA-256 `69083df8b613122f39cf3bdcff6ad11ac7076f8d57c3ea512a803d7a0980e591`です。ビルド例では既存キャッシュでも`-DAPP_DEBIAN_REVISION=`を明示し、出力を`dist/zrterm_1.0_arm64.deb`とします。配布物と同梱文書のバイト一致検査はv1.0タグのソースを基準とします。版付きログと同梱文書のGitHub状態は生成時点の記録として保持します。

ランチャーは`Name=ZRTerm`、`Exec=/usr/bin/zrterm`、`Icon=share/images/zrterm.png`です。旧予約設定は既に除去済みで、現行パッケージには含めません。起動設定は引数で指定します。旧パッケージの手動削除方針を維持し、`Conflicts`／`Replaces`／`Provides`、移行処理、旧名互換リンク、削除スクリプトは追加しません。

preview2での53×16／40×12、短いEsc、約1秒のバー表示と途中解除、約3秒の終了、およびFn+QとFn+WASDを含む通常利用の報告は、正式1.0の実機確認とは別の報告として保持します。正式1.0について受領した報告は実機確認完了・問題なしです。Fn+Escの個別確認、全キー・性能・長期安定性の検証を意味しません。採用済み英語字幕動画もpreview2撮影であり、1.0とは機能が同じです。GPS情報除去済みの動画は、その旨を明記して[提出PRコメント](https://github.com/CardputerZero/packages/pull/1094#issuecomment-7255424024)へ投稿済みです。

preview1・preview2・旧v0.1.6の成果物、過去のログ、Git履歴とタグは維持します。旧Releaseの23添付資産は公開対象から除外済みで、旧Releaseのタイトル・説明・タグ・Git履歴は履歴として保持しています。旧Phosphor全文通知も追補済みです。以下の旧版記録は当時の仕様として保存し、現在の配布仕様と混同しません。

## v0.1.4 — ZRTermの識別名と手動削除方針（履歴）

以下はv0.1.4と53×16評価版準備時の履歴記録です。GitHub状態も当時の記録であり、現在の状態は冒頭の1.0節を参照してください。ローカル53×16評価版は[確認手順](viewport-53x16-trial-ja.md)を参照してください。コマンド・パッケージ識別名と手動削除方針は維持しますが、評価DEB名は`zrterm_0.1.7-preview1_arm64.deb`です。未使用だった予約設定はその後mainから除去し、今はパッケージへ含めません。v0.1.5の日本語補完は2026-11-28にユーザーが採用しました。この時点のGitHub上の最新Releaseはv0.1.6でした。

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
